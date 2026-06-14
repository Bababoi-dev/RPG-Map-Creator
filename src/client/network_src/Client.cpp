#include "Client.hpp"

// Librairies POSIX pour les sockets réseau
#include <arpa/inet.h>
#include <sys/socket.h>
#include <unistd.h>
#include <QMetaObject>

// ==========================================================
// Classe ClientSocket
// ----------------------------------------------------------
// Cette classe gère la communication réseau entre le client
// et le serveur.
//
// Elle permet :
// - de se connecter au serveur
// - d’envoyer et recevoir des messages
// - d’attendre des réponses synchrones
// - de lancer une écoute réseau en arrière-plan
// - de convertir les données JSON en types Qt utilisables
// ==========================================================

// ==========================================================
// CONSTRUCTEUR / DESTRUCTEUR
// ==========================================================

ClientSocket::ClientSocket(QObject* parent)
    : QObject(parent), sock(-1) {}   // -1 = pas de socket valide au départ

ClientSocket::~ClientSocket() {
    // Quand l'objet est détruit, on ferme proprement la socket
    close_socket();
}

// ==========================================================
// GETTER / SETTER SOCKET
// ==========================================================

int ClientSocket::get_sock_int(void) {
    return sock;
}

void ClientSocket::set_sock_int(int newSock) {
    sock = newSock;
}

// ==========================================================
// CONNEXION AU SERVEUR
// ==========================================================

bool ClientSocket::connect_to(const std::string& ip, int port) {
    // Création d'une socket TCP IPv4
    set_sock_int(socket(AF_INET, SOCK_STREAM, 0));

    if (get_sock_int() < 0) {
        return false;
    }

    // Structure qui contient les infos de l'adresse serveur
    sockaddr_in serv{};
    serv.sin_family = AF_INET;          // IPv4
    serv.sin_port = htons(port);        // port converti au format réseau

    // Conversion de l'adresse IP texte -> format binaire
    if (inet_pton(AF_INET, ip.c_str(), &serv.sin_addr) <= 0) {
        close(get_sock_int());
        set_sock_int(-1);
        return false;
    }

    // Tentative de connexion au serveur
    if (::connect(get_sock_int(), reinterpret_cast<sockaddr*>(&serv), sizeof(serv)) < 0) {
        close(get_sock_int());
        set_sock_int(-1);
        return false;
    }

    return true;
}

// ==========================================================
// ENVOI SIMPLE D'UN MESSAGE
// ==========================================================

bool ClientSocket::send_msg(const Message& msg) {
    // Si la socket n'est pas valide, impossible d'envoyer
    if (get_sock_int() < 0) {
        return false;
    }


    // send_message sérialise et envoie le Message sur la socket
    return send_message(get_sock_int(), msg);
}

// ==========================================================
// ENVOI + ATTENTE DE RÉPONSE
// ==========================================================

std::optional<Message> ClientSocket::send_and_wait(const Message& msg, int timeout_ms) {
    // Si socket invalide, pas de réponse possible
    if (get_sock_int() < 0) {
        return std::nullopt;
    }

    {
        // On enlève une éventuelle ancienne réponse stockée
        // avec le même id_requete
        std::lock_guard<std::mutex> lock(pendingMutex);
        pendingReplies.erase(msg.id_requete);
    }

    // Envoi du message
    if (!send_msg(msg)) {
        return std::nullopt;
    }

    // On attend qu'une réponse avec le même id_requete arrive
    std::unique_lock<std::mutex> lock(pendingMutex);
    bool ok = pendingCv.wait_for(
        lock,
        std::chrono::milliseconds(timeout_ms),
        [this, &msg]() {
            return pendingReplies.find(msg.id_requete) != pendingReplies.end();
        }
        );

    // Timeout atteint sans réponse
    if (!ok) {
        return std::nullopt;
    }

    // Récupération de la réponse correspondante
    Message reply = pendingReplies[msg.id_requete];
    pendingReplies.erase(msg.id_requete);

    return reply;
}

// ==========================================================
// DÉMARRAGE DE L'ÉCOUTE EN ARRIÈRE-PLAN
// ==========================================================

void ClientSocket::start_listening() {
    // Pas de socket valide
    if (get_sock_int() < 0) {
        return;
    }

    // Si déjà en écoute, on ne relance pas un second thread
    if (listening.load()) {
        return;
    }

    // On active le mode écoute
    listening = true;

    // On lance un thread qui va écouter en boucle
    listenerThread = std::thread(&ClientSocket::listen_loop, this);
}

// ==========================================================
// ARRÊT DE L'ÉCOUTE
// ==========================================================

void ClientSocket::stop_listening() {
    // On demande à la boucle d'écoute de s'arrêter
    listening = false;

    // On envoie un message au serveur pour débloquer éventuellement receive_message(...)
    Message m;
    m.command = "logout";
    m.data = nlohmann::json::object();
    m.id_requete = 0;
    send_and_wait(m, 100); // La réponse n'est pas utilisée ici.

    // Si le thread existe, on attend sa fin
    if (listenerThread.joinable()) {
        listenerThread.join();
    }
}

// ==========================================================
// FERMETURE COMPLÈTE DE LA SOCKET
// ==========================================================

void ClientSocket::close_socket() {
    // On arrête la boucle d'écoute
    listening = false;

    // Si la socket est ouverte, on la ferme
    if (get_sock_int() != -1) {
        close(get_sock_int());
        set_sock_int(-1);
    }

    // On attend la fin du thread d'écoute si besoin
    if (listenerThread.joinable()) {
        listenerThread.join();
    }
}

// ==========================================================
// BOUCLE D'ÉCOUTE RÉSEAU
// ==========================================================

void ClientSocket::listen_loop() {

    while (listening.load()) {

        // On attend un message entrant depuis le serveur
        auto opt = receive_message(get_sock_int());

        // Si erreur ou socket fermée -> on sort
        if (!opt) {
            emit serverClosed();
            break;
        }

        Message msg = *opt;

        {
            // On stocke la réponse dans pendingReplies
            // pour que send_and_wait puisse la retrouver
            std::lock_guard<std::mutex> lock(pendingMutex);
            pendingReplies[msg.id_requete] = msg;
        }

        // On réveille les threads qui attendent une réponse
        pendingCv.notify_all();

        // Conversion du json en QVariantMap pour Qt / QML
        QVariantMap dataMap = json_to_variant_map(msg.data);

        // IMPORTANT :
        // On émet le signal messageReceived dans le thread Qt principal
        // via une invocation en QueuedConnection
        QMetaObject::invokeMethod(
            this,
            [this, msg, dataMap]() {
                emit messageReceived(QString::fromStdString(msg.command), dataMap);
            },
            Qt::QueuedConnection
        );
    }

    // La boucle s'arrête
    listening = false;
}

// ==========================================================
// CONVERSION JSON -> QVariantMap
// ==========================================================

// Convertit un objet JSON en QVariantMap utilisable par Qt/QML.
// Si la conversion échoue, une map vide est retournée.
QVariantMap ClientSocket::json_to_variant_map(const nlohmann::json& j) const {

    // Conversion générique du JSON vers QVariant
    QVariant v = json_to_variant(j);

    // Vérifie que le résultat peut être converti en QVariantMap
    if (v.canConvert<QVariantMap>())
        return v.toMap();

    // Retourne une map vide si le JSON n'est pas un objet
    return QVariantMap();
}


// Convertit récursivement une valeur JSON en type Qt compatible.
// Cette fonction permet de transformer les données reçues du serveur
// pour qu'elles puissent être utilisées dans Qt/QML.
QVariant ClientSocket::json_to_variant(const nlohmann::json& j) const {

    // Conversion des entiers JSON
    if (j.is_number_integer())
        return j.get<int>();

    // Conversion des nombres flottants JSON
    if (j.is_number_float())
        return j.get<double>();

    // Conversion des booléens JSON
    if (j.is_boolean())
        return j.get<bool>();

    // Conversion des chaînes JSON vers QString
    if (j.is_string())
        return QString::fromStdString(j.get<std::string>());

    // Conversion récursive des tableaux JSON vers QVariantList
    if (j.is_array()) {
        QVariantList list;
        for (const auto& item : j) {
            list.append(json_to_variant(item));
        }
        return list;
    }

    // Conversion récursive des objets JSON vers QVariantMap
    if (j.is_object()) {
        QVariantMap map;
        for (auto it = j.begin(); it != j.end(); ++it) {
            // Conversion de la clé en QString
            QString key = QString::fromStdString(it.key());
            // Conversion récursive de la valeur associée
            map[key] = json_to_variant(it.value());
        }
        return map;
    }

    // Retourne un QVariant vide pour les types JSON non gérés
    return QVariant();
}


