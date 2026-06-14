#include "ChatManager.hpp"
#include "DbUtils.hpp"
#include "DbContext.hpp"
#include <iostream>

using json = nlohmann::json;

ChatManager::ChatManager(DbContext& dbContext) : m_db(dbContext) {}

bool ChatManager::save_messages(std::string& new_message_text, int message_id, std::string& username, std::string& role, std::string& time, int id_project){

    if(id_project < 0){return false;}

    auto dbLock = m_db.lockDb(); //s'assurer qu'on est seul sur l'écriture

    json& db = dbLock.db(); //recevoir la DB courante

    if(!db["projects"][std::to_string(id_project)].contains("messages") || !db["projects"][std::to_string(id_project)]["messages"].is_object()){ //s'assurer que "messages" est un objet
        db["projects"][std::to_string(id_project)]["messages"] == nlohmann::json::object();
    }
    
    db["projects"][std::to_string(id_project)]["messages"][std::to_string(message_id)] = { //save
        {"text", new_message_text},
        {"username", username},
        {"role", role},
        {"date", time}
    
    };

    dbLock.forceSave();

    return true;
}

json ChatManager::give_messages(int id_project){
    /*
    Parce qu'on est pas sûr quels sont les nouveaux messages pour chaque utilisateur et chaque projet, on se contente
    d'envoyer tous les messages d'un projet et laisser le client afficher ceux qui sont nouveaux

    note: pas besoin de sauvegarde de la DB
    */


    auto dbLock = m_db.lockDb(); //s'assurer qu'on est seul sur lecture

    if(id_project < 0){return -1;};    

    json& db = dbLock.db(); //recevoir la DB courante

    json output = db["projects"][std::to_string(id_project)]["messages"];
    return output;

}
