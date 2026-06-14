#include "ProjectAccess.hpp"

bool projectExists(const json& db, int id_project) {
    return db["projects"].contains(std::to_string(id_project));
}

bool isOwner(const json& db, const std::string& id_user, int id_project) {
    if (!projectExists(db, id_project)) return false;
    const auto& users_list = db["projects"][std::to_string(id_project)]["users_list"];
    return users_list.value("owner", "") == id_user;
}

bool isEditor(const json& db, const std::string& id_user, int id_project) {
    if (!projectExists(db, id_project)) return false;
    const auto& users_list = db["projects"][std::to_string(id_project)]["users_list"];

    if (users_list.contains("editors") && users_list["editors"].is_array()) {
        for (const auto& u : users_list["editors"]) {
            if (u.get<std::string>() == id_user) return true;
        }
    }
    return false;
}

bool isSpectator(const json& db, const std::string& id_user, int id_project) {
    if (!projectExists(db, id_project)) return false;
    const auto& users_list = db["projects"][std::to_string(id_project)]["users_list"];

    if (users_list.contains("spectators") && users_list["spectators"].is_array()) {
        for (const auto& u : users_list["spectators"]) {
            if (u.get<std::string>() == id_user) return true;
        }
    }
    return false;
}

bool isMember(const json& db, const std::string& id_user, int id_project) {
    return isOwner(db, id_user, id_project)
        || isEditor(db, id_user, id_project)
        || isSpectator(db, id_user, id_project);
}

bool canEdit(const json& db, const std::string& id_user, int id_project) {
    return isOwner(db, id_user, id_project) || isEditor(db, id_user, id_project);
}
