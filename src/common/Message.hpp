#ifndef MESSAGE_HPP
#define MESSAGE_HPP

#include "../../lib/json.hpp"       // nlohmann::json (header-only)
#include <string>
#include <optional>

struct Message {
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
