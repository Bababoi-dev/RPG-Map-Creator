#include "LayerHandler.hpp"

#include "ClientBroadcast.hpp"
#include "ClientState.hpp"
#include "CommandUtils.hpp"

#include <mutex>

//--------------------------------------------------------------------------
// Gère les commandes liées aux couches du canvas : création,
// suppression, sélection, verrouillage, visibilité, ordre et déplacement.
//---------------------------------------------------------------------------


// Traite les commandes commençant par "layer.".
// Les modifications sont appliquées via CanvasManager puis diffusées aux autres clients.
bool handle_layer_command(int client_fd,
                                 const Message& msg,
                                 const std::string& id_user,
                                 ProjectManager& projectManager,
                                 CanvasManager& canvasManager) {

    // Crée une nouvelle couche dans le projet.
    // La couche peut être de type pixel ou object selon la demande du client.
    if (msg.command == "layer.create") {
        int id_project = json_to_int(msg.data, "id_project", -1);
        std::string name = msg.data.value("name", "Layer");
        std::string type = msg.data.value("type", "pixel");

        Message resp;
        resp.id_requete = msg.id_requete;

        // Vérifie que le type de couche demandé est valide avant de créer la couche.
        if (type != "pixel" && type != "object") {
            resp.command = "layer.create.error";
            resp.data = {{"text", "Invalid layer type"}};
            send_message(client_fd, resp);
            return true;
        }

        int id_layer = -1;
        if (type == "pixel") {
            id_layer = canvasManager.createPixelLayer(id_user, id_project, name);
        } else {
            id_layer = canvasManager.createObjectLayer(id_user, id_project, name);
        }

        if (id_layer < 0) {
            resp.command = "layer.create.error";
            resp.data = {{"text", "Layer creation failed"}};
            send_message(client_fd, resp);
            return true;
        }

        resp.command = "layer.create.ok";
        resp.data = {{"id_layer", id_layer}, {"name", name}, {"type", type}};
        send_message(client_fd, resp);

        Message broadcastMsg;
        broadcastMsg.command = "layer.create";
        broadcastMsg.data = {
            {"id_project", id_project},
            {"id_layer", id_layer},
            {"name", name},
            {"type", type}
        };
        // Informe tous les clients du projet qu’une nouvelle couche a été ajoutée.
        broadcast_project(client_fd, id_project, broadcastMsg);
        return true;
    }

    // Supprime une couche du projet si elle existe et si l’utilisateur a les droits nécessaires.
    if (msg.command == "layer.delete") {
        int id_project = json_to_int(msg.data, "id_project", -1);
        int id_layer = json_to_int(msg.data, "id_layer", -1);

        Message resp;
        resp.id_requete = msg.id_requete;

        if (!canvasManager.deleteLayer(id_user, id_project, id_layer)) {
            resp.command = "layer.delete.error";
            resp.data = {{"text", "Layer not found"}};
            send_message(client_fd, resp);
            return true;
        }

        resp.command = "layer.delete.ok";
        resp.data = {{"id_layer", id_layer}};
        send_message(client_fd, resp);

        Message broadcastMsg;
        broadcastMsg.command = "layer.delete";
        broadcastMsg.data = {
            {"id_project", id_project},
            {"id_layer", id_layer}
        };

        // Diffuse la modification aux autres clients qui ont le même projet ouvert,
        // afin de garder leurs interfaces synchronisées.
        broadcast_project(client_fd, id_project, broadcastMsg);
        return true;
    }

    // Sélectionne une couche comme couche active pour ce client.
    // Cette information est locale à la connexion du client.
    if (msg.command == "layer.select") {
        int id_project = json_to_int(msg.data, "id_project", -1);
        int id_layer = json_to_int(msg.data, "id_layer", -1);

        Message resp;
        resp.id_requete = msg.id_requete;

        if (id_project <= 0 || id_layer <= 0) {
            resp.command = "layer.select.error";
            resp.data = {{"text", "Missing id_project or id_layer"}};
            send_message(client_fd, resp);
            return true;
        }

        nlohmann::json proj = projectManager.openProject(id_project, id_user);
        if (proj.empty() || !proj["layers"].contains(std::to_string(id_layer))) {
            resp.command = "layer.select.error";
            resp.data = {{"text", "Layer not found"}};
            send_message(client_fd, resp);
            return true;
        }

        {
            std::lock_guard<std::mutex> lock(active_layer_mutex);

            // Sauvegarde la couche active du client de manière protégée contre les accès concurrents.
            active_layer[client_fd] = id_layer;
        }

        resp.command = "layer.select.ok";
        resp.data = {{"text", "Layer selected"}, {"id_layer", id_layer}};
        send_message(client_fd, resp);
        return true;
    }

    // Verrouille une couche pour signaler qu’un utilisateur est en train de la modifier.
    // Le verrou permet d’éviter les conflits entre plusieurs éditeurs.
    if (msg.command == "layer.lock") {
        int id_project = json_to_int(msg.data, "id_project", -1);
        int id_layer = json_to_int(msg.data, "id_layer", -1);

        Message resp;
        resp.id_requete = msg.id_requete;

        if (id_project <= 0 || id_layer <= 0) {
            resp.command = "layer.lock.error";
            resp.data = {{"text", "Invalid parameters"}};
            send_message(client_fd, resp);
            return true;
        }

        if (!canvasManager.setlockLayer(id_user, id_project, id_layer)) {
            resp.command = "layer.lock.error";
            resp.data = {{"text", "Could not lock layer"}};
            send_message(client_fd, resp);
            return true;
        }

        resp.command = "layer.lock.ok";
        resp.data = {{"text", "Layer locked"}, {"id_layer", id_layer}};
        send_message(client_fd, resp);

        Message broadcastMsg;
        broadcastMsg.command = "layer.lock";
        broadcastMsg.data = {
            {"id_project", id_project},
            {"id_layer", id_layer}
        };

        // Diffuse la modification aux autres clients qui ont le même projet ouvert,
        // afin de garder leurs interfaces synchronisées.
        broadcast_project(client_fd, id_project, broadcastMsg);
        return true;
    }

    // Déverrouille une couche et prévient les autres clients qu’elle peut être modifiée à nouveau.
    if (msg.command == "layer.unlock") {
        int id_project = json_to_int(msg.data, "id_project", -1);
        int id_layer = json_to_int(msg.data, "id_layer", -1);

        Message resp;
        resp.id_requete = msg.id_requete;

        if (id_project <= 0 || id_layer <= 0) {
            resp.command = "layer.unlock.error";
            resp.data = {{"text", "Invalid parameters"}};
            send_message(client_fd, resp);
            return true;
        }

        if (!canvasManager.setunlockLayer(id_user, id_project, id_layer)) {
            resp.command = "layer.unlock.error";
            resp.data = {{"text", "Could not unlock layer"}};
            send_message(client_fd, resp);
            return true;
        }

        resp.command = "layer.unlock.ok";
        resp.data = {{"text", "Layer unlocked"}, {"id_layer", id_layer}};
        send_message(client_fd, resp);

        Message broadcastMsg;
        broadcastMsg.command = "layer.unlock";
        broadcastMsg.data = {
            {"id_project", id_project},
            {"id_layer", id_layer}
        };

        // Diffuse la modification aux autres clients qui ont le même projet ouvert,
        // afin de garder leurs interfaces synchronisées.
        broadcast_project(client_fd, id_project, broadcastMsg);
        return true;
    }

    // Change la visibilité d’une couche selon la valeur envoyée par le client.
    if (msg.command == "layer.visibility") {
        int id_project = json_to_int(msg.data, "id_project", -1);
        int id_layer   = json_to_int(msg.data, "id_layer", -1);
        bool visible   = msg.data.value("visible", true);

        Message resp;
        resp.id_requete = msg.id_requete;

        if (id_project <= 0 || id_layer <= 0) {
            resp.command = "layer.visibility.error";
            resp.data = {{"text", "Invalid parameters"}};
            send_message(client_fd, resp);
            return true;
        }

        bool ok = false;

        if (visible)
            ok = canvasManager.setLayervisible(id_user, id_project, id_layer);
        else
            ok = canvasManager.setLayerinvisible(id_user, id_project, id_layer);

        if (!ok) {
            resp.command = "layer.visibility.error";
            resp.data = {{"text", "Could not change layer visibility"}};
            send_message(client_fd, resp);
            return true;
        }

        resp.command = "layer.visibility.ok";
        resp.data = {
            {"id_layer", id_layer},
            {"visible", visible}
        };
        send_message(client_fd, resp);

        Message broadcastMsg;
        broadcastMsg.command = "layer.visibility";
        broadcastMsg.data = {
            {"id_project", id_project},
            {"id_layer", id_layer},
            {"visible", visible}
        };

        // Diffuse la modification aux autres clients qui ont le même projet ouvert,
        // afin de garder leurs interfaces synchronisées.
        broadcast_project(client_fd, id_project, broadcastMsg);
        return true;
    }

    // Déplace la couche vers la droite dans l’ordre d’affichage des couches.
    if (msg.command == "layer.moveright") {
        int id_project = json_to_int(msg.data, "id_project", -1);
        int id_layer = json_to_int(msg.data, "id_layer", -1);

        Message resp;
        resp.id_requete = msg.id_requete;

        if (id_project <= 0 || id_layer <= 0) {
            resp.command = "layer.moveright.error";
            resp.data = {{"text", "Invalid parameters"}};
            send_message(client_fd, resp);
            return true;
        }

        if (!canvasManager.moveLayerRight(id_user, id_project, id_layer)) {
            resp.command = "layer.moveright.error";
            resp.data = {{"text", "Could not move layer right"}};
            send_message(client_fd, resp);
            return true;
        }

        resp.command = "layer.moveright.ok";
        resp.data = {{"text", "Layer moved right"}, {"id_layer", id_layer}};
        send_message(client_fd, resp);

        Message broadcastMsg;
        broadcastMsg.command = "layer.moveright";
        broadcastMsg.data = {
            {"id_project", id_project},
            {"id_layer", id_layer}
        };

        // Diffuse la modification aux autres clients qui ont le même projet ouvert,
        // afin de garder leurs interfaces synchronisées.
        broadcast_project(client_fd, id_project, broadcastMsg);
        return true;
    }

    // Déplace la couche vers la gauche dans l’ordre d’affichage des couches.
    if (msg.command == "layer.moveleft") {
        int id_project = json_to_int(msg.data, "id_project", -1);
        int id_layer = json_to_int(msg.data, "id_layer", -1);

        Message resp;
        resp.id_requete = msg.id_requete;

        if (id_project <= 0 || id_layer <= 0) {
            resp.command = "layer.moveleft.error";
            resp.data = {{"text", "Invalid parameters"}};
            send_message(client_fd, resp);
            return true;
        }

        if (!canvasManager.moveLayerLeft(id_user, id_project, id_layer)) {
            resp.command = "layer.moveleft.error";
            resp.data = {{"text", "Could not move layer left"}};
            send_message(client_fd, resp);
            return true;
        }

        resp.command = "layer.moveleft.ok";
        resp.data = {{"text", "Layer moved left"}, {"id_layer", id_layer}};
        send_message(client_fd, resp);

        Message broadcastMsg;
        broadcastMsg.command = "layer.moveleft";
        broadcastMsg.data = {
            {"id_project", id_project},
            {"id_layer", id_layer}
        };

        // Diffuse la modification aux autres clients qui ont le même projet ouvert,
        // afin de garder leurs interfaces synchronisées.
        broadcast_project(client_fd, id_project, broadcastMsg);
        return true;
    }

    // Renomme une couche après vérification de l’identifiant et du nouveau nom.
    if (msg.command == "layer.rename") {
        int id_project = json_to_int(msg.data, "id_project", -1);
        int id_layer = json_to_int(msg.data, "id_layer", -1);
        std::string new_name = msg.data.value("new_name", "");

        Message resp;
        resp.id_requete = msg.id_requete;

        if (id_project <= 0 || id_layer <= 0 || new_name.empty()) {
            resp.command = "layer.rename.error";
            resp.data = {{"text", "Invalid parameters"}};
            send_message(client_fd, resp);
            return true;
        }

        if (!canvasManager.renameLayer(id_user, id_project, id_layer, new_name)) {
            resp.command = "layer.rename.error";
            resp.data = {{"text", "Could not rename layer"}};
            send_message(client_fd, resp);
            return true;
        }

        resp.command = "layer.rename.ok";
        resp.data = {{"text", "Layer renamed"}, {"id_layer", id_layer}, {"new_name", new_name}};
        send_message(client_fd, resp);

        Message broadcastMsg;
        broadcastMsg.command = "layer.rename";
        broadcastMsg.data = {
            {"id_project", id_project},
            {"id_layer", id_layer},
            {"new_name", new_name}
        };
        // Diffuse la modification aux autres clients qui ont le même projet ouvert,
        // afin de garder leurs interfaces synchronisées.
        broadcast_project(client_fd, id_project, broadcastMsg);
        return true;
    }

    // Décale tout le contenu de la couche selon un déplacement horizontal et vertical.
    if (msg.command == "layer.shift"){
        int id_project = json_to_int(msg.data, "id_project", -1);
        int id_layer = json_to_int(msg.data, "id_layer", -1);
        int shift_x = msg.data.value("shift_x", 0);
        int shift_y = msg.data.value("shift_y", 0);

        Message resp;
        resp.id_requete = msg.id_requete;

        if (id_project <= 0 || id_layer <= 0) {
            resp.command = "layer.shift.error";
            resp.data = {{"text", "Invalid parameters"}};
            send_message(client_fd, resp);
            return true;
        }

        if (!canvasManager.shiftLayer(id_user, id_project, id_layer, shift_x, shift_y)) {
            resp.command = "layer.shift.error";
            resp.data = {{"text", "Could not shift layer"}};
            send_message(client_fd, resp);
            return true;
        }

        resp.command = "layer.shift.ok";
        resp.data = {{"text", "Layer shifted"}, {"id_layer", id_layer}, {"shift_x", shift_x}, {"shift_y", shift_y}};
        send_message(client_fd, resp);

        Message broadcastMsg;
        broadcastMsg.command = "layer.shift";
        broadcastMsg.data = {
            {"id_project", id_project},
            {"id_layer", id_layer},
            {"shift_x", shift_x},
            {"shift_y", shift_y}
        };
        // Diffuse la modification aux autres clients qui ont le même projet ouvert,
        // afin de garder leurs interfaces synchronisées.
        broadcast_project(client_fd, id_project, broadcastMsg);
        return true;
    }

    return false;
}

