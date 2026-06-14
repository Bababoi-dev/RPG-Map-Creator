#ifndef MESSAGE_HPP
#define MESSAGE_HPP

#include "json.hpp"          // nlohmann::json (header-only)
#include <string>
#include <optional>

struct Message {
    /*
    Un message envoyé sur le socket ressemble à ça avant d’être converti en string :

    Message m;
    m.command = "auth_login";
    m.id_requete = 4;
    m.data = {
        {"username", " Sebastian "},
        {"password", "1234"}
    };

    Ensuite, message_to_string_json(...) transforme ça en :


    {
      "command": "auth_login",
      "id_requete": 4,
      "data": {
        "username": "Sebastian",
        "password": "1234"
      }
    }

    Et ce JSON devient une std::string
    */
    std::string command;
    int id_requete = 0;
    nlohmann::json data;
};

// JSON <-> Message
std::string message_to_string_json(const Message& msg);
Message string_json_to_message(const std::string& str);

// Réseau POSIX avec framing
bool send_message(int sock, const Message& msg);
std::optional<Message> receive_message(int sock);

#endif
