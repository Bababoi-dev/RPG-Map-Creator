#include "Message.hpp"

/*

Ce serveur implémente une architecture TCP multi-clients simple :

- 1 thread principal :
    → accepte les connexions entrantes
- 1 thread par client :
    → reçoit les messages
    → envoie un ACK (ack c'est la reponse)
    → diffuse (broadcast) aux autres clients

Le protocole utilisé repose sur :
- JSON pour la structure des messages
- Framing : 4 bytes (longueur) + payload JSON


*/

#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>

#include <iostream>
#include <vector>
#include <thread>
#include <mutex>
#include <algorithm>


std::vector<int> clients;
std::mutex clients_mutex;

/*
-------------------------------------------------------------------------------
broadcast(sender, msg)

Diffuse un message à tous les clients sauf l'expéditeur.

Rôle :
- Synchronisation temps réel
- Propagation des actions collaboratives

Important :
- On protège l’accès à la liste avec un mutex.
- Si l’envoi échoue, on ignore pour l’instant.
  (Amélioration possible : supprimer les clients morts)
-------------------------------------------------------------------------------
*/
void broadcast(int sender, const Message& msg) {
    std::lock_guard<std::mutex> lock(clients_mutex);

    for (int fd : clients) {
        if (fd != sender) {
            send_message(fd, msg);
        }
    }
}

/*

handle_client(client_fd)

Boucle principale pour un client donné.


1) Attente d’un message complet (receive_message bloque).
2) Si erreur ou déconnexion → fin du thread.
3) Log du message reçu (debug).
4) Envoi d’un ACK au client émetteur.
5) Broadcast du message aux autres clients.


*/
void handle_client(int client_fd) {
    std::cout << "[server] client connected fd=" << client_fd << "\n";

    while (true) {
        auto opt = receive_message(client_fd);
        if (!opt) break;

        Message msg = *opt;

        /*
        Envoi d’un ACK simple.
        Ce ACK confirme que le message a été reçu et traité
        au niveau transport (pas logique métier).
        */

        Message ack;
        ack.command = "response";
        ack.id_requete = msg.id_requete;
        ack.data = {{"ok", true}};
        send_message(client_fd, ack);

        broadcast(client_fd, msg);
    }
    close(client_fd);

    {
        std::lock_guard<std::mutex> lock(clients_mutex);
        clients.erase(std::remove(clients.begin(), clients.end(), client_fd), clients.end());
    }

    std::cout << "[server] client disconnected fd=" << client_fd << "\n";
}

/*

Initialisation complète du serveur :

1) Création socket TCP
2) Configuration SO_REUSEADDR
3) bind sur port 8080
4) listen
5) Boucle infinie accept()

*/

int main() {

    int server_fd = socket(AF_INET, SOCK_STREAM, 0);

    int opt = 1;
    setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_port = htons(8080);

    bind(server_fd, (sockaddr*)&addr, sizeof(addr));
    listen(server_fd, 20);

    std::cout << "[server] listening on 8080\n";

    while (true) {
        int client_fd = accept(server_fd, nullptr, nullptr);

        {
            std::lock_guard<std::mutex> lock(clients_mutex);
            clients.push_back(client_fd);
        }

        std::thread(handle_client, client_fd).detach();
    }
}
