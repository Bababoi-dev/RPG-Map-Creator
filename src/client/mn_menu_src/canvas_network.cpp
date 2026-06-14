#include "buttonfunction.hpp"
#include "network_src/Message.hpp"
#include "network_src/Client.hpp"
#include <QFile>
#include <QFileInfo>

// ============================================================
//  ButtonFunction — Couche réseau (client → serveur)
//
//  Ce fichier gère :
//   - L'écoute des messages entrants (setupSocketConnections)
//   - L'envoi des actions locales vers le serveur (broadcast*)
//  Chaque commande reçue est retransmise via un signal Qt pour
//  mise à jour de l'interface .
// ============================================================


// ------------------------------------------------------------
// setupSocketConnections
// Configure toutes les connexions réseau du client.
// Chaque commande reçue du serveur déclenche un signal Qt
// correspondant afin de mettre à jour l'interface localement.
// ------------------------------------------------------------

void ButtonFunction::setupSocketConnections() {
    if (!sock || socketConnectionsSetup) return;

    socketConnectionsSetup = true;

    QObject::connect(sock, &ClientSocket::messageReceived, this,
                     [this](QString command, QVariantMap data) {

                        // --- Permissions du projet -----------------------------------
                        // Reçoit les droits de l'utilisateur courant (lecture seule /
                        // édition) et son rôle, puis notifie l'UI si un changement
                        // est détecté.
                         if (command == "project.permission") {
                             bool nextCanEdit = data.value("can_edit", true).toBool();
                             if (canEditProject != nextCanEdit) {
                                 canEditProject = nextCanEdit;
                                 emit canEditProjectChanged();
                             }

                             QString nextRole = data.value("role", currentProjectRole).toString();
                             if (currentProjectRole != nextRole) {
                                 currentProjectRole = nextRole;
                                 emit currentProjectRoleChanged();
                             }
                         }
                         // --- Pixels : dessin batch ----------------------------------
                         // Un autre client a dessiné des pixels sur une couche.
                         // On propage le batch à l'interface via le signal dédié.
                         if (command == "pixel.draw_batch") {
                             emit remotePixelsDrawBatch(
                                 data["id_layer"].toInt(),
                                 data["pixels"].toList()
                                 );

                         // --- Pixels : effacement batch ------------------------------
                         // Un autre client a effacé des pixels sur une couche.
                         } else if (command == "pixel.erase_batch") {
                             emit remotePixelsEraseBatch(
                                 data["id_layer"].toInt(),
                                 data["pixels"].toList()
                                 );

                         // --- Couche : création -------------------------------------
                         // Création d'une nouvelle couche (pixel ou objet) par un
                         // autre client. Le type est "pixel" par défaut.
                         } else if (command == "layer.create") {
                             emit remoteLayerCreate(
                                 data["id_layer"].toInt(),
                                 data["name"].toString(),
                                 data.value("type", "pixel").toString()
                                 );

                        // --- Couche : suppression ----------------------------------
                         } else if (command == "layer.delete") {
                             emit remoteLayerDelete(
                                 data["id_layer"].toInt()
                                 );

                        // --- Couche : renommage ------------------------------------
                         } else if (command == "layer.rename"){
                             emit remoteLayerRename(
                                 data["id_layer"].toInt(),
                                 data["new_name"].toString()
                                );

                        // --- Couche : visibilité -----------------------------------
                         }else if (command == "layer.visibility") {
                             emit remoteLayerVisibility(
                                 data["id_layer"].toInt(),
                                 data["visible"].toBool()
                                 );

                        // --- Couche : verrouillage / déverrouillage ---------------
                         }else if (command == "layer.lock") {
                             emit remoteLayerLocked(data["id_layer"].toInt(), true);
                         }
                         else if (command == "layer.unlock") {
                             emit remoteLayerLocked(data["id_layer"].toInt(), false);

                        // Déplacement d'une couche dans la pile des layers soit à droite soit à gauche.
                         }else if (command == "layer.moveright") {
                             emit remoteLayerMove(
                                 data["id_layer"].toInt(),
                                 "right"
                                 );
                         }
                         else if (command == "layer.moveleft") {
                             emit remoteLayerMove(
                                 data["id_layer"].toInt(),
                                 "left"
                                 );

                         // --- Couche : décalage (offset) ---------------------------
                         // Applique une translation (shift_x, shift_y) à la couche.
                         }else if (command == "layer.shift") {
                             emit remoteLayerOffset(
                                 data["id_layer"].toInt(),
                                 data["shift_x"].toInt(),
                                 data["shift_y"].toInt()
                                 );
                         }

                         // --- Sprite : import partagé ------------------------------
                         // Un client a importé un sprite.
                         // On le redistribue localement par index.
                         else if (command == "sprite.import") {
                             emit remoteSpriteImport(
                                 data["sprite_index"].toInt(),
                                 data["image_base64"].toString(),
                                 data["file_name"].toString()
                                 );
                         }

                         // --- Objet : ajout sur le canvas --------------------------
                         // Placement d'un objet-sprite par un autre client.
                         else if (command == "object.add") {
                             emit remoteObjectAdd(
                                 data["id_layer"].toInt(),
                                 data["id_object"].toInt(),
                                 data["spriteIndex"].toInt(),
                                 data["x"].toInt(),
                                 data["y"].toInt(),
                                 data["scale"].toDouble(),
                                 data["rotation"].toDouble()
                                 );
                         }

                         // --- Objet : suppression ----------------------------------
                         // Liste d'identifiants d'objets à supprimer sur une couche.
                         else if (command == "object.delete") {
                             emit remoteObjectDelete(
                                 data["id_layer"].toInt(),
                                 data["object_ids"].toList()
                                 );
                         }

                         // --- Objet : déplacement ----------------------------------
                         else if (command == "object.move") {
                             emit remoteObjectMove(
                                 data["id_layer"].toInt(),
                                 data["objects"].toList()
                                 );
                         }

                         // --- Objet : collage (paste) ------------------------------
                         else if (command == "object.paste") {
                             emit remoteObjectPaste(
                                 data["id_layer"].toInt(),
                                 data["objects"].toList()
                                 );
                         }

                         // --- Objet : rotation ------------------------------------
                         else if (command == "object.rotate") {
                             emit remoteObjectRotate(
                                 data["id_layer"].toInt(),
                                 data["objects"].toList()
                                 );
                         }

                         // --- Objet : redimensionnement ---------------------------
                         else if (command == "object.resize") {
                             emit remoteObjectResize(
                                 data["id_layer"].toInt(),
                                 data["objects"].toList()
                                 );
                         }

                     });
}


// ------------------------------------------------------------
// createLayer
// Envoie une requête synchrone de création de layer au serveur.
// Bloque jusqu'à réception de la réponse "layer.create.ok".
// Retourne l'id du layer créé, ou INVALID_ID en cas d'erreur.

// Paramètres :
//   name — nom affiché de la couche
//   type — true = couche pixel, false = couche objet
// ------------------------------------------------------------

int ButtonFunction::createLayer(QString name, bool type) {
    if (!sock) return -1;

    Message msg;
    msg.command = "layer.create";
    msg.id_requete = requestCounter++;
    msg.data = {
        {"id_project", projectId},
        {"name", name.toStdString()},
        {"type", type ? "pixel" : "object"}
    };

    // Envoi bloquant : attend la réponse du serveur
    std::optional<Message> reply = sock->send_and_wait(msg);
    if (!reply) return -1;

    Message payload = *reply;
    if (payload.command != "layer.create.ok") return -1;

    if (payload.data.contains("id_layer")) {
        int newId = this->jsonValueToInt(payload.data["id_layer"], INVALID_ID);
        if (newId == INVALID_ID) {
            qWarning() << "ButtonFunction::createLayer: id_layer reçu invalide";
            return INVALID_ID;
        }
        qDebug() << "ButtonFunction::createLayer: id_layer reçu:" << newId;
        return newId;
    }
    qWarning() << "ButtonFunction::createLayer: réponse sans id_layer";
    return INVALID_ID;
        
   
}

// ------------------------------------------------------------
// drawPixelsBatch
// Envoie au serveur un batch de pixels à dessiner sur une couche.
// Les pixels sont convertis en tableau JSON [{x, y}, ...].
//
// Paramètres :
//   idLayer — identifiant de la couche cible
//   pixels  — liste de QVariantMap {x, y}
//   color   — couleur hexadécimale (ex: "#FF0000")
//   alpha   — opacité de 0 à 255
// ------------------------------------------------------------
void ButtonFunction::drawPixelsBatch(int idLayer, const QVariantList& pixels, const QString& color, int alpha) {
    if (!sock || pixels.isEmpty()) return;

    nlohmann::json jsonPixels = nlohmann::json::array();

    for (const QVariant& v : pixels) {
        QVariantMap p = v.toMap();
        jsonPixels.push_back({
            {"x", p.value("x").toInt()},
            {"y", p.value("y").toInt()}
        });
    }

    Message msg;
    msg.command = "pixel.draw_batch";
    msg.id_requete = requestCounter++;
    msg.data = {
        {"id_project", projectId},
        {"id_layer", idLayer},
        {"color", color.toStdString()},
        {"alpha", alpha},
        {"pixels", jsonPixels}
    };

    if (!sock->send_msg(msg))
        qWarning() << "ButtonFunction::drawPixelsBatch: échec d'envoi (layer" << idLayer << ")";
}

// ------------------------------------------------------------
// erasePixelsBatch
// Envoie au serveur un batch de pixels à effacer sur une couche.
// Identique à drawPixelsBatch mais sans couleur ni alpha.
// ------------------------------------------------------------
void ButtonFunction::erasePixelsBatch(int idLayer, const QVariantList& pixels) {
    if (!sock || pixels.isEmpty()) return;

    nlohmann::json jsonPixels = nlohmann::json::array();

    for (const QVariant& v : pixels) {
        QVariantMap p = v.toMap();
        jsonPixels.push_back({
            {"x", p.value("x").toInt()},
            {"y", p.value("y").toInt()}
        });
    }

    Message msg;
    msg.command = "pixel.erase_batch";
    msg.id_requete = requestCounter++;
    msg.data = {
        {"id_project", projectId},
        {"id_layer", idLayer},
        {"pixels", jsonPixels}
    };

    if (!sock->send_msg(msg))
        qWarning() << "ButtonFunction::erasePixelsBatch: échec d'envoi (layer" << idLayer << ")";
}

// ------------------------------------------------------------
// deleteLayer
// Demande la suppression d'une couche au serveur.
// L'UI se met à jour via le signal remoteLayerDelete reçu en
// retour par tous les clients (y compris l'émetteur).
// ------------------------------------------------------------
void ButtonFunction::deleteLayer(int idLayer) {
    if (!sock) return;

    Message msg;
    msg.command = "layer.delete";
    msg.id_requete = requestCounter++;
    msg.data = {
        {"id_project", projectId},
        {"id_layer", idLayer}
    };

    if (!sock->send_msg(msg))
        qWarning() << "ButtonFunction::deleteLayer: échec d'envoi (layer" << idLayer << ")";
}


// ------------------------------------------------------------
// renameLayer
// Demande le renommage d'une couche sur le serveur.
// ------------------------------------------------------------
void ButtonFunction::renameLayer(int layerId, const QString& newName) {
    if (!sock) return;

    Message msg;
    msg.command = "layer.rename";
    msg.id_requete = requestCounter++;
    msg.data = {
        {"id_project", projectId},
        {"id_layer", layerId},
        {"new_name", newName.toStdString()}

    };

    if (!sock->send_msg(msg))
        qWarning() << "ButtonFunction::renameLayer: échec d'envoi (layer" << layerId << ")";


}

// ------------------------------------------------------------
// setLayerVisibility
// Envoie l'état de visibilité (visible/caché) d'une couche.
// ------------------------------------------------------------
void ButtonFunction::setLayerVisibility(int layerId, bool visible){
    if (!sock) return;

    Message msg;
    msg.command = "layer.visibility";
    msg.id_requete = requestCounter++;
    msg.data = {
        {"id_project", projectId},
        {"id_layer", layerId},
        {"visible", visible}
    };

    if (!sock->send_msg(msg))
        qWarning() << "ButtonFunction::setLayerVisibility: échec d'envoi (layer" << layerId << ")";
}

// ------------------------------------------------------------
// setLayerLocked
// Verrouille ou déverrouille une couche selon le booléen locked.
// Les commandes serveur sont distinctes : "layer.lock" / "layer.unlock".
// ------------------------------------------------------------
void ButtonFunction::setLayerLocked(int layerId, bool locked)
{
    Message msg;
    msg.id_requete = requestCounter++;

    if (locked)
        msg.command = "layer.lock";
    else
        msg.command = "layer.unlock";

    msg.data = {
        {"id_project", projectId},
        {"id_layer", layerId}
    };

    if (!sock->send_msg(msg))
        qWarning() << "ButtonFunction::setLayerLocked: échec d'envoi (layer" << layerId << ")";
}

// ------------------------------------------------------------
// moveLayer
// Déplace une couche d'un cran dans la pile de rendu.
// direction = "right" → vers l'avant-plan
// direction = "left"  → vers l'arrière-plan
// Toute autre valeur est ignorée silencieusement.
// ------------------------------------------------------------
void ButtonFunction::moveLayer(int layerId, QString direction)
{
    if (!sock) return;

    Message msg;
    msg.id_requete = requestCounter++;

    if (direction == "right")
        msg.command = "layer.moveright";
    else if (direction == "left")
        msg.command = "layer.moveleft";
    else
        return; // direction invalide, on abandonne

    msg.data = {
        {"id_project", projectId},
        {"id_layer", layerId}
    };

    if (!sock->send_msg(msg))
        qWarning() << "ButtonFunction::moveLayer: échec d'envoi (layer" << layerId << ")";
}

// ------------------------------------------------------------
// setLayerOffset
// Applique un décalage (translation) à une couche entière.
// Utile pour repositionner un layer sans en modifier le contenu.
// ------------------------------------------------------------
void ButtonFunction::setLayerOffset(int layerId, int offsetX, int offsetY) {
    if (!sock) return;

    Message msg;
    msg.command = "layer.shift";
    msg.id_requete = requestCounter++;
    msg.data = {
        {"id_project", projectId},
        {"id_layer", layerId},
        {"shift_x", offsetX},
        {"shift_y", offsetY}
    };

    if (!sock->send_msg(msg))
        qWarning() << "ButtonFunction::setLayerOffset: échec d'envoi (layer" << layerId << ")";
}

// ------------------------------------------------------------
// broadcastSprite
// Lit un fichier PNG depuis le disque, l'encode en base64 et
// l'envoie au serveur pour redistribution à tous les clients.
//
// Contraintes :
//   - Le fichier doit exister
//   - Taille maximale : 1 Mo (évite la saturation du réseau)
// En cas de dépassement, le signal spriteImportError est émis.
// ------------------------------------------------------------
void ButtonFunction::broadcastSprite(const QString& filePath) {
    if (!sock) return;

    QFile file(filePath);

    // Vérifie que le fichier existe
    if (!file.exists()) return;

    // Taille maximale autorisée : 1Mo
    const qint64 maxSize = 1024 * 1024;

    // Refuse les fichiers trop volumineux
    if (file.size() > maxSize) {
        emit spriteImportError("Le PNG est trop grand (maximum 1Mo).");
        return;
    }

    // Ouvre le fichier en lecture
    if (!file.open(QIODevice::ReadOnly)) return;

    // Lit tout le contenu du PNG
    QByteArray bytes = file.readAll();

    // Encode le fichier en base64 pour l'envoyer dans le message réseau
    QString base64 = QString::fromLatin1(bytes.toBase64());

    // Récupère seulement le nom du fichier
    QString fileName = QFileInfo(filePath).fileName();

    // Construit le message réseau
    Message msg;
    msg.command = "sprite.import";
    msg.id_requete = requestCounter++;
    msg.data = {
        {"id_project", projectId},
        {"image_base64", base64.toStdString()},
        {"file_name", fileName.toStdString()}
    };

    // Envoie le sprite au serveur
    if (!sock->send_msg(msg))
        qWarning() << "ButtonFunction::broadcastSprite: échec d'envoi (file" << filePath << ")";
}

// ------------------------------------------------------------
// broadcastObjectAdd
// Informe le serveur qu'un objet-sprite vient d'être placé sur
// une couche objet. Le serveur renvoie un "object.add" à tous
// les autres clients avec l'id_object attribué.
//
// Paramètres :
//   layerId     — couche cible
//   spriteIndex — index du sprite dans la liste partagée
//   x, y        — position en pixels sur le canvas
//   scale       — facteur d'échelle (1.0 = taille originale)
//   rotation    — angle en degrés
// ------------------------------------------------------------
void ButtonFunction::broadcastObjectAdd(int layerId, int spriteIndex, int x, int y, qreal scale, qreal rotation) {
    if (!sock) return;

    Message msg;
    msg.command    = "object.add";
    msg.id_requete = requestCounter++;
    msg.data = {
        {"id_project",  projectId},
        {"id_layer",    layerId},
        {"spriteIndex", spriteIndex},
        {"x",           x},
        {"y",           y},
        {"scale",       (double)scale},
        {"rotation",    (double)rotation}
    };

    if (!sock->send_msg(msg))
        qWarning() << "ButtonFunction::broadcastObjectAdd: échec d'envoi (layer" << layerId << ")";
}

// ------------------------------------------------------------
// broadcastObjectDelete
// Demande la suppression d'une liste d'objets sur une couche.
// Les ids sont sérialisés en tableau JSON pour le transport.
// ------------------------------------------------------------
void ButtonFunction::broadcastObjectDelete(int layerId, const QVariantList& objectIds) {
    if (!sock) return;

    nlohmann::json ids = nlohmann::json::array();
    for (const QVariant& v : objectIds) {
        ids.push_back(v.toInt());
    }

    Message msg;
    msg.command = "object.delete";
    msg.id_requete = requestCounter++;
    msg.data = {
        {"id_project", projectId},
        {"id_layer", layerId},
        {"object_ids", ids}
    };

    if (!sock->send_msg(msg))
        qWarning() << "ButtonFunction::broadcastObjectDelete: échec d'envoi (layer" << layerId << ")";
}

// ------------------------------------------------------------
// broadcastObjectMove
// Envoie les nouvelles positions/transformations d'un ou
// plusieurs objets après un déplacement utilisateur.
// Chaque objet est sérialisé avec : id, x, y, scale, rotation,
// spriteIndex.
// ------------------------------------------------------------
void ButtonFunction::broadcastObjectMove(int layerId, const QVariantList& objectStates) {
    if (!sock) return;

    nlohmann::json objects = nlohmann::json::array();
    for (const QVariant& v : objectStates) {
        QVariantMap obj = v.toMap();
        objects.push_back({
            {"id", obj.value("id").toInt()},
            {"x", obj.value("x").toInt()},
            {"y", obj.value("y").toInt()},
            {"scale", obj.value("scale").toDouble()},
            {"rotation", obj.value("rotation").toDouble()},
            {"spriteIndex", obj.value("spriteIndex").toInt()}
        });
    }

    Message msg;
    msg.command = "object.move";
    msg.id_requete = requestCounter++;
    msg.data = {
        {"id_project", projectId},
        {"id_layer", layerId},
        {"objects", objects}
    };

    if (!sock->send_msg(msg))
        qWarning() << "ButtonFunction::broadcastObjectMove: échec d'envoi (layer" << layerId << ")";
}

// ------------------------------------------------------------
// broadcastObjectPaste
// Envoie les données des objets collés (paste).
// Contrairement à Move/Rotate/Resize, les objets n'ont pas
// encore d'id côté client : le serveur les attribuera.
// ------------------------------------------------------------
void ButtonFunction::broadcastObjectPaste(int layerId, const QVariantList& objectsData) {
    if (!sock) return;

    nlohmann::json objects = nlohmann::json::array();
    for (const QVariant& v : objectsData) {
        QVariantMap obj = v.toMap();
        objects.push_back({
            {"x", obj.value("x").toInt()},
            {"y", obj.value("y").toInt()},
            {"scale", obj.value("scale").toDouble()},
            {"rotation", obj.value("rotation").toDouble()},
            {"spriteIndex", obj.value("spriteIndex").toInt()}
            // Pas d'id : sera attribué par le serveur
        });
    }

    Message msg;
    msg.command = "object.paste";
    msg.id_requete = requestCounter++;
    msg.data = {
        {"id_project", projectId},
        {"id_layer", layerId},
        {"objects", objects}
    };

    if (!sock->send_msg(msg))
        qWarning() << "ButtonFunction::broadcastObjectPaste: échec d'envoi (layer" << layerId << ")";
}

// ------------------------------------------------------------
// broadcastObjectRotate
// Envoie les nouvelles rotations d'objets après manipulation.
// Le payload est identique à broadcastObjectMove ; la commande
// distincte permet au serveur de journaliser l'action.
// ------------------------------------------------------------
void ButtonFunction::broadcastObjectRotate(int layerId, const QVariantList& objectStates) {
    if (!sock) return;

    nlohmann::json objects = nlohmann::json::array();
    for (const QVariant& v : objectStates) {
        QVariantMap obj = v.toMap();
        objects.push_back({
            {"id", obj.value("id").toInt()},
            {"x", obj.value("x").toInt()},
            {"y", obj.value("y").toInt()},
            {"scale", obj.value("scale").toDouble()},
            {"rotation", obj.value("rotation").toDouble()},
            {"spriteIndex", obj.value("spriteIndex").toInt()}
        });
    }

    Message msg;
    msg.command = "object.rotate";
    msg.id_requete = requestCounter++;
    msg.data = {
        {"id_project", projectId},
        {"id_layer", layerId},
        {"objects", objects}
    };

    if (!sock->send_msg(msg))
        qWarning() << "ButtonFunction::broadcastObjectRotate: échec d'envoi (layer" << layerId << ")";
}

// ------------------------------------------------------------
// broadcastObjectResize
// Envoie les nouvelles échelles d'objets après redimensionnement.
// Même structure que broadcastObjectRotate.
// ------------------------------------------------------------
void ButtonFunction::broadcastObjectResize(int layerId, const QVariantList& objectStates) {
    if (!sock) return;

    nlohmann::json objects = nlohmann::json::array();
    for (const QVariant& v : objectStates) {
        QVariantMap obj = v.toMap();
        objects.push_back({
            {"id", obj.value("id").toInt()},
            {"x", obj.value("x").toInt()},
            {"y", obj.value("y").toInt()},
            {"scale", obj.value("scale").toDouble()},
            {"rotation", obj.value("rotation").toDouble()},
            {"spriteIndex", obj.value("spriteIndex").toInt()}
        });
    }

    Message msg;
    msg.command = "object.resize";
    msg.id_requete = requestCounter++;
    msg.data = {
        {"id_project", projectId},
        {"id_layer", layerId},
        {"objects", objects}
    };

    if (!sock->send_msg(msg))
        qWarning() << "ButtonFunction::broadcastObjectResize: échec d'envoi (layer" << layerId << ")";
}
