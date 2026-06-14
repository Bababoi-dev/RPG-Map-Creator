#ifndef CLIENT_BROADCAST_HPP
#define CLIENT_BROADCAST_HPP

#include <string>
#include "../../common/Message.hpp"

void broadcast_project(int sender, int id_project, const Message& msg);
void broadcast_project_except_sender(int sender, int id_project, const Message& msg);
void notify_project_permission_change(int id_project, const std::string& id_target, const std::string& role);
void cleanup_client_connection(int client_fd);
#endif