#include "Message.hpp"



#include <arpa/inet.h>
#include <sys/socket.h>
#include <unistd.h>

#include <cstdint>
#include <vector>
#include <iostream> //debug


std::string message_to_string_json(const Message& msg) {
    nlohmann::json j;
    j["command"] = msg.command;
    j["id_requete"] = msg.id_requete;
    j["data"] = msg.data;
    return j.dump();
}


Message string_json_to_message(const std::string& str) {
    nlohmann::json j = nlohmann::json::parse(str);
    Message msg;
    msg.command = j.at("command").get<std::string>();
    msg.id_requete = j.at("id_requete").get<int>();
    msg.data = j.at("data");
    return msg;
}

static bool send_all(int sock, const void* data, size_t len) {
    const char* p = (const char*)data;
    while (len > 0) {
        ssize_t n = send(sock, p, len, MSG_NOSIGNAL);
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


bool send_message(int sock, const Message& msg) {
    std::string payload = message_to_string_json(msg);

    uint32_t len = (uint32_t)payload.size();
    uint32_t netlen = htonl(len);

    if (!send_all(sock, &netlen, sizeof(netlen))){
        return false;
    };
    return send_all(sock, payload.data(), payload.size());
}


std::optional<Message> receive_message(int sock) {
    uint32_t netlen = 0;
    if (!recv_all(sock, &netlen, sizeof(netlen))) return std::nullopt;

    uint32_t len = ntohl(netlen);
    if (len == 0 || len > 2 * 1024 * 1024) return std::nullopt;

    std::vector<char> buf(len);
    if (!recv_all(sock, buf.data(), buf.size())) return std::nullopt;

    try {
        return string_json_to_message(std::string(buf.begin(), buf.end()));
    } catch (...) {
        return std::nullopt;
    }
}