#include "ProjectHandler.hpp"

#include "ClientBroadcast.hpp"
#include "ClientState.hpp"
#include "CommandUtils.hpp"

#include <mutex>

//----------------------------------------------------------------------------
//Ce fichier gère les commandes liées aux projets : création, ouverture,
// suppression, partage, import/export et gestion des rôles utilisateurs.
//----------------------------------------------------------------------------

// Analyse les commandes commençant par "project." et appelle les méthodes
// du ProjectManager pour modifier ou récupérer les données du projet.
bool handle_project_command(int client_fd,
                                   const Message& msg,
                                   const std::string& id_user,
                                   ProjectManager& projectManager) {


    // Crée un nouveau projet avec son nom, ses dimensions et son échelle.
    // Le créateur devient propriétaire du projet.
    if (msg.command == "project.create") {
        std::string name = msg.data.value("name", "");
        auto size = msg.data.value("size", nlohmann::json::object());
        int width  = size.value("width", 0);
        int height = size.value("height", 0);
        int scale  = msg.data.value("scale", 0);

        Message resp;
        resp.id_requete = msg.id_requete;

        int id_project = projectManager.createProject(id_user, name, width, height, scale);

        if (id_project < 0) {
            resp.command = "project.create.error";
            resp.data = {{"text", "Project could not be created"}};
            send_message(client_fd, resp);
            return true;
        }

        {
            std::lock_guard<std::mutex> lock(opened_project_mutex);

            // Marque ce projet comme projet actuellement ouvert par ce client.
            // Cette information sert ensuite aux diffusions ciblées par projet.
            opened_project[client_fd] = id_project;
        }


        // Récupère la première couche du projet pour permettre au client
        // de sélectionner directement une couche après la création.
        nlohmann::json project = projectManager.openProject(id_project, id_user);
        int first_layer_id = -1;
        if (project.contains("layers_order") &&
            project["layers_order"].is_array() &&
            !project["layers_order"].empty()) {
            first_layer_id = json_value_to_int(project["layers_order"][0], -1);
        }

        resp.command = "project.create.ok";
        resp.data = {
            {"id_project", id_project},
            {"id_layer", first_layer_id},
            {"users_list", project.value("users_list", nlohmann::json::object())},
            {"layers_order", project.value("layers_order", nlohmann::json::array())},
            {"shared_code", project.value("share_codes", nlohmann::json::object())}
        };
        send_message(client_fd, resp);
        return true;
    }

    // Renvoie la liste des projets auxquels l’utilisateur connecté a accès.
    if (msg.command == "project.list") {
        Message resp;
        resp.id_requete = msg.id_requete;
        resp.command = "project.list.ok";
        resp.data = {{"project_list", projectManager.listProjects(id_user)}};
        send_message(client_fd, resp);
        return true;
    }

    // Supprime un projet si l’utilisateur possède les droits nécessaires.
    if (msg.command == "project.delete") {
        int id_project = json_to_int(msg.data, "id_project", -1);

        Message resp;
        resp.id_requete = msg.id_requete;

        if (id_project <= 0) {
            resp.command = "project.delete.error";
            resp.data = {{"text", "Invalid project id"}};
            send_message(client_fd, resp);
            return true;
        }

        if (projectManager.deleteProject(id_user, id_project)) {
            resp.command = "project.delete.ok";
            resp.data = {{"text", "Project successfully deleted"}};
        } else {
            resp.command = "project.delete.error";
            resp.data = {{"text", "User not allowed to delete this project"}};
        }

        send_message(client_fd, resp);
        return true;
    }

    // Ouvre un projet existant et renvoie toutes ses données au client.
    // Si l’utilisateur n’a pas accès au projet, une erreur est renvoyée.
    if (msg.command == "project.open") {
        int id_project = json_to_int(msg.data, "id_project", -1);

        Message resp;
        resp.id_requete = msg.id_requete;

        if (id_project <= 0) {
            resp.command = "project.open.error";
            resp.data = {{"text", "Invalid project id"}};
            send_message(client_fd, resp);
            return true;
        }

        nlohmann::json project = projectManager.openProject(id_project, id_user);
        if (project.empty()) {
            resp.command = "project.open.error";
            resp.data = {{"text", "Project not found"}};
            send_message(client_fd, resp);
            return true;
        }

        {
            std::lock_guard<std::mutex> lock(opened_project_mutex);
            opened_project[client_fd] = id_project;
        }

        resp.command = "project.open.ok";
        resp.data = project;
        send_message(client_fd, resp);
        return true;
    }

    // Renomme un projet après validation de l’identifiant et du nouveau nom.
    if (msg.command == "project.rename") {
        int id_project = json_to_int(msg.data, "id_project", -1);
        std::string new_name = msg.data.value("new_name", "");

        Message resp;
        resp.id_requete = msg.id_requete;

        if (id_project <= 0 || new_name.empty()) {
            resp.command = "project.rename.error";
            resp.data = {{"text", "Invalid project id or name"}};
            send_message(client_fd, resp);
            return true;
        }

        if (projectManager.renameProject(id_user, id_project, new_name)) {
            resp.command = "project.rename.ok";
            resp.data = {{"text", "Project successfully renamed"}};
        } else {
            resp.command = "project.rename.error";
            resp.data = {{"text", "User not allowed to rename this project"}};
        }

        send_message(client_fd, resp);
        return true;
    }

    // Génère ou récupère un code de partage permettant à d’autres utilisateurs
    // de rejoindre le projet.
    if (msg.command == "project.share") {
        int id_project = json_to_int(msg.data, "id_project", -1);

        Message resp;
        resp.id_requete = msg.id_requete;

        if (id_project <= 0) {
            resp.command = "project.share.error";
            resp.data = {{"text", "Invalid project id"}};
            send_message(client_fd, resp);
            return true;
        }

        std::string data = projectManager.ShareCode(id_user, id_project);
        if (data.empty()) {
            resp.command = "project.share.error";
            resp.data = {{"text", "User not allowed to generate code for this project"}};
        } else {
            resp.command = "project.share.ok";
            resp.data = data;
        }

        send_message(client_fd, resp);
        return true;
    }

    // Permet à un utilisateur de rejoindre un projet grâce à un code de partage.
    // Le projet rejoint devient ensuite le projet ouvert du client.
    if (msg.command == "project.join_by_code") {
        std::string code = msg.data.value("code", "");

        Message resp;
        resp.id_requete = msg.id_requete;

        if (code.empty()) {
            resp.command = "project.join_by_code.error";
            resp.data = {{"text", "Code cannot be empty"}};
            send_message(client_fd, resp);
            return true;
        }

        int id_project = projectManager.joinProjectByCode(id_user, code);
        if (id_project < 0) {
            resp.command = "project.join_by_code.error";
            resp.data = {{"text", "Invalid code or user not allowed to join this project"}};
            send_message(client_fd, resp);
            return true;
        }

        nlohmann::json project = projectManager.openProject(id_project, id_user);

        {
            std::lock_guard<std::mutex> lock(opened_project_mutex);
            opened_project[client_fd] = id_project;
        }

        resp.command = "project.join_by_code.ok";
        resp.data = project;
        send_message(client_fd, resp);
        return true;
    }

    // Renvoie la liste détaillée des utilisateurs du projet avec leur rôle.
    // Seul le propriétaire peut accéder à cette gestion.
    if (msg.command == "project.manage.list") {
        int id_project = json_to_int(msg.data, "id_project", -1);

        Message resp;
        resp.id_requete = msg.id_requete;

        if (id_project <= 0) {
            resp.command = "project.manage.list.error";
            resp.data = {{"text", "Invalid project id"}};
            send_message(client_fd, resp);
            return true;
        }

        nlohmann::json project = projectManager.openProject(id_project, id_user);
        if (project.empty()) {
            resp.command = "project.manage.list.error";
            resp.data = {{"text", "Project not found or access denied"}};
            send_message(client_fd, resp);
            return true;
        }

        nlohmann::json users_list = project.value("users_list", nlohmann::json::object());
        std::string owner = users_list.value("owner", "");
        if (owner != id_user) {
            resp.command = "project.manage.list.error";
            resp.data = {{"text", "Only owner can manage users"}};
            send_message(client_fd, resp);
            return true;
        }

        // Transforme la structure owner/editors/spectators en une liste uniforme
        // plus simple à afficher côté client.
        nlohmann::json users = nlohmann::json::array();
        if (!owner.empty()) {
            users.push_back({
                {"id_user", owner},
                {"username", projectManager.getUsernameById(owner)},
                {"role", "owner"}
            });
        }

        for (const auto& u : users_list.value("editors", nlohmann::json::array()))
            users.push_back({
                {"id_user", u.get<std::string>()},
                {"username", projectManager.getUsernameById(u.get<std::string>())},
                {"role", "editor"}
            });

        for (const auto& u : users_list.value("spectators", nlohmann::json::array()))
            users.push_back({
                {"id_user", u.get<std::string>()},
                {"username", projectManager.getUsernameById(u.get<std::string>())},
                {"role", "spectator"}
            });

        resp.command = "project.manage.list.ok";
        resp.data = {{"users_list", users}};
        send_message(client_fd, resp);
        return true;
    }

    // Modifie le rôle d’un utilisateur dans le projet.
    // Cette action est réservée au propriétaire.
    if (msg.command == "project.set_user_role") {
        int id_project = json_to_int(msg.data, "id_project", -1);
        std::string id_target = msg.data.value("id_target", "");
        std::string role = msg.data.value("role", "");

        Message resp;
        resp.id_requete = msg.id_requete;

        if (id_project <= 0 || id_target.empty() || role.empty()) {
            resp.command = "project.set_user_role.error";
            resp.data = {{"text", "Invalid parameters"}};
            send_message(client_fd, resp);
            return true;
        }

        nlohmann::json project = projectManager.openProject(id_project, id_user);
        if (project.empty() || project["users_list"].value("owner", "") != id_user) {
            resp.command = "project.set_user_role.error";
            resp.data = {{"text", "Only owner can manage users"}};
            send_message(client_fd, resp);
            return true;
        }

        bool success = projectManager.setUserRole(id_user, id_project, id_target, role);
        if (!success) {
            resp.command = "project.set_user_role.error";
            resp.data = {{"text", "Could not update user role"}};
            send_message(client_fd, resp);
            return true;
        }

        resp.command = "project.set_user_role.ok";
        resp.data = {{"text", "User role successfully updated"}};
        send_message(client_fd, resp);

        // Informe immédiatement l’utilisateur concerné que ses permissions ont changé.
        notify_project_permission_change(id_project, id_target, role);

        return true;
    }

    // Retire l’utilisateur du projet, sauf s’il est propriétaire.
    // Si le projet était ouvert, il est retiré de l’état du client.
    if (msg.command == "project.quit") {
        int id_project = json_to_int(msg.data, "id_project", -1);

        Message resp;
        resp.id_requete = msg.id_requete;

        if (id_project <= 0) {
            resp.command = "project.quit.error";
            resp.data = {{"text", "Invalid project id"}};
            send_message(client_fd, resp);
            return true;
        }

        if (!projectManager.QuitProject(id_user, id_project)) {
            resp.command = "project.quit.error";
            resp.data = {{"text", "Could not quit project (owner cannot quit)"}};
            send_message(client_fd, resp);
            return true;
        }

        {
            std::lock_guard<std::mutex> lock(opened_project_mutex);
            auto it = opened_project.find(client_fd);
            if (it != opened_project.end() && it->second == id_project) {
                opened_project.erase(it);
            }
        }

        resp.command = "project.quit.ok";
        resp.data = {{"text", "Project quit successfully"}};
        send_message(client_fd, resp);
        return true;
    }

    // Crée une copie du projet demandé et ouvre automatiquement cette copie côté client.
    if (msg.command == "project.duplicate") {
        int id_project = json_to_int(msg.data, "id_project", -1);

        Message resp;
        resp.id_requete = msg.id_requete;

        if (id_project <= 0) {
            resp.command = "project.duplicate.error";
            resp.data = {{"text", "Invalid project id"}};
            send_message(client_fd, resp);
            return true;
        }

        std::string new_name = msg.data.value("new_name", "");

        int new_id_project = projectManager.duplicateProject(id_user, id_project, new_name);
        if (new_id_project < 0) {
            resp.command = "project.duplicate.error";
            resp.data = {{"text", "Project not found or access denied"}};
            send_message(client_fd, resp);
            return true;
        }

        {
            std::lock_guard<std::mutex> lock(opened_project_mutex);
            opened_project[client_fd] = new_id_project;
        }

        resp.command = "project.duplicate.ok";
        resp.data = {{"id_project", new_id_project}};
        send_message(client_fd, resp);
        return true;
    }

    // Importe un projet depuis des données JSON envoyées par le client.
    // Le projet importé devient le projet courant du client.
    if (msg.command == "project.import") {
        json project_data = msg.data.value("project_data", nlohmann::json::object());

        Message resp;
        resp.id_requete = msg.id_requete;

        int id_project = projectManager.importProject(id_user, project_data);
        if (id_project < 0) {
            resp.command = "project.import.error";
            resp.data = {{"text", "Project import failed (invalid data)"}};
            send_message(client_fd, resp);
            return true;
        }

        {
            std::lock_guard<std::mutex> lock(opened_project_mutex);
            opened_project[client_fd] = id_project;
        }

        resp.command = "project.import.ok";
        resp.data = {{"id_project", id_project}};
        send_message(client_fd, resp);
        return true;
    }

    // Exporte toutes les données d’un projet accessible à l’utilisateur.
    // Ces données pourront ensuite être sauvegardées ou réimportées.
    if (msg.command == "project.export") {
        int id_project = json_to_int(msg.data, "id_project", -1);

        Message resp;
        resp.id_requete = msg.id_requete;

        if (id_project <= 0) {
            resp.command = "project.export.error";
            resp.data = {{"text", "Invalid project id"}};
            send_message(client_fd, resp);
            return true;
        }

        nlohmann::json project = projectManager.exportProject(id_user, id_project);
        if (project.empty()) {
            resp.command = "project.export.error";
            resp.data = {{"text", "Project not found or access denied"}};
            send_message(client_fd, resp);
            return true;
        }

        resp.command = "project.export.ok";
        resp.data = {{"project_data", project}};
        send_message(client_fd, resp);
        return true;
    }

    return false;
}

