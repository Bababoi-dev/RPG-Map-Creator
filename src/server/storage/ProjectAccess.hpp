#pragma once

#include <string>
#include "../../../lib/json.hpp"

using json = nlohmann::json;

bool projectExists(const json& db, int id_project);
bool isOwner(const json& db, const std::string& id_user, int id_project);
bool isEditor(const json& db, const std::string& id_user, int id_project);
bool isSpectator(const json& db, const std::string& id_user, int id_project);
bool isMember(const json& db, const std::string& id_user, int id_project);
bool canEdit(const json& db, const std::string& id_user, int id_project);
