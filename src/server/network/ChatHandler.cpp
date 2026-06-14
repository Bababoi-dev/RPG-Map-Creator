#include "ChatHandler.hpp"

#include "ClientBroadcast.hpp"
#include "CommandUtils.hpp"

#include <iostream>
#include <stdexcept>
#include <string>

//----------------------------------------------------------------------------------
// Ce fichier gère les commandes du système de chat : récupération de l’historique
// et enregistrement/diffusion des nouveaux messages.
//----------------------------------------------------------------------------------


// Traite les commandes commençant par "chat.".
bool handle_chat_command(int client_fd,
                         const Message& msg,
                         ChatManager& chatManager) {

    // Récupère tous les messages enregistrés pour un projet donné.
    if (msg.command == "chat.get_all"){
        int id_project = json_to_int(msg.data, "id_project", -1);

        // Demande au ChatManager l’historique des messages du projet.
        nlohmann::json new_messages = chatManager.give_messages(id_project);

        Message reply;
        reply.id_requete = msg.id_requete;

        if(new_messages == -1){
            reply.command = "chat.get_all.error";
            reply.data = {{"text", "Could not get messages"}};
            send_message(client_fd, reply);
            return true;
        }

        reply.command = "chat.get_all.ok";
        reply.data = {{"messages", new_messages}};
        send_message(client_fd, reply);
        return true;
    }

    // Reçoit un nouveau message de chat envoyé par un client.
    if (msg.command == "chat.give_message"){
        int id_project = json_to_int(msg.data, "id_project", -1);

        std::string chat_message_text;
        int chat_message_id = -1;
        std::string chat_message_author;
        std::string chat_message_author_role;
        std::string chat_message_time;

        // Extrait les informations du message reçu : texte, auteur, rôle et date.
        // Le try/catch évite un crash si le JSON reçu est incomplet ou mal formé.

        try{
            const auto& extracted_data = msg.data.at("new_chat_message");

            chat_message_text = extracted_data["text"];
            chat_message_id = extracted_data["id"];
            chat_message_author = extracted_data["username"];
            chat_message_author_role = extracted_data["role"];
            chat_message_time = extracted_data["date"];
        }
        catch(const std::exception& except){
            return true;
        };


        Message reply;
        reply.id_requete = msg.id_requete;

        // Sauvegarde le message dans le stockage du chat avant de prévenir les autres clients.
        if(!chatManager.save_messages(chat_message_text, chat_message_id, chat_message_author, chat_message_author_role, chat_message_time, id_project)){
            reply.command = "chat.give_message.error";
            reply.data = {{"text", "Could not save messages"}};
            send_message(client_fd, reply);
            return true;
        };

        reply.command = "chat.give_message.ok";
        reply.data = {};
        send_message(client_fd, reply);

        Message broadcastMsg;
        broadcastMsg.command = "chat.give_message.broadcast";
        broadcastMsg.data = {{"id_project", id_project}};

        // Informe les clients du projet qu’un nouveau message est disponible.
        // Ils pourront ensuite rafraîchir leur affichage du chat.
        broadcast_project(client_fd, id_project, broadcastMsg);
        return true;
    }

    return false;
}
