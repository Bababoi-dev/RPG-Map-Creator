#include "ObjectHandler.hpp"

#include "ClientBroadcast.hpp"
#include "CommandUtils.hpp"

#include <cstdlib>

//-----------------------------------------------------------------------------------------
// Gère les commandes liées aux objets graphiques : ajout,
// suppression, déplacement, redimensionnement, rotation, collage et import de sprites.
//-----------------------------------------------------------------------------------------


// Traite les commandes commençant par "object." ou "sprite.".
// Les modifications sont appliquées au canvas puis diffusées aux clients du projet.
bool handle_object_command(int client_fd,
                           const Message& msg,
                           const std::string& id_user,
                           ProjectManager& projectManager,
                           CanvasManager& canvasManager) {

    // Ajoute un nouvel objet graphique dans une couche objet.
    // Un identifiant est généré côté serveur pour distinguer l’objet.
    if (msg.command == "object.add") {
        int id_project = json_to_int(msg.data, "id_project", -1);
        int id_layer = json_to_int(msg.data, "id_layer", -1);

        Message resp;
        resp.id_requete = msg.id_requete;

        if (id_project <= 0 || id_layer <= 0) {
            resp.command = "object.add.error";
            resp.data = {{"text", "Invalid parameters"}};
            send_message(client_fd, resp);
            return true;
        }

        // Regroupe toutes les propriétés de l’objet dans une structure JSON :
        // position, échelle, rotation et sprite utilisé.
        nlohmann::json object_data = {
            {"id", std::to_string(std::rand())},
            {"x", msg.data.value("x", 0)},
            {"y", msg.data.value("y", 0)},
            {"scale", msg.data.value("scale", 1.0)},
            {"rotation", msg.data.value("rotation", 0.0)},
            {"spriteIndex", msg.data.value("spriteIndex", -1)}
        };

        if (!canvasManager.addObject(id_user, id_project, id_layer, object_data)) {
            resp.command = "object.add.error";
            resp.data = {{"text", "Could not add object"}};
            send_message(client_fd, resp);
            return true;
        }

        resp.command = "object.add.ok";
        resp.data = {
            {"id_layer", id_layer},
            {"object", object_data}
        };
        send_message(client_fd, resp);

        Message broadcastMsg;
        broadcastMsg.command = "object.add";
        broadcastMsg.data = {
            {"id_project", id_project},
            {"id_layer", id_layer},
            {"id_object", object_data["id"]},
            {"spriteIndex", object_data["spriteIndex"]},
            {"x", object_data["x"]},
            {"y", object_data["y"]},
            {"scale", object_data["scale"]},
            {"rotation", object_data["rotation"]}
        };
        broadcast_project(client_fd, id_project, broadcastMsg);
        return true;
    }

    // Importe un nouveau sprite envoyé par le client en base64.
    // Le serveur lui attribue le premier index disponible dans le projet.
    if (msg.command == "sprite.import") {
        int id_project = json_to_int(msg.data, "id_project", -1);
        std::string image_base64 = msg.data.value("image_base64", "");
        std::string file_name = msg.data.value("file_name", "");

        Message resp;
        resp.id_requete = msg.id_requete;

        if (id_project <= 0 || image_base64.empty() || file_name.empty()) {
            resp.command = "sprite.import.error";
            resp.data = {{"text", "Invalid parameters"}};
            send_message(client_fd, resp);
            return true;
        }

        nlohmann::json project = projectManager.openProject(id_project, id_user);
        if (project.empty()) {
            resp.command = "sprite.import.error";
            resp.data = {{"text", "Project not found or access denied"}};
            send_message(client_fd, resp);
            return true;
        }

        int sprite_index = 0;
        if (project.contains("sprites") && project["sprites"].is_object()) {
            // Cherche le premier index libre pour éviter d’écraser un sprite déjà existant.
            while (project["sprites"].contains(std::to_string(sprite_index))) {
                sprite_index++;
            }
        }

        if (!canvasManager.addSprite(id_user, id_project, sprite_index, file_name, image_base64)) {
            resp.command = "sprite.import.error";
            resp.data = {{"text", "Could not import sprite"}};
            send_message(client_fd, resp);
            return true;
        }

        resp.command = "sprite.import.ok";
        resp.data = {
            {"text", "Sprite imported"},
            {"sprite_index", sprite_index}
        };
        send_message(client_fd, resp);

        Message broadcastMsg;
        broadcastMsg.command = "sprite.import";
        broadcastMsg.data = {
            {"id_project", id_project},
            {"sprite_index", sprite_index},
            {"file_name", file_name},
            {"image_base64", image_base64}
        };
        broadcast_project(client_fd, id_project, broadcastMsg);
        return true;
    }

    // Supprime un ou plusieurs objets à partir de leurs identifiants.
    // Seuls les objets réellement supprimés sont confirmés et diffusés.
    if (msg.command == "object.delete") {
        int id_project = json_to_int(msg.data, "id_project", -1);
        int id_layer = json_to_int(msg.data, "id_layer", -1);
        nlohmann::json object_ids = msg.data.value("object_ids", nlohmann::json::array());

        Message resp;
        resp.id_requete = msg.id_requete;

        if (id_project <= 0 || id_layer <= 0 || !object_ids.is_array() || object_ids.empty()) {
            resp.command = "object.delete.error";
            resp.data = {{"text", "Invalid parameters"}};
            send_message(client_fd, resp);
            return true;
        }

        nlohmann::json deleted_ids = nlohmann::json::array();

        // Convertit chaque identifiant en chaîne de caractères pour accepter
        // les ids reçus sous forme de nombre ou de texte.
        for (const auto& id_value : object_ids) {
            std::string id_object;

            if (id_value.is_string())
                id_object = id_value.get<std::string>();
            else if (id_value.is_number_integer())
                id_object = std::to_string(id_value.get<int>());
            else
                continue;

            if (canvasManager.deleteObject(id_user, id_project, id_layer, id_object)) {
                deleted_ids.push_back(id_object);
            }
        }

        if (deleted_ids.empty()) {
            resp.command = "object.delete.error";
            resp.data = {{"text", "Could not delete objects"}};
            send_message(client_fd, resp);
            return true;
        }

        resp.command = "object.delete.ok";
        resp.data = {{"object_ids", deleted_ids}};
        send_message(client_fd, resp);

        Message broadcastMsg;
        broadcastMsg.command = "object.delete";
        broadcastMsg.data = {
            {"id_project", id_project},
            {"id_layer", id_layer},
            {"object_ids", deleted_ids}
        };
        broadcast_project(client_fd, id_project, broadcastMsg);
        return true;
    }

    // Modifie l’échelle d’un ou plusieurs objets.
    // Les informations utiles sont conservées pour mettre à jour l’affichage côté client.
    if (msg.command == "object.resize") {
        int id_project = json_to_int(msg.data, "id_project", -1);
        int id_layer = json_to_int(msg.data, "id_layer", -1);
        nlohmann::json objects = msg.data.value("objects", nlohmann::json::array());

        Message resp;
        resp.id_requete = msg.id_requete;

        if (id_project <= 0 || id_layer <= 0 || !objects.is_array() || objects.empty()) {
            resp.command = "object.resize.error";
            resp.data = {{"text", "Invalid parameters"}};
            send_message(client_fd, resp);
            return true;
        }

        nlohmann::json resized_objects = nlohmann::json::array();

        for (const auto& obj : objects) {
            std::string id_object;
            if (obj.contains("id")) {
                if (obj["id"].is_string())
                    id_object = obj["id"].get<std::string>();
                else if (obj["id"].is_number_integer())
                    id_object = std::to_string(obj["id"].get<int>());
            }

            double new_scale = obj.value("scale", 1.0);

            if (id_object.empty())
                continue;

            if (canvasManager.scaleObject(id_user, id_project, id_layer, id_object, new_scale)) {
                resized_objects.push_back({
                    {"id", id_object},
                    {"scale", new_scale},
                    {"x", obj.value("x", 0)},
                    {"y", obj.value("y", 0)},
                    {"rotation", obj.value("rotation", 0.0)},
                    {"spriteIndex", obj.value("spriteIndex", -1)}
                });
            }
        }

        if (resized_objects.empty()) {
            resp.command = "object.resize.error";
            resp.data = {{"text", "Could not resize objects"}};
            send_message(client_fd, resp);
            return true;
        }

        resp.command = "object.resize.ok";
        resp.data = {{"objects", resized_objects}};
        send_message(client_fd, resp);

        Message broadcastMsg;
        broadcastMsg.command = "object.resize";
        broadcastMsg.data = {
            {"id_project", id_project},
            {"id_layer", id_layer},
            {"objects", resized_objects}
        };
        broadcast_project(client_fd, id_project, broadcastMsg);
        return true;
    }

    // Déplace un ou plusieurs objets vers de nouvelles coordonnées.
    if (msg.command == "object.move") {
        int id_project = json_to_int(msg.data, "id_project", -1);
        int id_layer = json_to_int(msg.data, "id_layer", -1);
        nlohmann::json objects = msg.data.value("objects", nlohmann::json::array());

        Message resp;
        resp.id_requete = msg.id_requete;

        if (id_project <= 0 || id_layer <= 0 || !objects.is_array() || objects.empty()) {
            resp.command = "object.move.error";
            resp.data = {{"text", "Invalid parameters"}};
            send_message(client_fd, resp);
            return true;
        }

        nlohmann::json moved_objects = nlohmann::json::array();

        for (const auto& obj : objects) {
            std::string id_object;
            if (obj.contains("id")) {
                if (obj["id"].is_string())
                    id_object = obj["id"].get<std::string>();
                else if (obj["id"].is_number_integer())
                    id_object = std::to_string(obj["id"].get<int>());
            }

            int new_x = obj.value("x", 0);
            int new_y = obj.value("y", 0);

            if (id_object.empty())
                continue;

            if (canvasManager.moveObject(id_user, id_project, id_layer, id_object, new_x, new_y)) {
                moved_objects.push_back({
                    {"id", id_object},
                    {"x", new_x},
                    {"y", new_y}
                });
            }
        }

        if (moved_objects.empty()) {
            resp.command = "object.move.error";
            resp.data = {{"text", "Could not move objects"}};
            send_message(client_fd, resp);
            return true;
        }

        resp.command = "object.move.ok";
        resp.data = {{"objects", moved_objects}};
        send_message(client_fd, resp);

        Message broadcastMsg;
        broadcastMsg.command = "object.move";
        broadcastMsg.data = {
            {"id_project", id_project},
            {"id_layer", id_layer},
            {"objects", moved_objects}
        };
        broadcast_project(client_fd, id_project, broadcastMsg);
        return true;
    }

    // Modifie la rotation d’un ou plusieurs objets.
    if (msg.command == "object.rotate") {
        int id_project = json_to_int(msg.data, "id_project", -1);
        int id_layer = json_to_int(msg.data, "id_layer", -1);
        nlohmann::json objects = msg.data.value("objects", nlohmann::json::array());

        Message resp;
        resp.id_requete = msg.id_requete;

        if (id_project <= 0 || id_layer <= 0 || !objects.is_array() || objects.empty()) {
            resp.command = "object.rotate.error";
            resp.data = {{"text", "Invalid parameters"}};
            send_message(client_fd, resp);
            return true;
        }

        nlohmann::json rotated_objects = nlohmann::json::array();

        for (const auto& obj : objects) {
            std::string id_object;
            if (obj.contains("id")) {
                if (obj["id"].is_string())
                    id_object = obj["id"].get<std::string>();
                else if (obj["id"].is_number_integer())
                    id_object = std::to_string(obj["id"].get<int>());
            }

            double new_rotation = obj.value("rotation", 0.0);

            if (id_object.empty())
                continue;

            if (canvasManager.rotateObject(id_user, id_project, id_layer, id_object, new_rotation)) {
                rotated_objects.push_back({
                    {"id", id_object},
                    {"rotation", new_rotation},
                    {"x", obj.value("x", 0)},
                    {"y", obj.value("y", 0)},
                    {"scale", obj.value("scale", 1.0)},
                    {"spriteIndex", obj.value("spriteIndex", -1)}
                });
            }
        }

        if (rotated_objects.empty()) {
            resp.command = "object.rotate.error";
            resp.data = {{"text", "Could not rotate objects"}};
            send_message(client_fd, resp);
            return true;
        }

        resp.command = "object.rotate.ok";
        resp.data = {{"objects", rotated_objects}};
        send_message(client_fd, resp);

        Message broadcastMsg;
        broadcastMsg.command = "object.rotate";
        broadcastMsg.data = {
            {"id_project", id_project},
            {"id_layer", id_layer},
            {"objects", rotated_objects}
        };
        
        broadcast_project(client_fd, id_project, broadcastMsg);
        return true;
    }

    // Colle une copie d’un ou plusieurs objets.
    // De nouveaux identifiants sont générés pour éviter les conflits avec les objets originaux.
    if (msg.command == "object.paste") {
        int id_project = json_to_int(msg.data, "id_project", -1);
        int id_layer = json_to_int(msg.data, "id_layer", -1);
        nlohmann::json objects = msg.data.value("objects", nlohmann::json::array());

        Message resp;
        resp.id_requete = msg.id_requete;

        if (id_project <= 0 || id_layer <= 0 || !objects.is_array() || objects.empty()) {
            resp.command = "object.paste.error";
            resp.data = {{"text", "Invalid parameters"}};
            send_message(client_fd, resp);
            return true;
        }

        nlohmann::json pasted_objects = nlohmann::json::array();

        for (const auto& obj : objects) {
            nlohmann::json object_data = {
                {"id", std::to_string(std::rand())},
                {"x", obj.value("x", 0)},
                {"y", obj.value("y", 0)},
                {"scale", obj.value("scale", 1.0)},
                {"rotation", obj.value("rotation", 0.0)},
                {"spriteIndex", obj.value("spriteIndex", -1)}
            };

            if (canvasManager.addObject(id_user, id_project, id_layer, object_data)) {
                pasted_objects.push_back(object_data);
            }
        }

        if (pasted_objects.empty()) {
            resp.command = "object.paste.error";
            resp.data = {{"text", "Could not paste objects"}};
            send_message(client_fd, resp);
            return true;
        }

        resp.command = "object.paste.ok";
        resp.data = {{"objects", pasted_objects}};
        send_message(client_fd, resp);

        Message broadcastMsg;
        broadcastMsg.command = "object.paste";
        broadcastMsg.data = {
            {"id_project", id_project},
            {"id_layer", id_layer},
            {"objects", pasted_objects}
        };
        broadcast_project(client_fd, id_project, broadcastMsg);
        return true;
    }

    return false;
}

