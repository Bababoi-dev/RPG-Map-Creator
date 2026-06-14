#pragma once
#include <string>
#include <vector>
#include "../../../lib/json.hpp"

using json = nlohmann::json;

class DbContext;

class ProjectManager {
public:
    explicit ProjectManager(DbContext& dbContext);

    // Projects
    int createProject(const std::string& id_user, const std::string& name, int width, int height, int scale);    json openProject(int id_project, const std::string& user_id);
    json listProjects(const std::string& id_user) const;
    bool deleteProject(const std::string& id_user, int id_project);
    bool renameProject(const std::string& id_user, int id_project, const std::string& new_name);
    std::string ShareCode(const std::string& id_user, int id_project);
    int joinProjectByCode(const std::string& id_user, const std::string& code);
    bool setUserRole(const std::string& id_owner, int id_project, const std::string& id_target, const std::string& role);
    bool QuitProject(const std::string& id_user, int id_project);
    std::string getUsernameById(const std::string& id_user) const;


    int duplicateProject(const std::string& id_user, int id_project, const std::string& new_name);
    int importProject(const std::string& id_user, const json& project_data);
    json exportProject(const std::string& id_user, int id_project) const;
    


    
private:
    DbContext& m_db;

    void removeFromLists(json& users_list, const std::string& id_user) const;
    std::vector<std::string> UsersofProject(const json& db, int id_project) const;

    std::string randomCode(int n) const;
};
