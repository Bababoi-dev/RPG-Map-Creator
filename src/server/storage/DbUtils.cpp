#include "DbUtils.hpp"
#include "DbContext.hpp"
#include <fstream>
#include <iostream>

json defaultDb() {
    return json{
        {"meta", {{"version", 1}, {"next_ids", {{"user", 1}, {"project", 1}, {"layer", 1}, {"object", 1}}}}},
        {"users", json::object()},
        {"projects", json::object()}
    };
}

void ensureStructure(json& db) {
    if (!db.is_object()) db = json::object();
    if (!db.contains("meta")) db["meta"] = json::object();
    if (!db["meta"].contains("version")) db["meta"]["version"] = 1;
    if (!db["meta"].contains("next_ids") || !db["meta"]["next_ids"].is_object()) {
        db["meta"]["next_ids"] = {{"user", 1}, {"project", 1}, {"layer", 1}, {"object", 1}};
    } else {
        auto& n = db["meta"]["next_ids"];
        if (!n.contains("user")) n["user"] = 1;
        if (!n.contains("project")) n["project"] = 1;
        if (!n.contains("layer")) n["layer"] = 1;
        if (!n.contains("object")) n["object"] = 1;
    }
    if (!db.contains("users") || !db["users"].is_object()) db["users"] = json::object();
    if (!db.contains("projects") || !db["projects"].is_object()) db["projects"] = json::object();
}

json loadDbUnlocked(const std::string& filename) {
    std::ifstream in(filename);
    if (!in.is_open()) {
        json db = defaultDb();
        ensureStructure(db);
        return db;
    }
    try {
        json db;
        in >> db;
        ensureStructure(db);
        return db;
    } catch (...) {
        json db = defaultDb();
        ensureStructure(db);
        return db;
    }
}

bool saveDbUnlocked(const std::string& filename, const json& db) {
    std::ofstream out(filename);
    if (!out.is_open()) return false;
    out << db.dump(2);
    return true;
}

DbContext::LockedDb::LockedDb(DbContext& context)
    : context(context), lock(context.mtx) {
    context.loadIfNeededUnlocked();
}

nlohmann::json& DbContext::LockedDb::db() {
    return context.cachedDb;
}

const nlohmann::json& DbContext::LockedDb::db() const {
    return context.cachedDb;
}

void DbContext::LockedDb::markDirty() {
    context.markDirtyUnlocked();
}

void DbContext::LockedDb::forceSave() {
    context.forceSaveUnlocked();
}

DbContext::LockedDb DbContext::lockDb() {
    return LockedDb(*this);
}

nlohmann::json& DbContext::dbUnlocked() {
    loadIfNeededUnlocked();
    return cachedDb;
}

const nlohmann::json& DbContext::dbUnlocked() const {
    return cachedDb;
}

const std::string& DbContext::databaseFilename() const {
    return filename;
}

void DbContext::loadIfNeededUnlocked() {
    if (dbLoaded) return;

    cachedDb = loadDbUnlocked(filename);
    ensureStructure(cachedDb);
    dbLoaded = true;
    lastSaveTime = std::chrono::steady_clock::now();
}

void DbContext::markDirtyUnlocked() {
    needsSave = true;
}

bool DbContext::saveIfNeededUnlocked() {
    loadIfNeededUnlocked();

    if (!needsSave) return true;

    bool success = saveDbUnlocked(filename, cachedDb);

    if (success) {
        needsSave = false;
        lastSaveTime = std::chrono::steady_clock::now();
    }

    return success;
}

bool DbContext::saveIfNeeded() {
    std::lock_guard<std::mutex> lock(mtx);
    return saveIfNeededUnlocked();
}

void DbContext::forceSaveUnlocked() {

    loadIfNeededUnlocked();

    bool success = saveDbUnlocked(filename, cachedDb);

    if (success) {
        needsSave = false;
        lastSaveTime = std::chrono::steady_clock::now();
    }
}

void DbContext::forceSave() {
    std::lock_guard<std::mutex> lock(mtx);
    forceSaveUnlocked();
}

// Fonctions de compatibilite avec l'ancien code.
json& getDbCache() {
    auto dbLock = getDefaultDbContext().lockDb();
    return dbLock.db();
}

void markDbDirty() {
    auto dbLock = getDefaultDbContext().lockDb();
    dbLock.markDirty();
}

bool saveDbIfNeededUnlocked() {
    return getDefaultDbContext().saveIfNeededUnlocked();
}

bool saveDbIfNeeded() {
    return getDefaultDbContext().saveIfNeeded();
}

void forceSaveDbUnlocked() {
    getDefaultDbContext().forceSaveUnlocked();
}

void forceSaveDb() {
    getDefaultDbContext().forceSave();
}

const json& getDbCacheConst() {
    auto dbLock = getDefaultDbContext().lockDb();
    return dbLock.db();
}
