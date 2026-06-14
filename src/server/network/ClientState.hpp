#ifndef CLIENT_STATE_HPP
#define CLIENT_STATE_HPP

#include <mutex>
#include <string>
#include <unordered_map>
#include <vector>

// ---------------- Shared server state (multi-thread) ----------------
extern std::unordered_map<int, std::string> sessions;      // client_fd -> id_user
extern std::mutex sessions_mutex;

extern std::unordered_map<int, int> active_layer;          // client_fd -> id_layer
extern std::mutex active_layer_mutex;

extern std::unordered_map<int, int> opened_project;        // client_fd -> id_project
extern std::mutex opened_project_mutex;

extern std::vector<int> clients;
extern std::mutex clients_mutex;

// ---------------- Helpers ----------------
bool get_session_user(int client_fd, std::string& out_id_user);
bool is_banned_username(const std::string& u);

#endif