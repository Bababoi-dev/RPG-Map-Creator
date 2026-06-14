#pragma once

#include <string>

#include "../../common/Message.hpp"
#include "../storage/CanvasManager.hpp"
#include "../storage/ProjectManager.hpp"
#include "../storage/UserManager.hpp"

void register_client_connection(int client_fd);

bool handle_auth_command(int client_fd,
                         const Message& msg,
                         UserManager& userManager,
                         ProjectManager& projectManager,
                         CanvasManager& canvasManager);

bool require_logged_user(int client_fd, const Message& msg, std::string& id_user);

void cleanup_client_session(int client_fd, CanvasManager& canvasManager);
