#include "AuthHandler.hpp"

#include "ClientBroadcast.hpp"
#include "ClientState.hpp"

#include <mutex>
//----------------------------------------------------------------
// Ce fichier gère les commandes liées à l’authentification :
// inscription, connexion, déconnexion et nettoyage des sessions.
//----------------------------------------------------------------





// Ajoute le client à la liste globale des connexions actives.
// Le mutex protège cette liste car plusieurs clients peuvent se connecter en même temps.

void register_client_connection(int client_fd) {
    std::lock_guard<std::mutex> lock(clients_mutex);
    clients.push_back(client_fd);
}

// Construit et envoie une réponse d’erreur liée à la commande courante.
// Le nom de la commande est complété par ".error" pour respecter le protocole.

static void send_command_error(int client_fd, const Message& msg, const std::string& text) {
    Message resp;
    resp.id_requete = msg.id_requete;
    resp.command = msg.command + ".error";
    resp.data = {{"text", text}};
    send_message(client_fd, resp);
}

// Déverrouille toutes les couches verrouillées par cet utilisateur,
// puis informe les autres clients du projet que ces couches sont de nouveau disponibles.

static void broadcast_unlocked_layers(int client_fd, CanvasManager& canvasManager, const std::string& id_user) {
    auto unlockedLayers = canvasManager.unlockLayersOfUser(id_user);

    for (const auto& p : unlockedLayers) {
        Message unlockMsg;
        unlockMsg.command = "layer.unlock";
        unlockMsg.data = {
            {"id_project", p.first},
            {"id_layer", p.second}
        };

        broadcast_project(client_fd, p.first, unlockMsg);
    }
}


// Traite la commande "register".
// Vérifie le nom d’utilisateur et le mot de passe avant de créer le compte.

static bool handle_register_command(int client_fd, const Message& msg, UserManager& userManager) {
    if (msg.command != "register") return false;

    std::string username = msg.data.value("username", "");
    std::string password = msg.data.value("password", "");

    Message resp;
    resp.id_requete = msg.id_requete;

    // Refuse les noms trop longs pour respecter la limite imposée par l’interface/protocole.
    if (username.size() > 15) {
        resp.command = "register.error";
        resp.data = {{"text", "The selected name exceeds 15 characters"}};
        send_message(client_fd, resp);
        return true;
    }

    // Empêche l’utilisation de noms interdits.
    if (is_banned_username(username)) {
        resp.command = "register.error";
        resp.data = {{"text", "The selected name is banned"}};
        send_message(client_fd, resp);
        return true;
    }

    if (username.empty() || password.empty()) {
        resp.command = "register.error";
        resp.data = {{"text", "Missing username or password"}};
        send_message(client_fd, resp);
        return true;
    }

    std::string id_user;
    // Demande au UserManager de créer l’utilisateur dans la base de données.
    // La réponse dépend du succès ou de l’échec de cette création.
    if (userManager.registerUser(username, password, id_user)) {
        resp.command = "register.ok";
        resp.data = {
            {"id_user", id_user},
            {"text", "Account successfully created"}
        };
    } else {
        resp.command = "register.error";
        resp.data = {{"text", "Account could not be created, username already taken"}};
    }

    send_message(client_fd, resp);
    return true;
}

// Traite la commande "login".
// Vérifie les identifiants et ouvre une session si la connexion réussit.
static bool handle_login_command(int client_fd, const Message& msg, UserManager& userManager, ProjectManager& projectManager) {
    if (msg.command != "login") return false;

    std::string username = msg.data.value("username", "");
    std::string password = msg.data.value("password", "");

    Message resp;
    resp.id_requete = msg.id_requete;

    if (username.empty() || password.empty()) {
        resp.command = "login.error";
        resp.data = {{"text", "Missing username or password"}};
        send_message(client_fd, resp);
        return true;
    }

    std::string id_user;
    if (!userManager.login(username, password, id_user)) {
        resp.command = "login.error";
        resp.data = {{"text", "The username or password is incorrect"}};
        send_message(client_fd, resp);
        return true;
    }

    {
        // Associe le client connecté à l’identifiant utilisateur.
        // Cette table de sessions permet ensuite de savoir quel utilisateur envoie les commandes.
        std::lock_guard<std::mutex> lock(sessions_mutex);
        sessions[client_fd] = id_user;
    }

    // Récupère la liste des projets accessibles à l’utilisateur connecté
    // afin de l’afficher directement après la connexion.
    nlohmann::json project_list = projectManager.listProjects(id_user);

    resp.command = "login.ok";
    resp.data = {
        {"text", "You have logged in successfully"},
        {"id_user", id_user},
        {"project_list", project_list}
    };
    send_message(client_fd, resp);
    return true;
}

// Traite la déconnexion de l’utilisateur.
// Les couches verrouillées par cet utilisateur sont libérées avant la réponse.
static bool handle_logout_command(int client_fd, const Message& msg, CanvasManager& canvasManager) {
    if (msg.command != "logout") return false;

    Message resp;
    resp.id_requete = msg.id_requete;
    resp.data = nlohmann::json::object();
    resp.command = "logout.ok";

    std::string id_user;
    if (get_session_user(client_fd, id_user)) {
        broadcast_unlocked_layers(client_fd, canvasManager, id_user);
    }

    send_message(client_fd, resp);
    return true;
}

// Point d’entrée des commandes d’authentification.
// Retourne true dès qu’une des commandes auth a été reconnue et traitée.
bool handle_auth_command(int client_fd,
                                const Message& msg,
                                UserManager& userManager,
                                ProjectManager& projectManager,
                                CanvasManager& canvasManager) {
    return handle_register_command(client_fd, msg, userManager)
        || handle_login_command(client_fd, msg, userManager, projectManager)
        || handle_logout_command(client_fd, msg, canvasManager);
}

// Vérifie qu’un client possède bien une session active.
// Cette fonction bloque les commandes protégées envoyées sans connexion préalable.
bool require_logged_user(int client_fd, const Message& msg, std::string& id_user) {
    if (get_session_user(client_fd, id_user)) return true;

    send_command_error(client_fd, msg, "You must login first");
    return false;
}

// Nettoie toutes les informations liées au client lors d’une déconnexion brutale ou normale.
// Les verrous de couches sont libérés pour éviter de bloquer les autres utilisateurs.
void cleanup_client_session(int client_fd, CanvasManager& canvasManager) {
    std::string id_user;
    if (get_session_user(client_fd, id_user)) {
        broadcast_unlocked_layers(client_fd, canvasManager, id_user);
    }

    cleanup_client_connection(client_fd);
}

