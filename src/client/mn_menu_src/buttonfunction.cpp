// ===============================
// ButtonFunction
// ===============================

#include "buttonfunction.hpp"
#include <QObject>
#include <QImage>
#include <QFile>
#include <QPainter>
#include <QCoreApplication>
#include <QDirIterator>
#include <QFileInfo>


ButtonFunction::ButtonFunction(QObject *parent)
    : QObject(parent), sock(nullptr) {}

ClientSocket* ButtonFunction::get_socket() {
    return sock;
}

QString ButtonFunction::get_local_user_name(void){
    return this->local_user_name;
}

void ButtonFunction::set_local_user_name(QString new_local_user_name){
    this->local_user_name = new_local_user_name;
}

void ButtonFunction::set_socket(ClientSocket* newSocket) {
    sock = newSocket;
    emit socketChanged();

    if (sock) {
        sock->start_listening();
    }

    setupSocketConnections();
}

QVector<QString> ButtonFunction::get_projectVector() {
    return projectVector;
}

QVariantList ButtonFunction::get_projectIds() {
    return projectIds;
}

QVariantList ButtonFunction::get_projectRoles() {
    return projectRoles;
}

int ButtonFunction::get_projectWidth() {
    return projectWidth;
}

int ButtonFunction::get_projectHeight() {
    return projectHeight;
}

int ButtonFunction::get_projectScale() {
    return projectScale;
}

bool ButtonFunction::get_canEditProject() const {
    return canEditProject;
}

QString ButtonFunction::get_currentProjectRole() const {
    return currentProjectRole;
}

QVariantList ButtonFunction::get_projectUsers() {
    return projectUsers;
}

QVariantMap ButtonFunction::get_openedLayers() const {
    return openedLayers;
}

QVariantList ButtonFunction::get_openedLayersOrder() const {
    return openedLayersOrder;
}

int ButtonFunction::get_projectId() {
    return projectId;
}

void ButtonFunction::set_projectId(int id) {
    projectId = id;
}

int ButtonFunction::get_layerId() {
    return layerId;
}

QVariantMap ButtonFunction::get_openedSprites() const {
    return openedSprites;
}

void ButtonFunction::set_layerId(int id) {
    layerId = id;
}

int ButtonFunction::get_requestCounter(void){
    return this->requestCounter;
};

void ButtonFunction::set_requestCounter(int newRequestCounter){
    this->requestCounter = newRequestCounter;
};

int ButtonFunction::jsonValueToInt(const nlohmann::json& value, int fallback) {
    /*
    * Cette fonction transforme un objet json contenant une valeur numérique en entier
    * si la valeur json contient un caractère non numérique (ex: 'a', 'b', ...), on renvoi le fallback (-1) par défaut
    */

    if (value.is_number_integer()) return value.get<int>(); //si la valeur déjà reçue est encodée en tant qu'entier JSON, juste retourner la conversion
    if (value.is_string()) { //si la valeur est un nombre, mais qu'elle est encodée en tant que string, il faut la transformer en entier
        try {
            return std::stoi(value.get<std::string>()); //stoi = string to int
        } catch (const std::exception&) { //si le stoi a eu une erreur: il y avait un autre caractère non numérique dans le champ json
            return fallback; //par défaut, le fallback est -1
        }
    }

    return fallback; //par défaut, le fallback est -1
}

void ButtonFunction::askForProjects() {
    /*
     * Cette fonction demande au serveur de donner la liste de projets associées au compte associé
     * elle est aussi utilisée pour rafraichîr la liste de projets si l'utilisateur crée un nouveau projet ou en efface un
    */

    if (!sock) return;

    Message m;
    m.command = "project.list"; //demande de reception des projets stockés
    m.id_requete = requestCounter++; //mettre à jour la rêquete et la mettre en tant que nouvelle id_requete
    m.data = {}; //payload vide

    std::optional<Message> reply = sock->send_and_wait(m); //envoi de la requete et attente de la récéption
    if (!reply) return;

    Message payload = *reply;
    if (payload.command != "project.list.ok") return;

    QVector<QString> projects;
    QVariantList ids;
    QVariantList roles;

    if (payload.data.contains("project_list") && payload.data["project_list"].is_array()) {
        for (const auto& project : payload.data["project_list"]) { //itérer sur les éléments du champ "project_list"
            if (!project.is_object()) continue; //si l'élément project est un objet JSON

            if (project.contains("name")) { //si l'élement contient un champ "name"
                projects.append(QString::fromStdString(project["name"].get<std::string>())); //mettre dans la liste l'élément "string" du champ name
            }

            if (project.contains("project_id")) { //ajouter aux ids l'id de l'élément reçu
                ids.append(this->jsonValueToInt(project["project_id"], -1)); //ajouter l'id aux ids déjà reçus
            } else if (project.contains("id_project")) { //fallback
                ids.append(this->jsonValueToInt(project["id_project"], -1));//ajouter l'id aux ids déjà reçus
            } else if (project.contains("id")) { //fallback
                ids.append(this->jsonValueToInt(project["id"], -1));//ajouter l'id aux ids déjà reçus
            }

            if (project.contains("current_role") && project["current_role"].is_string()) { //si le projet contient le rôle courant
                roles.append(QString::fromStdString(project["current_role"].get<std::string>())); //l'ajouter à la liste
            } else {
                roles.append(QString("spectator")); //fallback: mettre spectateur
            }
        }
    }

    projectVector = projects; // tous les projets reçus
    projectIds = ids; //tous les ids reçus
    projectRoles = roles; //tous les rôles reçus

    //signaux
    emit projectVectorChanged();
    emit projectIdsChanged();
    emit projectRolesChanged();
}

void ButtonFunction::createProject(QString name, QString owner, int width, int height, int scale) {
    /*
     * Cette fonction crée un projet avec les paramètres comme données, et utilise askForProjects() pour rafraîchir la liste
    */

    if (!sock) return;

    Message msg;
    msg.command = "project.create"; //demande de création d'un nouveau projet
    msg.id_requete = requestCounter++; //mettre à jour la rêquete et la mettre en tant que nouvelle id_requete
    msg.data = { //payload
        {"name", name.toStdString()}, //puisque qml utilise des QString, il faut convertir au std
        {"owner", owner.toStdString()}, //puisque qml utilise des QString, il faut convertir au std
        {"size", {
                     {"height", height}, //nlohmann::json gère automatiquement le type entier (int)
                     {"width", width} //nlohmann::json gère automatiquement le type entier (int)
                 }},
        {"scale", scale} //nlohmann::json gère automatiquement le type entier (int)
    };

    std::optional<Message> reply = sock->send_and_wait(msg); //envoi de la requete et attente de la récéption
    if (!reply) return;

    Message payload = *reply;

    projectWidth = width; //donnée en paramètre
    projectHeight = height; //donnée en paramètre
    projectScale = scale; //donnée en paramètre

    //signaux
    emit projectWidthChanged();
    emit projectHeightChanged();
    emit projectScaleChanged();

    if (payload.command == "project.create.ok") {
        set_projectId(this->jsonValueToInt(payload.data.value("id_project", nlohmann::json(-1)), -1)); //mettre l'id projet celui reçu de la part du serveur
        set_layerId(this->jsonValueToInt(payload.data.value("id_layer", nlohmann::json(-1)), -1)); //mettre l'id du layer celui reçu de la part du serveur
        askForProjects(); //refresh
    }
}

void ButtonFunction::deleteProject(int idProject) {
    /*
     * Cette fonction effaçe un projet du compte connecté
     * elle utilise également la fonction askForProjects() pour rafraichîr la liste de projets
    */

    if (!sock) return;

    Message msg;
    msg.command = "project.delete"; //demande d'éffacer un projet
    msg.id_requete = requestCounter++; //mettre à jour la rêquete et la mettre en tant que nouvelle id_requete
    msg.data = {
        {"id_project", idProject} //l'id du projet à éffacer
    };

    std::optional<Message> reply = sock->send_and_wait(msg);
    if (!reply) return;

    Message payload = *reply;
    if (payload.command == "project.delete.ok") {
        askForProjects(); //refresh après avoir éffacé
    }
}

// ==========================================================
// HELPERS PRIVÉS POUR openProject
// ==========================================================

// Parse les métadonnées du projet (dimensions, droits, rôle)
// et émet les signaux de changement correspondants.
void ButtonFunction::parseProjectMeta(const nlohmann::json& data) {
    if (data.contains("size") && data["size"].is_object()) {
        const auto& size = data["size"];
        if (size.contains("width"))  projectWidth  = size["width"].get<int>();
        if (size.contains("height")) projectHeight = size["height"].get<int>();
        emit projectWidthChanged();
        emit projectHeightChanged();
    }

    if (data.contains("scale") && data["scale"].is_number_integer()) {
        projectScale = data["scale"].get<int>();
        emit projectScaleChanged();
    }

    // can_edit : droits d'édition du projet pour cet utilisateur
    bool nextCanEdit = data.contains("can_edit") ? data["can_edit"].get<bool>() : true;
    if (canEditProject != nextCanEdit) {
        canEditProject = nextCanEdit;
        //signal
        emit canEditProjectChanged();
    }

    // current_role : rôle de l'utilisateur dans ce projet
    QString nextRole = currentProjectRole;
    if (data.contains("current_role") && data["current_role"].is_string())
        nextRole = QString::fromStdString(data["current_role"].get<std::string>());
    if (currentProjectRole != nextRole) {
        currentProjectRole = nextRole;
        emit currentProjectRoleChanged();
    }
}

// Construit la liste des pixels d'une couche pixel à partir du JSON.
QVariantList ButtonFunction::parseLayerPixels(const nlohmann::json& layerData) {
    QVariantList pixelsList;
    if (!layerData.contains("pixels") || !layerData["pixels"].is_object())
        return pixelsList;

    for (const auto& [coord, pixelData] : layerData["pixels"].items()) {
        QStringList parts = QString::fromStdString(coord).split(",");
        if (parts.size() != 2) continue;

        QVariantMap pixel;
        pixel["x"] = parts[0].toInt();
        pixel["y"] = parts[1].toInt();
        pixel["color"] = pixelData.contains("color") && pixelData["color"].is_string()
            ? QString::fromStdString(pixelData["color"].get<std::string>())
            : "#000000";
        pixel["alpha"] = pixelData.contains("alpha") && pixelData["alpha"].is_number_integer()
            ? pixelData["alpha"].get<int>()
            : 255;

        pixelsList.append(pixel);
    }
    return pixelsList;
}

// Construit la liste des objets d'une couche objet à partir du JSON.
QVariantList ButtonFunction::parseLayerObjects(const nlohmann::json& layerData) {
    QVariantList objectsList;
    if (!layerData.contains("objects") || !layerData["objects"].is_array())
        return objectsList;

    for (const auto& obj : layerData["objects"]) {
        if (!obj.is_object()) continue;
        QVariantMap objectMap;
        objectMap["x"]           = obj.value("x", 0);
        objectMap["y"]           = obj.value("y", 0);
        objectMap["scale"]       = obj.value("scale", 1.0);
        objectMap["rotation"]    = obj.value("rotation", 0.0);
        objectMap["spriteIndex"] = obj.value("spriteIndex", -1);
        objectsList.append(objectMap);
    }
    return objectsList;
}

// Parse l'ensemble des couches (pixels + objets) et l'ordre des couches.
void ButtonFunction::parseOpenedLayers(const nlohmann::json& data) {
    openedLayers.clear();
    openedLayersOrder.clear();

    if (data.contains("layers") && data["layers"].is_object()) {
        QVariantMap layersMap;

        for (auto& [layerIdStr, layerData] : data["layers"].items()) {
            QVariantMap layerMap;

            layerMap["name"] = layerData.contains("name") && layerData["name"].is_string()
                ? QString::fromStdString(layerData["name"].get<std::string>())
                : "Layer";

            layerMap["type"] = layerData.contains("type") && layerData["type"].is_string()
                ? QString::fromStdString(layerData["type"].get<std::string>())
                : "pixel";

            layerMap["pixels"]  = parseLayerPixels(layerData);
            layerMap["objects"] = parseLayerObjects(layerData);

            layersMap[QString::fromStdString(layerIdStr)] = layerMap;
        }

        openedLayers = layersMap; // sauvegarder la liste de couches
    }

    if (data.contains("layers_order") && data["layers_order"].is_array()) {
        for (const auto& id : data["layers_order"])
            openedLayersOrder.append(this->jsonValueToInt(id, -1));
    }
}

// Parse les sprites disponibles dans le projet.
void ButtonFunction::parseOpenedSprites(const nlohmann::json& data) {
    openedSprites.clear();
    if (!data.contains("sprites") || !data["sprites"].is_object()) return; // s'assurer que data contient un champ sprites et que la valeur associée au champ sprites est un objet JSON

    QVariantMap spritesMap;
    for (auto& [spriteIdStr, spriteData] : data["sprites"].items()) { // itérer sur les éléments de la valeur associée au champ sprites
        QVariantMap spriteMap;
        // si sprite contient un champ filename et la valeur associée au champ filename est un string alors on assigne la valeur du champ file_name, sinon assigner ""
        spriteMap["file_name"]    = spriteData.contains("file_name") && spriteData["file_name"].is_string() ? QString::fromStdString(spriteData["file_name"].get<std::string>()) : "";

        // si sprite contient un champ image_base64 et la valeur associée à ce champ est un string, on assigne la valeur associée à ce champ, sinon assigner ""
        spriteMap["image_base64"] = spriteData.contains("image_base64") && spriteData["image_base64"].is_string() ? QString::fromStdString(spriteData["image_base64"].get<std::string>()) : "";

        //sauvegarder
        spritesMap[QString::fromStdString(spriteIdStr)] = spriteMap;
    }
    openedSprites = spritesMap;
}

// ==========================================================
// openProject — orchestrateur principal
// ==========================================================

bool ButtonFunction::openProject(int idProject) {
    if (!sock) return false;

    // Envoi de la requête au serveur
    Message msg;
    msg.command    = "project.open";
    msg.id_requete = requestCounter++;
    msg.data       = {{"id_project", idProject}};

    std::optional<Message> reply = sock->send_and_wait(msg);
    if (!reply || reply->command != "project.open.ok") return false;

    const nlohmann::json& data = reply->data;

    set_projectId(idProject);

    // Parse métadonnées (taille, scale, droits, rôle)
    parseProjectMeta(data);

    // Détermine la couche active par défaut (première de l'ordre)
    if (data.contains("layers_order") && data["layers_order"].is_array() && !data["layers_order"].empty())
        set_layerId(this->jsonValueToInt(data["layers_order"][0], -1));
    else
        set_layerId(-1);

    // Parse et stocke couches + sprites
    parseOpenedLayers(data);
    parseOpenedSprites(data);

    //signaux
    emit openedLayersChanged();
    emit openedLayersOrderChanged();
    emit openedSpritesChanged();

    return true;
}

int ButtonFunction::joinProject(QString code) {
    /*
     * Cette fonction ajoute à la liste de projets un projet d'un autre utilisateur qui a partagé le code de son projet
     */

    if (!sock) return -1;

    Message msg;
    msg.command = "project.join_by_code"; // demande de rejoindre un projet
    msg.id_requete = requestCounter++; // mettre à jour la requst_counter et la mettre en tant que nouvelle id_requete
    msg.data = {
        {"code", code.toStdString()} // le code reçu
    };

    std::optional<Message> reply = sock->send_and_wait(msg); // envoi de la requete et attente de la récéption
    if (!reply) return -1;

    Message payload = *reply;
    if (payload.command != "project.join_by_code.ok") return -1; // si la mauvaise commande a été reçue

    if (payload.data.contains("id_project")) { // si data contient un champ id_project
        return this->jsonValueToInt(payload.data["id_project"], -1); // transformer la valeur associée au champ id_project et la retourner
    }
    return -1;
}

void ButtonFunction::renameProject(int idProject, QString newName) {
    /*
     *  Cette fonction renomme un projet et rafraîchit la liste de projets avec le projet rennommé
     */

    if (!sock) return;

    Message msg;
    msg.command = "project.rename"; // demande de renommer le projet
    msg.id_requete = requestCounter++; // mettre à jour la request_counter et la mettre en tant que nouvelle id_requete
    msg.data = {
        {"id_project", idProject}, // l'id du projet courant
        {"new_name", newName.toStdString()} // le nouveau nom donnée par l'utilisateur
    };

    std::optional<Message> reply = sock->send_and_wait(msg); // envoi de la requete et attente de la récéption
    if (!reply) return;

    Message payload = *reply;
    if (payload.command == "project.rename.ok") { // si la commande reçue est la bonne + pas d'érreur
        askForProjects(); // refresh
    }
}

QVariantList ButtonFunction::manageProject(int idProject) {
    /*
     * Fonction qui retourne la liste d'utilisateurs connectés au projet
     */

    QVariantList users; // résultat
    if (!sock) return users;

    Message msg;
    msg.command = "project.manage.list"; //demande de reçevoir les utilisateurs connectés
    msg.id_requete = requestCounter++; // mettre à jour la request_counter et la mettre en tant que nouvelle id_requete
    msg.data = {
        {"id_project", idProject} // l'id du projet courant
    };

    std::optional<Message> reply = sock->send_and_wait(msg); // envoi de la requete et attente de la récéption
    if (!reply) return users;

    Message payload = *reply;
    if (payload.command != "project.manage.list.ok") return users; // si la commande reçue n'est pas la bonne, retourner le fallback

    if (payload.data.contains("users_list") && payload.data["users_list"].is_array()) { //si data contient un champ users_list et la valeur associée à ce champ est un array
        for (const auto& user : payload.data["users_list"]) { // itérer sur la liste d'utilisateurs
            QVariantMap userMap;
            if (user.contains("id_user")) { // si user contient un champ id_user
                userMap["id_user"] = QString::fromStdString(user["id_user"].get<std::string>()); // extraire la valeur du champ et la transformer en QString
            }
            if (user.contains("username")) { // si user contient un champ username
                userMap["username"] = QString::fromStdString(user["username"].get<std::string>()); // extraire la valeur du champ et la transformer en QString
            }
            if (user.contains("role")) { // si user contient un champ role
                userMap["role"] = QString::fromStdString(user["role"].get<std::string>()); // extraire la valeur du champ et la transformer en QString
            }
            users.append(userMap); // attacher l'utilisateur courant à la liste
        }
    }

    projectUsers = users; //sauvegarder la résultat
    //signal
    emit projectUsersChanged();
    return users;
}

void ButtonFunction::set_role(int idProject, QString idTarget, QString role) {
    /*
     * Cette fonction change le rôle d'un utilisateur
     */

    if (!sock) return;

    Message msg;
    msg.command = "project.set_user_role"; // commande de changer le rôle d'un utilisateur
    msg.id_requete = requestCounter++; // mettre à jour la request_counter et la mettre en tant que nouvelle id_requete
    msg.data = {
        {"id_project", idProject}, //l'id du projet
        {"id_target", idTarget.toStdString()}, // la cible (utilisateur), changé en std::string
        {"role", role.toStdString()} // le nouveau rôle, transformé std::string
    };

    (void)sock->send_and_wait(msg); // envoi de la requete et attente de la récéption
}

QString ButtonFunction::shareProject(int idProject) {
    /*
     * Fonction qui demande au serveur de donner le code du projet pour le partager (l'afficher)
    */

    if (!sock) return "";

    Message msg;
    msg.command = "project.share"; // demander au projet de partager le projet
    msg.id_requete = requestCounter++;  // mettre à jour la request_counter et la mettre en tant que nouvelle id_requete
    msg.data = {
        {"id_project", idProject} // l'id du projet
    };

    std::optional<Message> reply = sock->send_and_wait(msg); // envoi de la requete et attente de la récéption
    if (!reply) return "";

    Message payload = *reply;
    if (payload.command != "project.share.ok") return ""; // s'assurer que la commande est ok

    if (payload.data.is_string()) { // si data est un string
        return QString::fromStdString(payload.data.get<std::string>()); // extraire data
    }
    return "";
}

void ButtonFunction::quitProject(int idProject) {
    /*
     * Fonction qui quite un projet
     */

    if (!sock) return;

    Message msg;
    msg.command = "project.quit"; // commande de quitter le projet
    msg.id_requete = requestCounter++; // mettre à jour la request_counter et la mettre en tant que nouvelle id_requete
    msg.data = {
        {"id_project", idProject} //l'id du projet
    };

    sock->send_msg(msg); // envoi de la requete et attente de la récéption
}


int ButtonFunction::duplicateProject(int idProject, QString newName) {
    /*
     * Fonction qui duplique un projet et qui refraichît la liste de projets
     */

    if (!sock) return -1;

    Message msg;
    msg.command = "project.duplicate"; // commande de dupliquer le projet
    msg.id_requete = requestCounter++; // mettre à jour la request_counter et la mettre en tant que nouvelle id_requete
    msg.data = {
        {"id_project", idProject}, // l'id du projet actuel
        {"new_name", newName.toStdString()} // le nouveau nom, transformé en std::string
    };

    std::optional<Message> reply = sock->send_and_wait(msg); // envoi de la requete et attente de la récéption
    if (!reply) return -1;

    Message payload = *reply;
    if (payload.command == "project.duplicate.ok") {
        askForProjects();
        return this->jsonValueToInt(payload.data.value("id_project", nlohmann::json(INVALID_ID)), INVALID_ID);
    }

    return -1;
}

int ButtonFunction::importProject(const QString& filePath) {
    /*
     * Fonction qui demande au serveur d'importer un projet à partir d'un fichier et rafraîshir la liste de projets
     */

    if (!sock) return -1;

    QFile file(filePath); // instantiation d'un QFile à partir du paramètre de chemin au fichier QString (constante et copie par référence)
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) return -1; // ouvrir le fichier avec un "bitwise OR" (|) pour combiner les "flags" QIODevice::ReadOnly et QIODevice::Text
    QString content = QString::fromUtf8(file.readAll()); // extraire le contenu
    file.close(); // fermer le fichier

    nlohmann::json parsedProjectData;
    try {
        parsedProjectData = nlohmann::json::parse(content.toStdString());
    } catch (const std::exception& e) {
        qWarning() << "ButtonFunction::importProject: JSON invalide dans le fichier:"
                   << filePath << "|" << e.what();
        return INVALID_ID;
    }

    Message msg;
    msg.command = "project.import"; // demande d'import du projet au serveur
    msg.id_requete = requestCounter++; // envoi de la requete et attente de la récéption
    msg.data = {
        {"project_data", parsedProjectData} // les données du projet lues du fichier
    };

    std::optional<Message> reply = sock->send_and_wait(msg); // envoi de la requete et attente de la récéption
    if (!reply) return -1;

    Message payload = *reply;
    if (payload.command == "project.import.ok") {
        askForProjects();
        return this->jsonValueToInt(payload.data.value("id_project", nlohmann::json(INVALID_ID)), INVALID_ID);
    }

    return -1;
}

void ButtonFunction::exportProject(int idProject, const QString& filePath) {
    /*
     * Fonction qui exporte un projet au format interne
     */
    if (!sock) return;

    Message msg;
    msg.command = "project.export"; // commande qui demande au serveur de d'exporter un projet
    msg.id_requete = requestCounter++; // envoi de la requete et attente de la récéption
    msg.data = {
        {"id_project", idProject} // l'id du projet actuel
    };

    std::optional<Message> reply = sock->send_and_wait(msg); // envoi de la requete et attente de la récéption
    if (!reply) return;

    Message payload = *reply;
    if (payload.command != "project.export.ok") return; // s'assurer que la commande est ok

    if (!payload.data.contains("project_data") || !payload.data["project_data"].is_object()) {
        qWarning() << "ButtonFunction::exportProject: project_data absent ou invalide";
        return;
    }

    const QString projectData = QString::fromStdString(payload.data["project_data"].dump(4));
    QFile file(filePath);

    // QFile se ferme automatiquement à la destruction (RAII Qt), mais on ferme explicitement pour clarté
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        qWarning() << "ButtonFunction::exportProject: impossible d'ouvrir le fichier en écriture:"
                   << filePath;
        return;
    }

    QTextStream out(&file);
    out << projectData;
    file.close(); // explicite pour flush garanti avant destruction
    qDebug() << "ButtonFunction::exportProject: projet exporté vers" << filePath;
}

bool ButtonFunction::exportProjectAsImage(int idProject, QString filePath) {
    /*
     * Cette fonction produit une image en partant du projet
     */

    if (!sock) return false;

    Message msg;
    msg.command = "project.export"; // commande qui demande au serveur d'exporter le projet
    msg.id_requete = requestCounter++;
    msg.data = {
        {"id_project", idProject} // id du projet
    };

    std::optional<Message> reply = sock->send_and_wait(msg); // envoi de la requete et attente de la récéption
    if (!reply) return false;

    Message payload = *reply;
    if (payload.command != "project.export.ok") return false; // s'assurer que la commande est ok
    if (!payload.data.contains("project_data") || !payload.data["project_data"].is_object()) return false; // s'assurer que data contient un champ project_data et que la valeur associée à ce champ est un objet JSON

    const nlohmann::json& projectData = payload.data["project_data"]; // copie par référence de la valeur du champ project_data
    if (!projectData.contains("size") || !projectData["size"].is_object()) return false; // s'assurer que project_data contient un champ size et que la valeur associée à ce champ est un objet JSON

    int width = this->jsonValueToInt(projectData["size"].value("width", -1), -1); // extraire la valeur
    int height = this->jsonValueToInt(projectData["size"].value("height", -1), -1); // extraire la valeur
    int scale = this->jsonValueToInt(projectData.value("scale", 1), 1); // extraire la valeur

    if (width <= 0 || height <= 0 || scale <= 0) return false; // si une des valeurs est érronée

    QImage image(width * scale, height * scale, QImage::Format_ARGB32); // instanciation d'un objet image
    image.fill(Qt::white);

    // Charger les sprites de base depuis res/sprites (même ordre que CanvasLogic)
    QVector<QImage> baseSprites;
    QDirIterator spriteIterator(QCoreApplication::applicationDirPath() + "/res/sprites",
                                QDir::Files | QDir::Dirs,
                                QDirIterator::Subdirectories);
    while (spriteIterator.hasNext()) {
        spriteIterator.next();
        QFileInfo info(spriteIterator.filePath());
        if (info.isFile() && info.suffix().compare("png", Qt::CaseInsensitive) == 0) {
            QImage sprite(spriteIterator.filePath());
            if (!sprite.isNull())
                baseSprites.append(sprite);
        }
    }

    // Retourne le décalage (offset) d'une couche sur un axe donné
    auto layerOffset = [](const nlohmann::json& layerData, const char* axis) -> int {
        if (!layerData.contains("decalage") || !layerData["decalage"].is_object()) return 0;
        return layerData["decalage"].value(axis, 0);
    };

    // Résout l'image d'un sprite à partir de son index local :
    // - indices < baseSprites.size() → sprite de base chargé depuis le disque
    // - indices >= baseSprites.size() → sprite importé stocké en base64 sur le serveur
    auto spriteImageForIndex = [&](int spriteIndex) -> QImage {
        if (spriteIndex >= 0 && spriteIndex < baseSprites.size())
            return baseSprites[spriteIndex];

        if (!projectData.contains("sprites") || !projectData["sprites"].is_object())
            return QImage();

        const nlohmann::json& sprites = projectData["sprites"];
        std::string spriteKey = std::to_string(spriteIndex - baseSprites.size());
        if (!sprites.contains(spriteKey))
            spriteKey = std::to_string(spriteIndex);
        if (!sprites.contains(spriteKey) || !sprites[spriteKey].is_object())
            return QImage();

        std::string encoded = sprites[spriteKey].value("image_base64", "");
        if (encoded.empty()) return QImage();

        QImage sprite;
        sprite.loadFromData(QByteArray::fromBase64(QByteArray::fromStdString(encoded)), "PNG");
        return sprite;
    };

    QPainter painter(&image);
    painter.setRenderHint(QPainter::SmoothPixmapTransform, false);

    auto drawLayerPixels = [&](const nlohmann::json& layerData) {
        if (!layerData.is_object() || !layerData.contains("pixels") || !layerData["pixels"].is_object()) return;

        int offsetX = layerOffset(layerData, "x");
        int offsetY = layerOffset(layerData, "y");

        for (const auto& [coord, pixelData] : layerData["pixels"].items()) {
            QStringList parts = QString::fromStdString(coord).split(",");
            if (parts.size() != 2) continue;

            bool okX = false;
            bool okY = false;
            int x = parts[0].toInt(&okX) + offsetX;
            int y = parts[1].toInt(&okY) + offsetY;
            if (!okX || !okY || x < 0 || y < 0 || x >= width || y >= height) continue;

            QString colorValue = "#000000";
            int alpha = 255;
            if (pixelData.is_object()) {
                if (pixelData.contains("color") && pixelData["color"].is_string())
                    colorValue = QString::fromStdString(pixelData["color"].get<std::string>());
                if (pixelData.contains("alpha") && pixelData["alpha"].is_number_integer())
                    alpha = pixelData["alpha"].get<int>();
            }

            QColor color(colorValue);
            if (!color.isValid()) color = QColor("#000000");
            color.setAlpha(alpha);

            for (int py = y * scale; py < (y + 1) * scale; ++py)
                for (int px = x * scale; px < (x + 1) * scale; ++px)
                    image.setPixelColor(px, py, color);
        }
    };

    auto drawLayerObjects = [&](const nlohmann::json& layerData) {
        if (!layerData.is_object() || !layerData.contains("objects") || !layerData["objects"].is_array()) return;

        int offsetX = layerOffset(layerData, "x");
        int offsetY = layerOffset(layerData, "y");

        for (const auto& obj : layerData["objects"]) {
            if (!obj.is_object()) continue;

            int spriteIndex = this->jsonValueToInt(obj.value("spriteIndex", nlohmann::json(-1)), -1);
            QImage spriteImage = spriteImageForIndex(spriteIndex);
            if (spriteImage.isNull()) continue;

            int objX         = obj.value("x", 0) + offsetX;
            int objY         = obj.value("y", 0) + offsetY;
            double objScale  = obj.contains("scale")    && obj["scale"].is_number()    ? obj["scale"].get<double>()    : 1.0;
            double objRotation = obj.contains("rotation") && obj["rotation"].is_number() ? obj["rotation"].get<double>() : 0.0;
            double drawW     = spriteImage.width()  * objScale * scale;
            double drawH     = spriteImage.height() * objScale * scale;

            painter.save();
            painter.translate(objX * scale, objY * scale);
            painter.rotate(objRotation);
            painter.drawImage(QRectF(-drawW / 2.0, -drawH / 2.0, drawW, drawH), spriteImage);
            painter.restore();
        }
    };

    auto drawLayer = [&](const nlohmann::json& layerData) {
        if (!layerData.is_object() || !layerData.value("visible", true)) return;
        std::string type = layerData.value("type", "pixel");
        if (type == "object")
            drawLayerObjects(layerData);
        else
            drawLayerPixels(layerData);
    };

    if (projectData.contains("layers_order") && projectData["layers_order"].is_array() &&
        projectData.contains("layers") && projectData["layers"].is_object()) {
        const nlohmann::json& layers = projectData["layers"];
        for (const auto& layerIdValue : projectData["layers_order"]) {
            std::string layerId = layerIdValue.is_string() ? layerIdValue.get<std::string>() : std::to_string(this->jsonValueToInt(layerIdValue, -1));
            if (layerId == "-1" || !layers.contains(layerId)) continue;
            drawLayer(layers[layerId]);
        }
    } else if (projectData.contains("layers") && projectData["layers"].is_object()) {
        for (const auto& [_, layerData] : projectData["layers"].items())
            drawLayer(layerData);
    }

    return image.save(filePath); // sauvegarder l'image
}
