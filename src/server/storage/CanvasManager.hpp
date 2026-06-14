#pragma once 
#include <string>
#include <vector>
#include <utility>
#include "../../../lib/json.hpp"

using json = nlohmann::json;

class DbContext;

class CanvasManager {
public:
    explicit CanvasManager(DbContext& dbContext);

    //Layers 
    int createPixelLayer(const std::string& id_user, int id_project, const std::string& name);
    int createObjectLayer(const std::string& id_user, int id_project, const std::string& name);
    
    bool deleteLayer(const std::string& id_user, int id_project, int id_layer);
    bool renameLayer(const std::string& id_user, int id_project, int id_layer, const std::string& new_name);

    bool setLayervisible(const std::string& id_user, int id_project, int id_layer);
    bool setLayerinvisible(const std::string& id_user, int id_project, int id_layer);
    bool setlockLayer(const std::string& id_user, int id_project, int id_layer);
    bool setunlockLayer(const std::string& id_user, int id_project, int id_layer);

    bool moveLayerRight(const std::string& id_user, int id_project, int id_layer);
    bool moveLayerLeft(const std::string& id_user, int id_project, int id_layer);
    bool shiftLayer(const std::string& id_user, int id_project, int id_layer, int shift_x, int shift_y);
    std::vector<std::pair<int, int>> unlockLayersOfUser(const std::string& id_user);


    //Pixels    
    bool setPixelsBatch(const std::string& id_user, int id_project, int id_layer, const nlohmann::json& pixels, const std::string& color, int alpha, nlohmann::json& applied);
    bool erasePixelsBatch(const std::string& id_user, int id_project, int id_layer, const nlohmann::json& pixels, nlohmann::json& applied);

    //Objects
    bool addObject(const std::string& id_user, int id_project, int id_layer, const json& object_data);
    bool addSprite(const std::string& id_user, int id_project, int sprite_index, const std::string& file_name, const std::string& image_base64);
    bool scaleObject(const std::string& id_user, int id_project, int id_layer, const std::string& object_id, double new_scale);
    bool moveObject(const std::string& id_user, int id_project, int id_layer, const std::string& object_id, int new_x, int new_y);
    bool deleteObject(const std::string& id_user, int id_project, int id_layer, const std::string& object_id);
    bool rotateObject(const std::string& id_user, int id_project, int id_layer, const std::string& object_id, double new_angle);

private:
    DbContext& m_db;

};
