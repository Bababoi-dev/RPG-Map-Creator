#ifndef SERVER_HPP
#define SERVER_HPP

#include "../storage/UserManager.hpp"
#include "../storage/ProjectManager.hpp"
#include <vector>
#include <sys/socket.h>
#include <mutex>

class Server {
private:
    int serverSocket;
    int port;

    std::vector<int> clients;
    std::mutex clients_mutex;   // (multi-thread)

    UserManager userManager;        // gestion login/register
    ProjectManager projectManager;  // gestion projets + couches + pixels

    void setupSocket();

public:
    Server(int p);
    ~Server();

    void run();
};

#endif