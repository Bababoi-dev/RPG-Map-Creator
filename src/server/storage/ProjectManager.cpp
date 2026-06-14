#include "ProjectManager.hpp"
#include "DbContext.hpp"
#include "DbUtils.hpp"
#include "ProjectAccess.hpp"
#include <mutex>
#include <iostream>
#include <random>
#include <algorithm>

using namespace std;
using json = nlohmann::json;



ProjectManager::ProjectManager(DbContext& dbContext) : m_db(dbContext) {
    auto dbLock = m_db.lockDb();
    json& db = dbLock.db();
    ensureStructure(db);
    dbLock.forceSave();
}

// ---------------- Helpers ----------------

void ProjectManager::removeFromLists(json& ul, const std::string& id_user) const {
    for (const char* key : {"editors", "spectators"}) {
        if (!ul.contains(key) || !ul[key].is_array()) continue;
        json newArr = json::array();
        for (const auto& u : ul[key])
            if (u.get<std::string>() != id_user) newArr.push_back(u);
        ul[key] = newArr;
    }
}

// Génère un code aléatoire de n caractères (majuscules + chiffres)
std::string ProjectManager::randomCode(int n) const {
    static const char chars[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789";
    static std::mt19937 rng(std::random_device{}());
    std::uniform_int_distribution<int> dist(0, sizeof(chars) - 2);
    std::string code;
    code.reserve(n);
    for (int i = 0; i < n; ++i) code += chars[dist(rng)];
    return code;
}

vector<std::string> ProjectManager::UsersofProject(const json& db, int id_project) const {
    vector<std::string> users;
    if (!projectExists(db, id_project)) return users;
    const auto& users_list = db["projects"][std::to_string(id_project)]["users_list"];
    if (users_list.contains("owner")) users.push_back(users_list["owner"].get<std::string>());
    if (users_list.contains("editors") && users_list["editors"].is_array()) {
        for (const auto& u : users_list["editors"]) {
            users.push_back(u.get<std::string>());
        }
    }
    if (users_list.contains("spectators") && users_list["spectators"].is_array()) {
        for (const auto& u : users_list["spectators"]) {
            users.push_back(u.get<std::string>());
        }
    }
    return users;
}

std::string ProjectManager::getUsernameById(const std::string& id_user) const {
    auto dbLock = m_db.lockDb();
    json& db = dbLock.db();

    if (!db.contains("users") || !db["users"].contains(id_user)) return "";
    return db["users"][id_user].value("username", "");
}

// ---------------- Projects ----------------
int ProjectManager::createProject(const std::string& id_user, const std::string& name, int width, int height, int scale) {
    int id_project = -1;

    auto dbLock = m_db.lockDb();
    json& db = dbLock.db();

    

    if (!db["users"].contains(id_user)) {
        std::cout << "[createProject] user not found in db\n";
        return -1;
    }
    if (name.empty() || width <= 0 || height <= 0 || scale <= 0) return -1;

    id_project = db["meta"]["next_ids"]["project"].get<int>();
    db["meta"]["next_ids"]["project"] = id_project + 1;

    std::string pid = std::to_string(id_project);

    nlohmann::json codes = {
        {"editor", randomCode(8)},
        {"spectator", randomCode(8)}
    };

    db["projects"][pid] = {
        {"name", name},
        {"size", {{"width", width}, {"height", height}}},
        {"scale", scale},
        {"users_list", {
            {"owner", id_user},
            {"editors", json::array()},
            {"spectators", json::array()}
        }},
        {"share_codes", codes},
        {"layers_order", json::array()},
        {"layers", json::object()},
        {"messages", json::object()}, //va stocker les messages du chat du stye: {id <int>: "message" <str>}
    };

    int id_layer = 1;
    std::string id_layer_str = std::to_string(id_layer);

    db["projects"][pid]["layers"][id_layer_str] = {
        {"type", "pixel"},
        {"name", "Layer 1"},
        {"pixels", json::object()}
    };

    db["projects"][pid]["layers_order"].push_back(id_layer);
    db["users"][id_user]["project_list"].push_back(id_project);

    dbLock.markDirty();
    dbLock.forceSave();

    return id_project;
}

json ProjectManager::listProjects(const std::string& id_user) const {
    auto dbLock = m_db.lockDb();

    const json& db = dbLock.db();

    json arr = json::array();
    if (!db.contains("users") || !db["users"].contains(id_user)) return arr;

    json projects = json::array();
    const json& user = db["users"][id_user];

    if (user.contains("project_list") && user["project_list"].is_array()) {
        for (const auto& pid_value : user["project_list"]) {
            projects.push_back(pid_value);
        }
    }

    if (user.contains("projects_list") && user["projects_list"].is_array()) {
        for (const auto& pid_value : user["projects_list"]) {
            bool exists = false;
            for (const auto& existing : projects) {
                if (existing == pid_value) {
                    exists = true;
                    break;
                }
            }
            if (!exists) {
                projects.push_back(pid_value);
            }
        }
    }

    for (const auto& pid_value : projects) {
        std::string pid;
        if (pid_value.is_string()) pid = pid_value.get<std::string>();
        else if (pid_value.is_number_integer()) pid = std::to_string(pid_value.get<int>());
        else continue;

        const int id_project = std::stoi(pid);
        if (!projectExists(db, id_project) || !isMember(db, id_user, id_project)) continue;

        const json& proj = db["projects"][pid];
        std::string role = isOwner(db, id_user, id_project) ? "owner"
                         : isEditor(db, id_user, id_project) ? "editor"
                         : "spectator";
        arr.push_back({
            {"id_project", id_project},
            {"name", proj.value("name", "")},
            {"users_list", proj.value("users_list", json::object())},
            {"shared_code", proj.value("share_codes", json::object())},
            {"current_role", role}
        });
    }

    return arr;
}

json ProjectManager::openProject(int id_project, const std::string& user_id) {
    auto dbLock = m_db.lockDb();
    json& db = dbLock.db();

    if (!projectExists(db, id_project)) return json::object();
    if (!isMember(db, user_id, id_project)) return json::object();

    json out = db["projects"][std::to_string(id_project)];
    out["id_project"] = id_project;
    if (isOwner(db, user_id, id_project)) out["current_role"] = "owner";
    else if (isEditor(db, user_id, id_project)) out["current_role"] = "editor";
    else out["current_role"] = "spectator";
    out["can_edit"] = canEdit(db, user_id, id_project);
    return out;
}

bool ProjectManager::deleteProject(const std::string& id_user, int id_project) {
    auto dbLock = m_db.lockDb();
    json& db = dbLock.db();

    if (!projectExists(db, id_project)) return false;
    if (!isOwner(db, id_user, id_project)) return false;

    std::string pid = std::to_string(id_project);

    // retirer le projet de tous les users
    vector<std::string> all_users = UsersofProject(db, id_project);
    for (const auto& u : all_users) {
        if (!db["users"].contains(u)) continue;
        auto& user_proj_list = db["users"][u]["project_list"];
        if (!user_proj_list.is_array()) continue;

        json new_proj_list = json::array();
        for (const auto& p : user_proj_list) {
            if (p.is_number_integer() && p.get<int>() == id_project) continue;
            if (p.is_string() && p.get<std::string>() == std::to_string(id_project)) continue;
            new_proj_list.push_back(p);
        }
        user_proj_list = new_proj_list;
    }

    db["projects"].erase(pid);

    dbLock.markDirty();
    dbLock.forceSave();
    return true;
}

bool ProjectManager::renameProject(const std::string& id_user, int id_project, const std::string& new_name) {
    auto dbLock = m_db.lockDb();
    json& db = dbLock.db();

    if (!projectExists(db, id_project)) return false;
    if (!isOwner(db, id_user, id_project) && !isEditor(db, id_user, id_project)) return false;

    db["projects"][std::to_string(id_project)]["name"] = new_name;
    dbLock.markDirty();
    dbLock.forceSave();
    return true;
}

// ─────────────────────────────────────────────────────────────────────────────
//  generateShareCode
//  - owner / editor  → code donne le rôle "editor"
//  - spectator       → code donne le rôle "spectator"
// ─────────────────────────────────────────────────────────────────────────────
std::string ProjectManager::ShareCode(const std::string& id_user, int id_project)
{
    auto dbLock = m_db.lockDb();
    json& db = dbLock.db();

    if (!projectExists(db, id_project)) return "";
    if (!isMember(db, id_user, id_project)) return "";

    std::string role_to_give;
    if (isSpectator(db, id_user, id_project))
        role_to_give = "spectator";
    else
        role_to_give = "editor";

    return db["projects"][std::to_string(id_project)]["share_codes"][role_to_give];
}

int ProjectManager::joinProjectByCode(const std::string& id_user, const std::string& code)
{
    if (code.empty()) return -1;

    auto dbLock = m_db.lockDb();
    json& db = dbLock.db();

    if (!db["users"].contains(id_user)) return -1;

    // Chercher le projet qui contient ce code
    for (auto& [pid, proj] : db["projects"].items()) {
        if (!proj.contains("share_codes")) continue;

        const std::string editor_code = proj["share_codes"].value("editor", "");
        const std::string spectator_code = proj["share_codes"].value("spectator", "");

        if (editor_code != code && spectator_code != code) continue;

        int id_project = std::stoi(pid);

        // Déjà membre ? On retourne juste l'id
        if (isMember(db, id_user, id_project)) return id_project;

        // Récupérer le rôle associé au code
        std::string role = (editor_code == code) ? "editor" : "spectator";

        if (role == "editor")
            proj["users_list"]["editors"].push_back(id_user);
        else
            proj["users_list"]["spectators"].push_back(id_user);

        db["users"][id_user]["project_list"].push_back(id_project);

        dbLock.markDirty();
        dbLock.forceSave();

        return id_project;
    }

    return -1;
}
bool ProjectManager::setUserRole(const std::string& id_owner, int id_project,
                                 const std::string& id_target, const std::string& role)
{
    auto dbLock = m_db.lockDb();
    json& db = dbLock.db();

    if (!projectExists(db, id_project)) return false;
    if (!isOwner(db, id_owner, id_project)) return false;
    if (!isMember(db, id_target, id_project)) return false;
    if (id_target == id_owner) return false;

    auto& ul = db["projects"][std::to_string(id_project)]["users_list"];

    removeFromLists(ul, id_target);

    if (role == "none") {
        if (db["users"].contains(id_target)) {
            auto& user_proj_list = db["users"][id_target]["project_list"];
            if (user_proj_list.is_array()) {
                json new_proj_list = json::array();
                const std::string pid = std::to_string(id_project);
                for (const auto& p : user_proj_list) {
                    if (p.is_number_integer() && p.get<int>() == id_project) continue;
                    if (p.is_string() && p.get<std::string>() == pid) continue;
                    new_proj_list.push_back(p);
                }
                user_proj_list = new_proj_list;
            }
        }
        dbLock.markDirty();
        dbLock.forceSave();
        return true;
    }

    if (role != "owner" && role != "editor" && role != "spectator") return false;


    if (role =="owner") {
        ul["owner"] = id_target;
        ul["editors"].push_back(id_owner);
    } else if (role == "editor")
        ul["editors"].push_back(id_target);
    else if (role == "spectator")
        ul["spectators"].push_back(id_target);
    
    

    dbLock.markDirty();
    dbLock.forceSave();
    return true;
}

bool ProjectManager::QuitProject(const std::string& id_user, int id_project) {
    auto dbLock = m_db.lockDb();
    json& db = dbLock.db();

    if (!projectExists(db, id_project)) return false;
    if (!isMember(db, id_user, id_project)) return false;
    if (isOwner(db, id_user, id_project)) return false;

    const std::string pid = std::to_string(id_project);
    auto& proj = db["projects"][pid];
    auto& ul = proj["users_list"];

    removeFromLists(ul, id_user);

    if (db["users"].contains(id_user)) {
        auto& user_proj_list = db["users"][id_user]["project_list"];
        if (user_proj_list.is_array()) {
            json new_proj_list = json::array();
            for (const auto& p : user_proj_list) {
                if (p.is_number_integer() && p.get<int>() == id_project) continue;
                if (p.is_string() && p.get<std::string>() == pid) continue;
                new_proj_list.push_back(p);
            }
            user_proj_list = new_proj_list;
        }
    }

    dbLock.markDirty();
    dbLock.forceSave();
    return true;
}

int ProjectManager::duplicateProject(const std::string& id_user, int id_project, const std::string& new_name){
    auto dbLock = m_db.lockDb();
    json& db = dbLock.db();

    if (!projectExists(db, id_project)) return -1;
    if (!isMember(db, id_user, id_project)) return -1;
    if (new_name.empty()) return -1;

    // Copie des données du projet original
    json project_data = db["projects"][std::to_string(id_project)];

    // Remplace les champs propres au nouveau projet
    project_data["name"] = new_name;
    project_data["users_list"] = {
        {"owner", id_user},
        {"editors", json::array()},
        {"spectators", json::array()}
    };
    project_data["share_codes"] = {
        {"editor", randomCode(8)},
        {"spectator", randomCode(8)}
    };

    // Nouveau ID projet
    int new_id = db["meta"]["next_ids"]["project"].get<int>();
    db["meta"]["next_ids"]["project"] = new_id + 1;
    std::string new_pid = std::to_string(new_id);

    // Sauvegarde dans la DB
    db["projects"][new_pid] = project_data;
    db["users"][id_user]["project_list"].push_back(new_id);

    dbLock.markDirty();
    dbLock.forceSave();

    return new_id;
}

int ProjectManager::importProject(const std::string& id_user, const json& project_data){

    auto dbLock = m_db.lockDb();
    json& db = dbLock.db();

    if (!project_data.contains("name") || !project_data.contains("size") || !project_data.contains("scale")) return -1;


    json new_project = project_data;

    new_project["users_list"] = {
        {"owner", id_user},
        {"editors", json::array()},
        {"spectators", json::array()}
    };

    new_project["share_codes"] = {
        {"editor", randomCode(8)},
        {"spectator", randomCode(8)}
    };


    new_project["chat"] = json::array();
    // faut supprimer les objets personnalisés aussi

    // Nouveau ID projet
    int new_id = db["meta"]["next_ids"]["project"].get<int>();
    db["meta"]["next_ids"]["project"] = new_id + 1;
    std::string new_pid = std::to_string(new_id);

    // Sauvegarde dans la DB
    db["projects"][new_pid] = new_project;
    db["users"][id_user]["project_list"].push_back(new_id);
    dbLock.markDirty();
    dbLock.forceSave();

    return new_id;

}

json ProjectManager::exportProject(const std::string& id_user, int id_project) const {
    auto dbLock = m_db.lockDb();
    json& db = dbLock.db();

    if (!projectExists(db, id_project)) return json::object();
    if (!isMember(db, id_user, id_project)) return json::object();

    json project_data = db["projects"][std::to_string(id_project)];

    // On ne veut pas exporter les infos de partage ni la liste des utilisateurs
    project_data.erase("users_list");
    project_data.erase("share_codes");
    project_data.erase("chat");

    return project_data;
}
