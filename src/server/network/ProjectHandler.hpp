#pragma once

#include <string>

#include "../../common/Message.hpp"
#include "../storage/ProjectManager.hpp"

bool handle_project_command(int client_fd,
                            const Message& msg,
                            const std::string& id_user,
                            ProjectManager& projectManager);
