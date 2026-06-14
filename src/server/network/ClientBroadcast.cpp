#include "ClientBroadcast.hpp"
#include "ClientState.hpp"
#include <iostream>
#include <mutex>
#include <string>
#include <vector>
#include <unistd.h>

//-------------------------------------------------------------------------
// Ce fichier contient les fonctions utilisées pour nettoyer les connexions clients
// et diffuser des messages aux utilisateurs connectés à un même projet.
//-------------------------------------------------------------------------

// Supprime toutes les traces d’un client déconnecté : session,
// projet ouvert, couche active et présence dans la liste des clients.
void cleanup_client_connection(int client_fd) {
    {
        // Protège l’accès aux structures globales partagées entre plusieurs threads clients.
        std::lock_guard<std::mutex> lock(sessions_mutex);
        sessions.erase(client_fd);
    }
    {
        // Protège l’accès aux structures globales partagées entre plusieurs threads clients.
        std::lock_guard<std::mutex> lock(opened_project_mutex);
        opened_project.erase(client_fd);
    }
    {
        // Protège l’accès aux structures globales partagées entre plusieurs threads clients.
        std::lock_guard<std::mutex> lock(active_layer_mutex);
        active_layer.erase(client_fd);
    }
    {
        // Protège l’accès aux structures globales partagées entre plusieurs threads clients.
        std::lock_guard<std::mutex> lock(clients_mutex);
        clients.erase(std::remove(clients.begin(), clients.end(), client_fd), clients.end());
    }

    close(client_fd);
    std::cout << "[server] client disconnected fd=" << client_fd << "\n";
}

// Envoie un message à tous les clients ayant le projet donné ouvert.
void broadcast_project(int sender, int id_project, const Message& msg) {
    (void)sender;
    std::vector<int> snapshot_clients;
    {
        // Protège l’accès aux structures globales partagées entre plusieurs threads clients.
        std::lock_guard<std::mutex> lock(clients_mutex);
        // Copie la liste des clients pour éviter de garder le mutex verrouillé
        // pendant les envois réseau.
        snapshot_clients = clients;
    }

    // Sélectionne uniquement les clients actuellement présents dans le projet concerné.
    std::vector<int> targets;
    {
        std::lock_guard<std::mutex> lock(opened_project_mutex);
        for (int fd : snapshot_clients) {
            auto it = opened_project.find(fd);
            if (it != opened_project.end() && it->second == id_project) {
                targets.push_back(fd);
            }
        }
    }

    // Mémorise les clients qui ne répondent plus afin de les nettoyer après la diffusion.
    std::vector<int> dead_clients;
    for (int fd : targets) {
        if (!send_message(fd, msg)) {
            dead_clients.push_back(fd);
        }
    }

    for (int fd : dead_clients) {
        cleanup_client_connection(fd);
    }
}

// Diffuse un message à tous les clients du projet sauf celui qui a déclenché l’action.
void broadcast_project_except_sender(int sender, int id_project, const Message& msg) {
    std::vector<int> snapshot_clients;

    {
        std::lock_guard<std::mutex> lock(clients_mutex);
        snapshot_clients = clients;
    }

    std::vector<int> targets;

    {
        std::lock_guard<std::mutex> lock(opened_project_mutex);
        for (int fd : snapshot_clients) {
            auto it = opened_project.find(fd);

            if (it != opened_project.end()
                && it->second == id_project
                && fd != sender)
            {
                targets.push_back(fd);
            }
        }
    }

    std::vector<int> dead_clients;
    for (int fd : targets) {
        if (!send_message(fd, msg)) {
            dead_clients.push_back(fd);
        }
    }

    for (int fd : dead_clients) {
        cleanup_client_connection(fd);
    }
}

// Envoie une notification ciblée à l’utilisateur dont le rôle vient de changer.
void notify_project_permission_change(int id_project, const std::string& id_target, const std::string& role) {
    const bool can_edit = (role == "owner" || role == "editor");

    std::vector<int> snapshot_clients;
    {
        std::lock_guard<std::mutex> lock(clients_mutex);
        snapshot_clients = clients;
    }

    std::vector<int> dead_clients;

    for (int fd : snapshot_clients) {
        bool same_project = false;
        {
            std::lock_guard<std::mutex> lock(opened_project_mutex);
            auto it = opened_project.find(fd);
            same_project = (it != opened_project.end() && it->second == id_project);
        }
        if (!same_project) continue;

        std::string session_user;
        if (!get_session_user(fd, session_user) || session_user != id_target) continue;

        Message msg;
        msg.command = "project.permission";
        msg.id_requete = 0;
        msg.data = {
            {"id_project", id_project},
            {"role", role},
            {"can_edit", can_edit}
        };

        if (!send_message(fd, msg)) {
            dead_clients.push_back(fd);
        }
    }

    for (int fd : dead_clients) {
        cleanup_client_connection(fd);
    }
}