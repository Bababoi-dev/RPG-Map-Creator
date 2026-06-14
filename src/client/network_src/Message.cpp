#include "Message.hpp"

/*

1) Sérialisation / désérialisation JSON
   - Message <-> string JSON

2) Envoi / réception robustes sur TCP
   - send() et recv() peuvent envoyer/recevoir partiellement
   - on boucle donc pour transmettre EXACTEMENT N bytes

3) Framing (encapsulation TCP)
   - format : [uint32_t taille][payload JSON]
   - la taille est en network byte order (htonl/ntohl)

*/

#include <arpa/inet.h>
#include <sys/socket.h>
#include <unistd.h>

#include <cstdint>
#include <vector>

#include <QObject>
#include <QtQml>
/*

JSON : Message -> string

On construit un objet JSON avec 3 champs :
- command
- id_requete
- data

Puis on appelle dump() pour obtenir la version texte à envoyer.

*/
std::string message_to_string_json(const Message& msg) {
    nlohmann::json j;
    j["command"] = msg.command;
    j["id_requete"] = msg.id_requete;
    j["data"] = msg.data;
    return j.dump();
}

/*

JSON : string -> Message

On parse la string JSON puis on extrait les champs obligatoires.


- json::parse peut lever une exception si le texte est invalide
- j.at(...) peut lever une exception si la clé est absente
Votre receive_message() attrape toute exception et renvoie nullopt.

*/
Message string_json_to_message(const std::string& str) {
    nlohmann::json j = nlohmann::json::parse(str);
    Message msg;
    msg.command = j.at("command").get<std::string>();
    msg.id_requete = j.at("id_requete").get<int>();
    msg.data = j.at("data");
    return msg;
}

/*

Helpers TCP : send_all / recv_all

Problème à résoudre :
- send(sock, buffer, len) peut envoyer seulement une partie (n < len)
- recv(sock, buffer, len) peut recevoir seulement une partie

Solution :
- on boucle jusqu’à avoir traité EXACTEMENT `len` bytes.

Retour :
- true  : OK (tout envoyé/reçu)
- false : erreur ou fermeture de connexion

*/
static bool send_all(int sock, const void* data, size_t len) {
    const char* p = (const char*)data;
    while (len > 0) {
        ssize_t n = send(sock, p, len, 0);
        if (n <= 0) return false;
        p += n;
        len -= (size_t)n;
    }
    return true;
}

static bool recv_all(int sock, void* data, size_t len) {
    char* p = (char*)data;
    while (len > 0) {
        ssize_t n = recv(sock, p, len, 0);
        if (n == 0 || n < 0) return false;
        p += n;
        len -= (size_t)n;
    }
    return true;
}

/*

Framing : send_message

Format d’envoi :
1) payload = JSON dump()
2) len = taille(payload)
3) envoyer len sur 4 bytes (uint32_t) en big-endian (network order)
4) envoyer payload

Ce choix rend la lecture côté receveur déterministe :
- on lit d’abord 4 bytes => on sait exactement combien lire ensuite.

*/
bool send_message(int sock, const Message& msg) {
    std::string payload = message_to_string_json(msg);

    uint32_t len = (uint32_t)payload.size();
    uint32_t netlen = htonl(len);

    if (!send_all(sock, &netlen, sizeof(netlen))) return false;
    return send_all(sock, payload.data(), payload.size());
}

/*

 Framing : receive_message

Étapes de réception :
1) lire 4 bytes => netlen
2) convertir netlen -> len (host order)
3) valider la taille :
    - len == 0 : invalide
    - len trop grand : protection mémoire (anti-bug / anti-attaque)
4) lire `len` bytes (payload JSON complet)
5) parser JSON -> Message
6) si parse échoue => nullopt

Retour :
- Message présent : OK
- nullopt         : déconnexion / erreur / message invalide

*/
std::optional<Message> receive_message(int sock) {
    uint32_t netlen = 0;
    if (!recv_all(sock, &netlen, sizeof(netlen))){
        return std::nullopt;};

    uint32_t len = ntohl(netlen);
    if (len == 0 || len > 2 * 1024 * 1024) return std::nullopt;

    std::vector<char> buf(len);
    if (!recv_all(sock, buf.data(), buf.size())) return std::nullopt;

    try {
        return string_json_to_message(std::string(buf.begin(), buf.end()));
    } catch (const std::exception &exc) {
        return std::nullopt;
    }
}
