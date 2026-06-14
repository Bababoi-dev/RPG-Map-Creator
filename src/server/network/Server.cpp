#include "Thread_client.hpp"
#include "../storage/UserManager.hpp"
#include "../storage/ProjectManager.hpp"
#include "../storage/CanvasManager.hpp"
#include "../storage/ChatManager.hpp"
#include "../storage/DbContext.hpp"
#include "../storage/DbUtils.hpp"

#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>

#include <iostream>
#include <thread>
#include <chrono>
#include <cstring>

// Boucle exécutée en arrière-plan pour sauvegarder automatiquement
// la base de données si des modifications ont été effectuées chaque 60 secondes.
void autosaveLoop(DbContext& dbContext) {

    while (true) {
        std::this_thread::sleep_for(std::chrono::seconds(60));
        std::cout << "[autosave] checking database...\n";
        dbContext.saveIfNeeded();
    }
}

// Serveur UDP de découverte automatique.
// Il permet aux clients de trouver le serveur sur le réseau local
// sans devoir connaître son adresse IP à l’avance.
void discovery_server() {
    int sock = socket(AF_INET, SOCK_DGRAM, 0);
    if (sock < 0) {
        perror("discovery socket");
        return;
    }

    int opt = 1;
    setsockopt(sock, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(8888);
    addr.sin_addr.s_addr = htonl(INADDR_ANY);

    if (bind(sock, (sockaddr*)&addr, sizeof(addr)) < 0) {
        perror("discovery bind");
        close(sock);
        return;
    }

    char buffer[1024];

    while (true) {
        sockaddr_in client{};
        socklen_t len = sizeof(client);

        int n = recvfrom(sock, buffer, sizeof(buffer) - 1, 0,
                         (sockaddr*)&client, &len);

        if (n > 0) {
            buffer[n] = '\0';

// inspiré de l'ia
            if (std::string(buffer) == "DISCOVER_SERVER") {
                const char* reply = "SERVER_HERE";
                sendto(sock, reply, strlen(reply), 0,
                       (sockaddr*)&client, len);
            }
        }
    }
}



int main() {

    // Initialisation des gestionnaires principaux
    // UserManager : gestion des comptes utilisateurs
    // ProjectManager : gestion des projets et de la base de données
   
    DbContext dbContext;
    UserManager userManager(dbContext);
    ProjectManager projectManager(dbContext);
    CanvasManager canvasManager(dbContext);
    ChatManager chatManager(dbContext);


    // Lancement d’un thread d’autosave en arrière-plan
    // Ce thread vérifie toutes les 60 secondes si la base a été modifiée
    // et la sauvegarde si nécessaire
    std::thread(autosaveLoop, std::ref(dbContext)).detach();
    std::thread(discovery_server).detach();

    // Création du socket serveur TCP
    int server_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (server_fd < 0) { perror("socket"); return 1; }

    int opt = 1;

    if (setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) < 0) {
        perror("setsockopt SO_REUSEADDR");
        return 1;
    }

    #ifdef SO_REUSEPORT
    if (setsockopt(server_fd, SOL_SOCKET, SO_REUSEPORT, &opt, sizeof(opt)) < 0) {
        perror("setsockopt SO_REUSEPORT");
        return 1;
    }
    #endif
    
    // Configuration de l'adresse réseau du serveur
    sockaddr_in address{};
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = htonl(INADDR_ANY);
    address.sin_port = htons(8080);

    // Association du socket à l’adresse
    if (bind(server_fd, (struct sockaddr*)&address, sizeof(address)) < 0) {
        perror("bind");
        return 1;
    }

    // Mise en écoute du serveur (max 16 connexions en attente)
    if (listen(server_fd, 16) < 0) {
        perror("listen");
        return 1;
    }

    std::cout << " En ecoute \n";
    std::cout << "\"";

    // Boucle principale : accepte les connexions clients
    while (true) {
        socklen_t addrlen = sizeof(address);
        int client_fd = accept(server_fd, (struct sockaddr*)&address, &addrlen);
        if (client_fd < 0) { perror("accept"); continue; }

        // Chaque client est géré dans un thread indépendant
        // Permet de supporter plusieurs utilisateurs simultanément
        std::thread(handle_client, client_fd, std::ref(userManager), std::ref(projectManager), std::ref(canvasManager), std::ref(chatManager)).detach();
    }

    close(server_fd);
    return 0;
}
