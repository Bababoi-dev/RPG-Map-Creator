#include "ClientState.hpp"

#include <algorithm>
#include <vector>

// ---------------- Shared server state (multi-thread) ----------------
std::unordered_map<int, std::string> sessions;      // client_fd -> id_user
std::mutex sessions_mutex;

std::unordered_map<int, int> active_layer;          // client_fd -> id_layer
std::mutex active_layer_mutex;

std::unordered_map<int, int> opened_project;        // client_fd -> id_project
std::mutex opened_project_mutex;

std::vector<int> clients;
std::mutex clients_mutex;

// ---------------- Helpers ----------------
bool get_session_user(int client_fd, std::string& out_id_user) {
    std::lock_guard<std::mutex> lock(sessions_mutex);
    auto it = sessions.find(client_fd);
    if (it == sessions.end()) return false;
    out_id_user = it->second;
    return !out_id_user.empty();
}

bool is_banned_username(const std::string& u) {
    static const std::vector<std::string> banned = {"admin", "root", "server"};
    return std::find(banned.begin(), banned.end(), u) != banned.end();
}