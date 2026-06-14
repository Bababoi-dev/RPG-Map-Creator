#include "PixelHandler.hpp"

#include "ClientBroadcast.hpp"
#include "CommandUtils.hpp"

//-------------------------------------------------------------------------------
// Ce fichier gère les commandes de dessin et d’effacement sur les couches pixel.
// Les pixels sont traités par lots pour limiter le nombre de messages réseau.
//--------------------------------------------------------------------------------


// Traite les commandes commençant par "pixel.".
// Les pixels valides sont appliqués au canvas puis renvoyés aux clients.
bool handle_pixel_command(int client_fd,
                          const Message& msg,
                          const std::string& id_user,
                          CanvasManager& canvasManager) {

    // Applique un lot de pixels avec une couleur et une transparence données.
    if (msg.command == "pixel.draw_batch") {
        int id_project = json_to_int(msg.data, "id_project", -1);
        int id_layer   = json_to_int(msg.data, "id_layer", -1);
        std::string color = msg.data.value("color", "");
        int alpha = msg.data.value("alpha", -1);
        nlohmann::json pixels = msg.data.value("pixels", nlohmann::json::array());

        Message resp;
        resp.id_requete = msg.id_requete;

        // Vérifie que le projet, la couche, la couleur, l’alpha et la liste de pixels sont valides.
        if (id_project <= 0 || id_layer <= 0 || color.empty() || alpha < 0 || !pixels.is_array()) {
            resp.command = "pixel.draw_batch.error";
            resp.data = {{"text", "Invalid parameters"}};
            send_message(client_fd, resp);
            return true;
        }

        nlohmann::json applied;

        // Demande au CanvasManager d’appliquer uniquement les pixels valides.
        // La variable applied contient les pixels réellement modifiés.
        if (!canvasManager.setPixelsBatch(id_user, id_project, id_layer, pixels, color, alpha, applied)) {
            resp.command = "pixel.draw_batch.error";
            resp.data = {{"text", "No valid pixels applied"}};
            send_message(client_fd, resp);
            return true;
        }

        resp.command = "pixel.draw_batch.ok";
        resp.data = {
            {"id_layer", id_layer},
            {"pixels", applied}
        };
        send_message(client_fd, resp);

        Message broadcastMsg;
        broadcastMsg.command = "pixel.draw_batch";
        broadcastMsg.data = {
            {"id_project", id_project},
            {"id_layer", id_layer},
            {"pixels", applied}
        };
        // Diffuse seulement les pixels réellement appliqués pour synchroniser les autres clients.
        broadcast_project(client_fd, id_project, broadcastMsg);
        return true;
    }

    // Efface un lot de pixels sur une couche donnée.
    if (msg.command == "pixel.erase_batch") {
        int id_project = json_to_int(msg.data, "id_project", -1);
        int id_layer   = json_to_int(msg.data, "id_layer", -1);
        nlohmann::json pixels = msg.data.value("pixels", nlohmann::json::array());

        Message resp;
        resp.id_requete = msg.id_requete;

        if (id_project <= 0 || id_layer <= 0 || !pixels.is_array()) {
            resp.command = "pixel.erase_batch.error";
            resp.data = {{"text", "Invalid parameters"}};
            send_message(client_fd, resp);
            return true;
        }

        nlohmann::json applied;

        // Efface les pixels valides et récupère la liste exacte des pixels réellement supprimés.
        if (!canvasManager.erasePixelsBatch(id_user, id_project, id_layer, pixels, applied)) {
            resp.command = "pixel.erase_batch.error";
            resp.data = {{"text", "No valid pixels erased"}};
            send_message(client_fd, resp);
            return true;
        }

        resp.command = "pixel.erase_batch.ok";
        resp.data = {
            {"id_layer", id_layer},
            {"pixels", applied}
        };
        send_message(client_fd, resp);

        Message broadcastMsg;
        broadcastMsg.command = "pixel.erase_batch";
        broadcastMsg.data = {
            {"id_project", id_project},
            {"id_layer", id_layer},
            {"pixels", applied}
        };

        // Diffuse seulement les pixels réellement effacés pour synchroniser les autres clients.
        broadcast_project(client_fd, id_project, broadcastMsg);
        return true;
    }

    return false;
}

