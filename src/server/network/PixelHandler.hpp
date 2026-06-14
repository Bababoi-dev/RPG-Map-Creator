#pragma once

#include <string>

#include "../../common/Message.hpp"
#include "../storage/CanvasManager.hpp"

bool handle_pixel_command(int client_fd,
                          const Message& msg,
                          const std::string& id_user,
                          CanvasManager& canvasManager);
