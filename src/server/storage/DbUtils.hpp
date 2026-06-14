#pragma once
#include "../../../lib/json.hpp"
#include <string>

using json = nlohmann::json;

json defaultDb();
void ensureStructure(json& db);

// Nouvelles fonctions pour le cache
json& getDbCache();           // Récupère la DB en mémoire
void markDbDirty();           // Indique qu'il faut sauvegarder
bool saveDbIfNeeded();        // Sauvegarde si nécessaire (timer 60s)
void forceSaveDb();           // Force la sauvegarde immédiate
bool saveDbIfNeededUnlocked(); // Variante à utiliser quand le mutex DB est déjà verrouillé
void forceSaveDbUnlocked();    // Variante à utiliser quand le mutex DB est déjà verrouillé

// Anciennes fonctions (toujours utiles)
json loadDbUnlocked(const std::string& filename);
bool saveDbUnlocked(const std::string& filename, const json& db);
const json& getDbCacheConst();  // Version const pour lectures
