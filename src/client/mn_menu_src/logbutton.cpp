// ===============================
// LogButton
// ===============================

#include "logbutton.hpp"
#include <arpa/inet.h>
#include <sys/socket.h>
#include <unistd.h>

LogButton::LogButton(QObject* parent)
    : QObject(parent) {}

QString LogButton::get_uname() const {
    return p_uname;
}

QString LogButton::get_upass() const {
    return p_upass;
}

bool LogButton::get_logged_in() {
    return logged;
}

bool LogButton::get_created() {
    return created;
}

ClientSocket* LogButton::get_socket() {
    return sock;
}

void LogButton::set_uname(const QString& uname) {
    if (p_uname == uname) return;
    p_uname = uname;
    emit usernameChanged();
}

void LogButton::set_upass(const QString& upass) {
    if (p_upass == upass) return;
    p_upass = upass;
    emit passwordChanged();
}

void LogButton::set_logged_in(bool value) {
    if (logged == value) return;
    logged = value;
    emit logged_inChanged();
}

void LogButton::set_created(bool value) {
    if (created == value) return;
    created = value;
    emit createdChanged();
}

void LogButton::set_socket(ClientSocket* newSocket) {
    sock = newSocket;
    emit socketChanged();
}


std::string LogButton::discover_server() {
    int udpSock = socket(AF_INET, SOCK_DGRAM, 0);
    if (udpSock < 0) {
        qWarning() << "LogButton: impossible de créer la socket UDP de découverte";
        return "";
    }

    // Lambda RAII : ferme la socket dans tous les cas de sortie
    auto closeGuard = [&]() { close(udpSock); };

    int broadcastEnable = 1;
    if (setsockopt(udpSock, SOL_SOCKET, SO_BROADCAST,
                   &broadcastEnable, sizeof(broadcastEnable)) < 0) {
        qWarning() << "LogButton: setsockopt SO_BROADCAST échoué";
        closeGuard();
        return "";
    }

    sockaddr_in addr{};
    addr.sin_family      = AF_INET;
    addr.sin_port        = htons(8888);
    addr.sin_addr.s_addr = inet_addr("255.255.255.255");

    const char* discoverMsg = "DISCOVER_SERVER";
    if (sendto(udpSock, discoverMsg, strlen(discoverMsg), 0,
               reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) < 0) {
        qWarning() << "LogButton: sendto broadcast échoué";
        closeGuard();
        return "";
    }

    // Timeout de réception : 3 secondes
    timeval timeout{};
    timeout.tv_sec  = 3;
    timeout.tv_usec = 0;
    setsockopt(udpSock, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout));

    char buffer[1024];
    sockaddr_in sender{};
    socklen_t   senderLen = sizeof(sender);

    int n = recvfrom(udpSock, buffer, sizeof(buffer) - 1, 0,
                     reinterpret_cast<sockaddr*>(&sender), &senderLen);

    closeGuard(); // fermeture garantie ici

    if (n <= 0) {
        qWarning() << "LogButton: aucune réponse serveur reçue (timeout ou erreur)";
        return "";
    }

    buffer[n] = '\0';
    std::string reply = buffer;

    if (reply != "SERVER_HERE") {
        qWarning() << "LogButton: réponse inattendue du serveur:" << QString::fromStdString(reply);
        return "";
    }

    return inet_ntoa(sender.sin_addr);
}

bool LogButton::connect_to_server() {

    if (!sock) {
        return false;
    }

    std::string serverIp = this->discover_server();

    if (serverIp.empty()) {
        return false;
    }

    qDebug() << "Serveur trouvé à l'adresse :" << QString::fromStdString(serverIp);

    if (sock->connect_to(serverIp, 8080)) {
        sock->start_listening();
        return true;
    } else {
        return false;
    }
}

Message LogButton::create_message(std::string command, std::string username, std::string password, int id) {
    Message m;
    m.command = command;
    m.data = {
        {"username", username},
        {"password", password}
    };
    m.id_requete = id;
    return m;
}

bool LogButton::do_login() {
    if (!sock) return false;

    std::string username = p_uname.toStdString();
    std::string password = p_upass.toStdString();

    Message m = create_message("login", username, password, 2);

    std::optional<Message> reply = sock->send_and_wait(m);
    if (!reply) return false;

    Message payload = *reply;
    bool ok = payload.command == "login.ok";
    set_logged_in(ok);
    return ok;
}

int LogButton::do_create_account() {
    if (!sock) {
        qWarning() << "LogButton::do_create_account: socket nulle";
        return static_cast<int>(RegisterResult::NetworkError);
    }

    const std::string username = p_uname.toStdString();
    const std::string password = p_upass.toStdString();

    // Validation des champs côté client
    const bool usernameValid = username.length() >= 3 && username.length() <= 15;
    const bool passwordValid = password.length() >= 3;
    if (!usernameValid || !passwordValid) {
        qWarning() << "LogButton::do_create_account: saisie invalide"
                   << "| username length:" << username.length()
                   << "| password length:" << password.length();
        return static_cast<int>(RegisterResult::InvalidInput);
    }

    Message m = create_message("register", username, password, 4);

    std::optional<Message> reply = sock->send_and_wait(m);
    if (!reply) {
        qWarning() << "LogButton::do_create_account: pas de réponse du serveur";
        return static_cast<int>(RegisterResult::NetworkError);
    }

    if (reply->command != "register.ok") {
        qWarning() << "LogButton::do_create_account: commande inattendue:"
                   << QString::fromStdString(reply->command);
        return static_cast<int>(RegisterResult::UsernameTaken);
    }

    set_created(true);
    return static_cast<int>(RegisterResult::Success);
}
