#include "UserManager.hpp"
#include "DbUtils.hpp"
#include "DbContext.hpp"

UserManager::UserManager(DbContext& dbContext) : m_db(dbContext) {
    auto dbLock = m_db.lockDb();
}

// login: retourne true/false + remplit out_id_user si ok
bool UserManager::login(const std::string& username, const std::string& password, std::string& out_id_user) {
    out_id_user.clear();

    auto dbLock = m_db.lockDb();

    const json& db = dbLock.db();

    for (const auto& [id, u] : db["users"].items()) {
        std::string uName = u.value("username", "");
        std::string uPass = u.value("password", "");

        if (uName == username) {
            if (uPass == password) {
                out_id_user = id;
                return true;
            }
            return false;
        }
    }

    return false;
}

// register: crée le user si username libre + renvoie l'id créé
bool UserManager::registerUser(const std::string& username, const std::string& password, std::string& out_id_user) {
    out_id_user.clear();

    auto dbLock = m_db.lockDb();

    json& db = dbLock.db();

    for (const auto& [id, u] : db["users"].items()) {
        if (u.value("username", "") == username) {
            return false;
        }
    }

    int next = db["meta"]["next_ids"]["user"].get<int>();
    db["meta"]["next_ids"]["user"] = next + 1;

    out_id_user = "U" + std::to_string(next);

    db["users"][out_id_user] = {
        {"username", username},
        {"password", password},
        {"project_list", json::array()}
    };

    dbLock.markDirty();
    dbLock.forceSave();
    return true;
}
