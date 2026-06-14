#pragma once

#include "../../common/Message.hpp"
#include "../storage/ChatManager.hpp"

bool handle_chat_command(int client_fd,
                         const Message& msg,
                         ChatManager& chatManager);
