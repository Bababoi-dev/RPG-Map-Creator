#ifndef CHATMANAGER
#define CHATMANAGER

#include <vector>
#include <string>
#include "../../../lib/json.hpp"

class DbContext;

class ChatManager{
public:
    explicit ChatManager(DbContext& dbContext); //constructeur

    bool save_messages(std::string& new_message_text, int message_id, std::string& username, std::string& role, std::string& time, int id_project); //sauvegarder les messages dans la DB
    nlohmann::json give_messages(int id_project); //lire dans la DB et donner les messages

private:
    DbContext& m_db;
};

#endif
