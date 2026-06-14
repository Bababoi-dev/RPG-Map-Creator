#pragma once

#include "../../common/Message.hpp"
#include "../storage/UserManager.hpp"
#include "../storage/ProjectManager.hpp"
#include "../storage/CanvasManager.hpp"
#include "../storage/ChatManager.hpp"

void handle_client(int client_fd, UserManager& userManager, ProjectManager& projectManager, CanvasManager& canvasManager, ChatManager& chatManager);
