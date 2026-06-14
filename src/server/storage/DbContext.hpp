#pragma once
#include <mutex>
#include <string>
#include <chrono>
#include <thread>
#include <atomic>
#include "../../../lib/json.hpp"

class DbContext {
public:
    class LockedDb {
    public:
        nlohmann::json& db();
        const nlohmann::json& db() const;
        void markDirty();
        void forceSave();

    private:
        friend class DbContext;
        explicit LockedDb(DbContext& context);

        DbContext& context;
        std::unique_lock<std::mutex> lock;
    };

    LockedDb lockDb();

    nlohmann::json& dbUnlocked();
    const nlohmann::json& dbUnlocked() const;
    const std::string& databaseFilename() const;

    void loadIfNeededUnlocked();
    void markDirtyUnlocked();
    bool saveIfNeeded();
    bool saveIfNeededUnlocked();
    void forceSave();
    void forceSaveUnlocked();

private:
    std::string filename = "database.json";
    std::mutex mtx;

    nlohmann::json cachedDb;  // Base de données en mémoire
    bool dbLoaded = false;   // Si on a deja charge le fichier en memoire
    std::atomic<bool> needsSave{false};  // Flag pour savoir si on doit sauvegarder
    std::chrono::steady_clock::time_point lastSaveTime = std::chrono::steady_clock::now();
};

// Contexte global de transition pour l'ancien code qui n'a pas encore
// reçu explicitement un DbContext.
inline DbContext& getDefaultDbContext() {
    static DbContext ctx;
    return ctx;
}
