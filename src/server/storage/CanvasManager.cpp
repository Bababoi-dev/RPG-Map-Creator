#include "CanvasManager.hpp"
#include "DbContext.hpp"
#include "DbUtils.hpp"
#include "ProjectAccess.hpp"
#include <mutex>
#include <iostream> 


using namespace std;
using json = nlohmann::json;    



CanvasManager::CanvasManager(DbContext& dbContext) : m_db(dbContext) {
    auto dbLock = m_db.lockDb();
    json& db = dbLock.db();
    ensureStructure(db);
    dbLock.forceSave();
}       


// ---------------- Layers ----------------
int CanvasManager::createPixelLayer(const std::string& id_user, int id_project, const std::string& name) {
    auto dbLock = m_db.lockDb();
    json& db = dbLock.db();

    if (!projectExists(db, id_project)) return -1;
    if (!canEdit(db, id_user, id_project)) return -1;
    if (name.empty()) return -1;

    auto& proj = db["projects"][std::to_string(id_project)];
    auto& layers = proj["layers"];

    int id_layer = 1;
    while (layers.contains(std::to_string(id_layer))) {
        id_layer++;
    }

    layers[std::to_string(id_layer)] = {
        {"name", name},
        {"type", "pixel"},
        {"decalage", {{"x", 0}, {"y", 0}}},
        {"visible", true},
        {"locked", false},
        {"locked_by", ""},
        {"pixels", json::object()}
    };

    if (!proj.contains("layers_order") || !proj["layers_order"].is_array()) {
        proj["layers_order"] = json::array();
    }
    proj["layers_order"].push_back(id_layer);

    dbLock.markDirty();
    dbLock.forceSave();
    return id_layer;
}

int CanvasManager::createObjectLayer(const std::string& id_user, int id_project, const std::string& name) {
    auto dbLock = m_db.lockDb();
    json& db = dbLock.db();

    if (!projectExists(db, id_project)) return -1;
    if (!canEdit(db, id_user, id_project)) return -1;
    if (name.empty()) return -1;

    auto& proj = db["projects"][std::to_string(id_project)];
    auto& layers = proj["layers"];

    int id_layer = 1;
    while (layers.contains(std::to_string(id_layer))) {
        id_layer++;
    }

    layers[std::to_string(id_layer)] = {
        {"name", name},
        {"type", "object"},
        {"decalage", {{"x", 0}, {"y", 0}}},
        {"visible", true},
        {"locked", false},
        {"locked_by", ""},
        {"objects", json::array()}
    };

    if (!proj.contains("layers_order") || !proj["layers_order"].is_array()) {
        proj["layers_order"] = json::array();
    }
    proj["layers_order"].push_back(id_layer);
    dbLock.markDirty();
    dbLock.forceSave();
    return id_layer;
}

bool CanvasManager::deleteLayer(const std::string& id_user, int id_project, int id_layer) {
    auto dbLock = m_db.lockDb();
    json& db = dbLock.db();

    if (!projectExists(db, id_project)) return false;
    if (!canEdit(db, id_user, id_project)) return false;

    auto& proj = db["projects"][std::to_string(id_project)];
    auto& layers = proj["layers"];
    std::string id_layer_str = std::to_string(id_layer);

    if (!layers.contains(id_layer_str)) return false;

    if (proj.contains("layers_order") && proj["layers_order"].is_array() && proj["layers_order"].size() <= 1) {
        return false;
    }

    layers.erase(id_layer_str);

    json newOrder = json::array();
    if (proj.contains("layers_order") && proj["layers_order"].is_array()) {
        for (const auto& v : proj["layers_order"]) {
            if (v.is_number_integer() && v.get<int>() != id_layer) newOrder.push_back(v);
            else if (v.is_string() && v.get<std::string>() != id_layer_str) newOrder.push_back(v);
        }
    }
    proj["layers_order"] = newOrder;

    dbLock.markDirty();
    dbLock.forceSave();
    return true;
}


bool CanvasManager::renameLayer(const std::string& id_user, int id_project, int id_layer, const std::string& new_name) {
    auto dbLock = m_db.lockDb();
    json& db = dbLock.db();

    if (!projectExists(db, id_project)) return false;
    if (!canEdit(db, id_user, id_project)) return false;
    if (new_name.empty()) return false;

    auto& proj = db["projects"][std::to_string(id_project)];
    auto& layers = proj["layers"];
    std::string id_layer_str = std::to_string(id_layer);

    if (!layers.contains(id_layer_str)) return false;

    layers[id_layer_str]["name"] = new_name;

    dbLock.markDirty();
    dbLock.forceSave();
    return true;
}


bool CanvasManager::moveLayerRight(const std::string& id_user, int id_project, int id_layer) {
    auto dbLock = m_db.lockDb();
    json& db = dbLock.db();

    if (!projectExists(db, id_project)) return false;
    if (!canEdit(db, id_user, id_project)) return false;

    auto& proj = db["projects"][std::to_string(id_project)];
    auto& layers_order = proj["layers_order"];
    std::string id_layer_str = std::to_string(id_layer);

    if (!proj["layers"].contains(id_layer_str)) return false;
    if (!layers_order.is_array()) return false;

    int index = -1;
    for (size_t i = 0; i < layers_order.size(); i++) {
        if ((layers_order[i].is_number_integer() && layers_order[i].get<int>() == id_layer) ||
            (layers_order[i].is_string() && layers_order[i].get<std::string>() == id_layer_str)) {
            index = i;
            break;
        }
    }

    if (index == -1 || index >= int(layers_order.size() - 1)) return false;

    std::swap(layers_order[index], layers_order[index + 1]);

    dbLock.markDirty();
    dbLock.forceSave();
    return true;
}


bool CanvasManager::moveLayerLeft(const std::string& id_user, int id_project, int id_layer) {
    auto dbLock = m_db.lockDb();
    json& db = dbLock.db();

    if (!projectExists(db, id_project)) return false;
    if (!canEdit(db, id_user, id_project)) return false;

    auto& proj = db["projects"][std::to_string(id_project)];
    auto& layers_order = proj["layers_order"];
    std::string id_layer_str = std::to_string(id_layer);

    if (!proj["layers"].contains(id_layer_str)) return false;
    if (!layers_order.is_array()) return false;

    int index = -1;
    for (size_t i = 0; i < layers_order.size(); i++) {
        if ((layers_order[i].is_number_integer() && layers_order[i].get<int>() == id_layer) ||
            (layers_order[i].is_string() && layers_order[i].get<std::string>() == id_layer_str)) {
            index = i;
            break;
        }
    }

    if (index <= 0) return false;

    std::swap(layers_order[index], layers_order[index - 1]);

    dbLock.markDirty();
    dbLock.forceSave();
    return true;
}



bool CanvasManager::setLayervisible(const std::string& id_user, int id_project, int id_layer) {
    auto dbLock = m_db.lockDb();
    json& db = dbLock.db();

    if (!projectExists(db, id_project)) return false;
    if (!canEdit(db, id_user, id_project)) return false;

    auto& layers = db["projects"][std::to_string(id_project)]["layers"];
    std::string id_layer_str = std::to_string(id_layer);

    if (!layers.contains(id_layer_str)) return false;

    layers[id_layer_str]["visible"] = true;

    dbLock.markDirty();
    dbLock.forceSave();              
    return true;
}

bool CanvasManager::setLayerinvisible(const std::string& id_user, int id_project, int id_layer) {
    auto dbLock = m_db.lockDb();
    json& db = dbLock.db();

    if (!projectExists(db, id_project)) return false;
    if (!canEdit(db, id_user, id_project)) return false;

    auto& layers = db["projects"][std::to_string(id_project)]["layers"];
    std::string id_layer_str = std::to_string(id_layer);

    if (!layers.contains(id_layer_str)) return false;

    layers[id_layer_str]["visible"] = false;

    dbLock.markDirty();
    dbLock.forceSave();              
    return true;
}

bool CanvasManager::setlockLayer(const std::string& id_user, int id_project, int id_layer) {

    // Verrouille l'accès à la base pour éviter les conflits entre threads
    auto dbLock = m_db.lockDb();

    // Charge la base JSON
    json& db = dbLock.db();

    // Vérifie que le projet existe
    if (!projectExists(db, id_project)) return false;

    // Vérifie que l'utilisateur a le droit d'éditer ce projet
    if (!canEdit(db, id_user, id_project)) return false;

    // Récupère les couches du projet
    auto& layers = db["projects"][std::to_string(id_project)]["layers"];
    std::string id_layer_str = std::to_string(id_layer);

    // Vérifie que la couche existe
    if (!layers.contains(id_layer_str)) return false;

    // Récupère la couche concernée
    auto& layer = layers[id_layer_str];

    // Lit l'état actuel du verrou
    bool locked = layer.value("locked", false);
    std::string lockedBy = layer.value("locked_by", "");

    // Si la couche est déjà verrouillée par quelqu'un d'autre,
    // on refuse de remplacer le propriétaire du verrou
    if (locked && lockedBy != id_user) {
        std::cout << "Erreur: couche déjà verrouillée par un autre utilisateur\n";
        return false;
    }

    // Si la couche est déjà verrouillée par le même utilisateur,
    // on peut considérer que c'est déjà fait
    if (locked && lockedBy == id_user) {
        return true;
    }

    // Verrouille la couche et mémorise qui l'a verrouillée
    layer["locked"] = true;
    layer["locked_by"] = id_user;

    // Marque la base comme modifiée
    dbLock.markDirty();

    // Sauvegarde immédiatement
    dbLock.forceSave();

    return true;
}

bool CanvasManager::setunlockLayer(const std::string& id_user, int id_project, int id_layer) {

    // Verrouille l'accès à la base pour éviter les conflits entre plusieurs threads
    auto dbLock = m_db.lockDb();

    // Charge la base de données
    json& db = dbLock.db();

    // Vérifie que le projet existe
    if (!projectExists(db, id_project)) return false;

    // Vérifie que l'utilisateur a le droit d'éditer ce projet
    if (!canEdit(db, id_user, id_project)) return false;

    // Récupère toutes les couches du projet
    auto& layers = db["projects"][std::to_string(id_project)]["layers"];

    // Convertit l'id de couche en chaîne car les clés JSON sont des strings
    std::string id_layer_str = std::to_string(id_layer);

    // Vérifie que la couche demandée existe
    if (!layers.contains(id_layer_str)) return false;

    // Récupère directement la couche concernée
    auto& layer = layers[id_layer_str];

    // Lit l'état actuel du verrou
    bool locked = layer.value("locked", false);

    // Lit l'utilisateur qui a verrouillé la couche
    std::string lockedBy = layer.value("locked_by", "");

    // Si la couche n'est pas verrouillée, il n'y a rien à déverrouiller
    if (!locked)
        return false;

    // Si la couche est verrouillée par quelqu'un d'autre,
    // on refuse le déverrouillage
    if (lockedBy != id_user) {
        std::cout << "Erreur: seul l'utilisateur qui a verrouillé la couche peut la déverrouiller\n";
        return false;
    }

    // Ici on sait que c'est bien l'utilisateur propriétaire du verrou :
    // on enlève donc le verrou
    layer["locked"] = false;

    // On vide aussi le champ locked_by puisque plus personne ne verrouille la couche
    layer["locked_by"] = "";

    // Indique que la base doit être sauvegardée
    dbLock.markDirty();

    // Sauvegarde immédiatement les changements dans le fichier JSON
    dbLock.forceSave();

    return true;
}

std::vector<std::pair<int, int>> CanvasManager::unlockLayersOfUser(const std::string& id_user) {
    auto dbLock = m_db.lockDb();
    json& db = dbLock.db();

    std::vector<std::pair<int, int>> unlockedLayers;

    if (!db.contains("projects"))
        return unlockedLayers;

    for (auto& [projectIdStr, project] : db["projects"].items()) {
        if (!project.contains("layers"))
            continue;

        int id_project = std::stoi(projectIdStr);

        for (auto& [layerIdStr, layer] : project["layers"].items()) {
            if (layer.value("locked", false) &&
                layer.value("locked_by", "") == id_user) {

                int id_layer = std::stoi(layerIdStr);

                layer["locked"] = false;
                layer["locked_by"] = "";

                unlockedLayers.push_back({id_project, id_layer});
            }
        }
    }

    if (!unlockedLayers.empty()) {
        dbLock.markDirty();
        dbLock.forceSave();
    }

    return unlockedLayers;
}


bool CanvasManager::shiftLayer(const std::string& id_user, int id_project, int id_layer, int shift_x, int shift_y) {
    auto dbLock = m_db.lockDb();
    json& db = dbLock.db();

    if (!projectExists(db, id_project)) return false;
    if (!canEdit(db, id_user, id_project)) return false;

    auto& proj = db["projects"][std::to_string(id_project)];
    auto& layers = proj["layers"];
    std::string id_layer_str = std::to_string(id_layer);

    if (!layers.contains(id_layer_str)) return false;
    auto& layer = layers[id_layer_str];

    std::string type = layer.value("type", "");
    if (type != "pixel" && type != "object") return false;

    if (!layer.contains("decalage") || !layer["decalage"].is_object()) {
        layer["decalage"] = {{"x", 0}, {"y", 0}};
    }

    int current_shift_x = layer["decalage"].value("x", 0);
    int current_shift_y = layer["decalage"].value("y", 0);

    layer["decalage"]["x"] = shift_x;
    layer["decalage"]["y"] = shift_y;
    dbLock.markDirty();
    dbLock.forceSave();
    return true;
}

// ---------------- Pixels ----------------
bool CanvasManager::setPixelsBatch(const std::string& id_user,
                                   int id_project,
                                   int id_layer,
                                   const nlohmann::json& pixels,
                                   const std::string& color,
                                   int alpha,
                                   nlohmann::json& applied) {

    // Verrouille l'accès à la base pour éviter les conflits entre threads
    auto dbLock = m_db.lockDb();

    // Charge la base de données JSON
    json& db = dbLock.db();

    // Vérifie que l'utilisateur a le droit de modifier ce projet
    if (!canEdit(db, id_user, id_project))
        return false;

    // Récupère le projet concerné
    auto& proj = db["projects"][std::to_string(id_project)];

    int width = proj.value("size", json::object()).value("width", 0);
    int height = proj.value("size", json::object()).value("height", 0);

    // Vérifie que la couche existe
    std::string id_layer_str = std::to_string(id_layer);
    if (!proj["layers"].contains(id_layer_str))
        return false;

    // Récupère la couche
    auto& layer = proj["layers"][id_layer_str];

    // Vérifie si la couche est verrouillée par quelqu'un d'autre
    bool locked = layer.value("locked", false);
    std::string lockedBy = layer.value("locked_by", "");
    

    if (locked && lockedBy != id_user) {
        std::cout << "Erreur: couche verrouillée par un autre utilisateur\n";
        return false;
    }

    // Vérifier s'il s'agit bien d'une couche pixel
    if (layer.value("type", "") != "pixel")
        return false;

    applied = nlohmann::json::array();

    //parcourt tous les pixels du batch(lot de pixels affectés)
    for (const auto& p : pixels) {
        int x = p.value("x", -1);
        int y = p.value("y", -1);

        // Ignore les pixels hors des limites du projet
        if (x < 0 || x >= width || y < 0 || y >= height)
            continue;

        // Construit la clé "x,y"
        std::string key = std::to_string(x) + "," + std::to_string(y);

        // Enregistre le pixel dans la couche
        layer["pixels"][key] = {{"color", color}, {"alpha", alpha}};

        applied.push_back({
            {"x", x},
            {"y", y},
            {"color", color},
            {"alpha", alpha}
        });
    }

    if (!applied.empty())
        dbLock.markDirty();

    return !applied.empty();
}

bool CanvasManager::erasePixelsBatch(const std::string& id_user,
                                     int id_project,
                                     int id_layer,
                                     const nlohmann::json& pixels,
                                     nlohmann::json& applied) {

    // Verrouille l'accès pour éviter les conflits entre threads
    auto dbLock = m_db.lockDb();

    // Charge la base JSON
    json& db = dbLock.db();

    // Vérifie que l'utilisateur a le droit d'éditer ce projet
    if (!canEdit(db, id_user, id_project))
        return false;

    // Récupère le projet
    auto& proj = db["projects"][std::to_string(id_project)];

    int width = proj.value("size", json::object()).value("width", 0);
    int height = proj.value("size", json::object()).value("height", 0);

    // Vérifie que la couche existe
    std::string id_layer_str = std::to_string(id_layer);
    if (!proj["layers"].contains(id_layer_str))
        return false;

    // Récupère la couche
    auto& layer = proj["layers"][id_layer_str];

    // Vérifie si la couche est verrouillée par quelqu'un d'autre
    bool locked = layer.value("locked", false);
    std::string lockedBy = layer.value("locked_by", "");

    if (locked && lockedBy != id_user) {
        std::cout << "Erreur: couche verrouillée par un autre utilisateur\n";
        return false;
    }

    // Vérifie que c'est bien une couche pixel
    if (layer.value("type", "") != "pixel")
        return false;

    applied = nlohmann::json::array();

    // Parcourt tous les pixels à effacer
    for (const auto& p : pixels) {
        int x = p.value("x", -1);
        int y = p.value("y", -1);

        // Ignore les pixels hors limites
        if (x < 0 || x >= width || y < 0 || y >= height)
            continue;

        std::string key = std::to_string(x) + "," + std::to_string(y);

        // On efface seulement si le pixel existe
        if (layer["pixels"].contains(key)) {
            layer["pixels"].erase(key);

            applied.push_back({
                {"x", x},
                {"y", y}
            });
        }
    }

    // Marque la base comme modifiée seulement si au moins un pixel a été effacé
    if (!applied.empty())
        dbLock.markDirty();

    return !applied.empty();
}

// ---------------- Objects ----------------
bool CanvasManager::addObject(const std::string& id_user, int id_project, int id_layer, const json& object_data) {
    auto dbLock = m_db.lockDb();      
    json& db = dbLock.db();
    if (!canEdit(db, id_user, id_project)) return false;        
    auto& proj = db["projects"][std::to_string(id_project)];
    std::string id_layer_str = std::to_string(id_layer);
    if (!proj["layers"].contains(id_layer_str)) return false;
    auto& layer = proj["layers"][id_layer_str];
    bool locked = layer.value("locked", false);
    std::string lockedBy = layer.value("locked_by", "");

    if (locked && lockedBy != id_user) {
        std::cout << "Erreur: couche verrouillée par un autre utilisateur\n";
        return false;
    }
    if (layer.value("type", "") != "object") return false;      
    if (!object_data.contains("id") || !object_data["id"].is_string()) return false;
    std::string object_id = object_data["id"].get<std::string>();
    for (const auto& obj : layer["objects"]) {
        if (obj.contains("id") && obj["id"].is_string() && obj["id"].get<std::string>() == object_id) {
            return false;
        }
    }
    layer["objects"].push_back(object_data);
    dbLock.markDirty();
    return true;
} 

bool CanvasManager::addSprite(const std::string& id_user,
                              int id_project,
                              int sprite_index,
                              const std::string& file_name,
                              const std::string& image_base64)
{
    // Empêche deux threads de modifier la base en même temps
    auto dbLock = m_db.lockDb();

    // Charge la base JSON
    json& db = dbLock.db();

    // Vérifie que le projet existe
    if (!projectExists(db, id_project))
        return false;

    // Vérifie que l'utilisateur a le droit d'éditer ce projet
    if (!canEdit(db, id_user, id_project))
        return false;

    // Récupère le projet concerné
    auto& proj = db["projects"][std::to_string(id_project)];

    // Si le projet ne possède pas encore de bibliothèque de sprites,
    // on la crée sous forme d'objet JSON
    if (!proj.contains("sprites") || !proj["sprites"].is_object())
        proj["sprites"] = json::object();

    // Transforme l'index du sprite en string,
    // car les clés JSON doivent être des chaînes
    std::string sprite_index_str = std::to_string(sprite_index);

    // Si un sprite avec cet index existe déjà,
    // on ne le recrée pas
    if (proj["sprites"].contains(sprite_index_str))
        return true;

    // Ajoute le sprite dans la bibliothèque du projet
    proj["sprites"][sprite_index_str] = {
        // Nom du fichier d'origine, par exemple "tree.png"
        {"file_name", file_name},

        // Contenu complet du PNG encodé en base64
        {"image_base64", image_base64}
    };

    // Indique que la base a été modifiée
    dbLock.markDirty();

    // Sauvegarde immédiatement les changements dans le fichier JSON
    dbLock.forceSave();

    return true;
}

bool CanvasManager::scaleObject(const std::string& id_user, int id_project, int id_layer, const std::string& object_id, double new_scale) {
    auto dbLock = m_db.lockDb();
    json& db = dbLock.db();
    if (!canEdit(db, id_user, id_project)) return false;
    auto& proj = db["projects"][std::to_string(id_project)];
    std::string id_layer_str = std::to_string(id_layer);
    if (!proj["layers"].contains(id_layer_str)) return false;
    auto& layer = proj["layers"][id_layer_str];
    bool locked = layer.value("locked", false);
    std::string lockedBy = layer.value("locked_by", "");

    if (locked && lockedBy != id_user) {
        std::cout << "Erreur: couche verrouillée par un autre utilisateur\n";
        return false;
    }

    if (layer.value("type", "") != "object") return false;
    for (auto& obj : layer["objects"]) {
        if (obj.contains("id") && obj["id"].is_string() && obj["id"].get<std::string>() == object_id) {
            obj["scale"] = new_scale;
            dbLock.markDirty();
            return true;
        }
    }
    return false;
}

bool CanvasManager::moveObject(const std::string& id_user, int id_project, int id_layer, const std::string& object_id, int new_x, int new_y) {
    auto dbLock = m_db.lockDb();
    json& db = dbLock.db();
    if (!canEdit(db, id_user, id_project)) return false;
    auto& proj = db["projects"][std::to_string(id_project)];
    std::string id_layer_str = std::to_string(id_layer);
    if (!proj["layers"].contains(id_layer_str)) return false;
    auto& layer = proj["layers"][id_layer_str];
    bool locked = layer.value("locked", false);
    std::string lockedBy = layer.value("locked_by", "");

    if (locked && lockedBy != id_user) {
        std::cout << "Erreur: couche verrouillée par un autre utilisateur\n";
        return false;
    }
    if (layer.value("type", "") != "object") return false;
    for (auto& obj : layer["objects"]) {
        if (obj.contains("id") && obj["id"].is_string() && obj["id"].get<std::string>() == object_id) {
            obj["x"] = new_x;
            obj["y"] = new_y;
            dbLock.markDirty();
            return true;
        }
    }
    return false;
}

bool CanvasManager::deleteObject(const std::string& id_user, int id_project, int id_layer, const std::string& object_id) {
    auto dbLock = m_db.lockDb();
    json& db = dbLock.db();
    if (!canEdit(db, id_user, id_project)) return false;
    auto& proj = db["projects"][std::to_string(id_project)];
    std::string id_layer_str = std::to_string(id_layer);
    if (!proj["layers"].contains(id_layer_str)) return false;
    auto& layer = proj["layers"][id_layer_str];
    bool locked = layer.value("locked", false);
    std::string lockedBy = layer.value("locked_by", "");

    if (locked && lockedBy != id_user) {
        std::cout << "Erreur: couche verrouillée par un autre utilisateur\n";
        return false;
    }
    if (layer.value("type", "") != "object") return false;
    json newObjects = json::array();
    bool removed = false;
    for (const auto& obj : layer["objects"]) {
        if (!(obj.contains("id") && obj["id"].is_string() && obj["id"].get<std::string>() == object_id)) {
            newObjects.push_back(obj);
        }else {
            removed = true;
        }
    }
    if (!removed) return false;
    layer["objects"] = newObjects;
    dbLock.markDirty();
    return true;
}

bool CanvasManager::rotateObject(const std::string& id_user, int id_project, int id_layer, const std::string& object_id, double new_angle) {
    auto dbLock = m_db.lockDb();
    json& db = dbLock.db();
    if (!canEdit(db, id_user, id_project)) return false;
    auto& proj = db["projects"][std::to_string(id_project)];
    std::string id_layer_str = std::to_string(id_layer);
    if (!proj["layers"].contains(id_layer_str)) return false;
    auto& layer = proj["layers"][id_layer_str];
    bool locked = layer.value("locked", false);
    std::string lockedBy = layer.value("locked_by", "");

    if (locked && lockedBy != id_user) {
        std::cout << "Erreur: couche verrouillée par un autre utilisateur\n";
        return false;
    }
    if (layer.value("type", "") != "object") return false;
    for (auto& obj : layer["objects"]) {
        if (obj.contains("id") && obj["id"].is_string() && obj["id"].get<std::string>() == object_id) {
            obj["rotation"] = new_angle;
            dbLock.markDirty();
            return true;
        }
    }
    return false;
}
