#include <unistd.h>
#include "../../common/Message.hpp"
#include "../storage/ProjectManager.hpp"
#include "../storage/UserManager.hpp"
#include "../storage/CanvasManager.hpp"
#include "../storage/ChatManager.hpp"
#include "../network/Thread_client.hpp"
#include "../network/ClientBroadcast.hpp"
#include "../network/CommandHandlers.hpp"

#include <iostream>
#include <string>

// ---------------- Main per-client loop ----------------

// Fonction principale exécutée dans un thread dédié à un client.
// Elle reçoit les messages du client, identifie la commande demandée,
// puis la redirige vers le handler correspondant.
void handle_client(int client_fd, UserManager& userManager, ProjectManager& projectManager, CanvasManager& canvasManager, ChatManager& chatManager) {
    // Enregistre le descripteur du client afin de pouvoir lui envoyer des messages ou diffuser des mises à jour aux autres clients.
    register_client_connection(client_fd);

    std::cout << "[server] client thread started fd=" << client_fd << "\n";

    // Boucle de réception : tant que le client reste connecté,
    // le serveur attend des messages et traite chaque commande reçue.
    while (true) {

        // Attend un message envoyé par le client.
        // Si aucun message n’est reçu, cela signifie que le client s’est déconnecté.
        auto opt = receive_message(client_fd);
        if (!opt) break;

        Message msg = *opt;



        // Les commandes d’authentification sont traitées en premier,
        // car elles ne nécessitent pas encore d’utilisateur connecté.
        if (handle_auth_command(client_fd, msg, userManager, projectManager, canvasManager)) {
            continue;
        }

        // Toutes les commandes suivantes nécessitent une session valide.
        // Si le client n’est pas connecté, une erreur est renvoyée.
        std::string id_user;
        if (!require_logged_user(client_fd, msg, id_user)) {
            continue;
        }

        // Chaque handler vérifie si la commande le concerne.
        // Dès qu’une commande est traitée, on passe au message suivant.


        if (handle_project_command(client_fd, msg, id_user, projectManager)) {
            continue;
        }

        if (handle_layer_command(client_fd, msg, id_user, projectManager, canvasManager)) {
            continue;
        }

        if (handle_pixel_command(client_fd, msg, id_user, canvasManager)) {
            continue;
        }

        if (handle_object_command(client_fd, msg, id_user, projectManager, canvasManager)) {
            continue;
        }

        if (handle_chat_command(client_fd, msg, chatManager)) {
            continue;
        }

        // Si aucun handler ne reconnaît la commande, le serveur renvoie
        // une erreur générique au client.
        {
            Message resp;
            resp.id_requete = msg.id_requete;
            resp.command = "error";
            resp.data = {{"text", "Unknown command"}, {"command", msg.command}};
            send_message(client_fd, resp);
        }
    }
    
    // Nettoie l’état du client après sa déconnexion : session,
    // projet ouvert, couche active et verrous éventuels.
    cleanup_client_session(client_fd, canvasManager);
};
