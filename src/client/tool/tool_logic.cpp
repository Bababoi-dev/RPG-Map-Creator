#include "tool_logic.h"
#include <QCoreApplication>
#include <QDirIterator> //sert à itérer sur les fichiers image sprite
#include <QFileInfo>
#include <QUrl>

// Constructeur par défaut de la classe Canvas
// Initialise la hauteur et la largeur à 0
CanvasLogic::CanvasLogic(QObject *parent): QObject(parent), c_height(0), c_width(0){
    QVector<ObjectImage*> new_vector;
    this->set_objects(new_vector);
}

// Constructeur avec paramètres
// Permet d'initialiser directement la hauteur et la largeur du canvas
CanvasLogic::CanvasLogic(int h, int w, QObject *parent): QObject(parent), c_height(h), c_width(w){
    QVector<ObjectImage*> new_vector;
    this->set_objects(new_vector);
}

// Getter qui retourne la hauteur du canvas
int CanvasLogic::get_c_height() const { return c_height; }
int CanvasLogic::get_c_width() const { return c_width; }

void CanvasLogic::set_c_height(int h){
    if (c_height == h) return;
    c_height = h;
    emit c_heightChanged();
}

void CanvasLogic::set_c_width(int w){
    if (c_width == w) return;
    c_width = w;
    emit c_widthChanged();
}

void CanvasLogic::set_canvas_info(int h, int w){
    set_c_height(h);
    set_c_width(w);
}


// Fonction qui ajoute un nouveau layer pixel au canvas
void CanvasLogic::addPixelLayer(){
    PixelLayer* layer = new PixelLayer(this);

    layer->setName("Pixel Layer " + QString::number(m_layers.size() + 1));
    // Active automatiquement si c'est la première couche
    if (m_layers.isEmpty()) layer->set_active(true);

    std::variant<PixelLayer*,ObjectLayer*> variant_holder = layer;
    m_layers.append(variant_holder);
    emit layersChanged();
}

//ADD LAYERS

void CanvasLogic::addLayerWithName(const QString& name){
    PixelLayer* layer = new PixelLayer(this);
    layer->setName(name);

    if (m_layers.isEmpty())
        layer->set_active(true);

    std::variant<PixelLayer*, ObjectLayer*> variant_holder = layer;
    m_layers.append(variant_holder);

    emit layersChanged();
}

void CanvasLogic::addLayerWithNameAndId(const QString& name, int layerId){
    addLayerWithNameTypeAndId(name, "pixel", layerId);
}

void CanvasLogic::addLayerWithNameTypeAndId(const QString& name, const QString& type, int layerId){
    const QString normalizedType = type.trimmed().toLower();

    if (normalizedType != "object") {
        PixelLayer* layer = new PixelLayer(this);
        layer->setName(name);
        layer->setIdLayer(layerId);

        if (m_layers.isEmpty())
            layer->set_active(true);

        std::variant<PixelLayer*, ObjectLayer*> variant_holder = layer;
        m_layers.append(variant_holder);
    } else {
        ObjectLayer* layer = new ObjectLayer(this);
        layer->set_name(name);
        layer->set_id(layerId);

        if (m_layers.isEmpty())
            layer->set_active(true);

        std::variant<PixelLayer*, ObjectLayer*> variant_holder = layer;
        m_layers.append(variant_holder);
    }

    emit layersChanged();
}


// Fonction qui ajoute un nouveau layer object au canvas
void CanvasLogic::addObjectLayer(void){
    ObjectLayer* layer = new ObjectLayer(this);

    layer->set_name("Object Layer " + QString::number(m_layers.size() + 1));
    if(m_layers.isEmpty()){layer->set_active(true);};

    std::variant<PixelLayer*,ObjectLayer*> variant_holder = layer;
    m_layers.append(variant_holder);
    emit layersChanged();
}

std::optional<std::variant<PixelLayer*, ObjectLayer*>> CanvasLogic::getActiveLayer() {
    for (int i = 0; i < m_layers.size(); i++) { //ici la structure qui contient les layers peut avoir soite PixelLayer* soite ObjectLayer*

        if(std::holds_alternative<PixelLayer*>(m_layers[i])){ //si m_layers[i] est un PixelLayer*

            PixelLayer* layer = std::get<PixelLayer*>(m_layers[i]); //on prend m_layers[i] et on le met dans un pointeur PixelLayer*
            //^Ceci marche car layer n'est pas un noveau pointeur (on ne fait pas layer = new PixelLayer())
            if (layer->get_active()) {
                return layer; //retourne le PixelLayer* actif trouvé
            };
        }

        else{ //l'objet reçu est un ObjectLayer*
            ObjectLayer* layer = std::get<ObjectLayer*>(m_layers[i]); //on prend m_layers[i] et on le met dans un pointeur ObjectLayer*
            if(layer->get_active()){
                return layer;
            };
        };
    };
    return std::nullopt;
}


QVariantList CanvasLogic::getActiveLayerPixels() {
    QVariantList result;
    PixelLayer* pixel_layer = nullptr;

    std::optional<std::variant<PixelLayer*, ObjectLayer*>> optional_layer = getActiveLayer();
    std::variant<PixelLayer*, ObjectLayer*> layer;

    if (!optional_layer){return result;}//s'il n'y a pas de couche active
    else{layer = *optional_layer;};

    if(std::holds_alternative<ObjectLayer*>(layer)){return result;} //si la couche active est une couche objet
    else{pixel_layer = std::get<PixelLayer*>(layer);} //si la couche active est une couche pixel

    QVector<Pixel*> pixels = pixel_layer->getPixels();

    for (Pixel* p : pixels) {
        QVariantMap pixelMap;
        pixelMap["x"] = p->getX();
        pixelMap["y"] = p->getY();
        pixelMap["color"] = p->getColor();
        pixelMap["alpha"] = p->getAlpha();
        result.append(pixelMap);
    }

    return result;
}

int CanvasLogic::layerCount() const {
    return m_layers.size();
}


QString CanvasLogic::getLayerName(int index) const {
    if (index < 0 || index >= m_layers.size()) return "";

    auto optional_layer = getLayer(index);
    if (!optional_layer) return "";
    auto variant_layer = *optional_layer; //containeur de la couche qui contient un objet PixelLayer* ou ObjectLayer*

    if(std::holds_alternative<ObjectLayer*>(variant_layer)){ //dans le cas objet
        ObjectLayer* obj_layer = std::get<ObjectLayer*>(variant_layer);
        return obj_layer->get_name();

    } else{ //dans le cas pixel
        PixelLayer* pix_layer = std::get<PixelLayer*>(variant_layer);
        return pix_layer->getName();
    };
}


// =====================
// REMOVE LAYER
// =====================
void CanvasLogic::removeLayer(int index){
    if (index < 0 || index >= m_layers.size()) return; //si index est en dehors du vecteur
    auto optional_layer = getLayer(index);
    if (!optional_layer) return;

    std::visit(
        [](auto* layer){ delete layer; },
        *optional_layer
    );
        
    m_layers.remove(index);
    // Si on supprime la couche active, on active la première dispo
    if(m_layers.size() > 0){
        auto first_layer = getLayer(0);
        if (!first_layer) return;

        std::variant<PixelLayer*, ObjectLayer*> variant_layer = *first_layer; //containeur de la couche qui est soite objet soite pixel
        if(std::holds_alternative<ObjectLayer*>(variant_layer)){ //dans le cas objet
            ObjectLayer* obj_layer = std::get<ObjectLayer*>(variant_layer);
            obj_layer->set_active(true);
        } else{ //dans le cas pixel
            PixelLayer* pix_layer = std::get<PixelLayer*>(variant_layer);
            pix_layer->set_active(true);
        }
    }
    emit layersChanged();
}

void CanvasLogic::removeLayerById(int layerId){
    for (int i = 0; i < m_layers.size(); i++) {
        std::optional<std::variant<PixelLayer*, ObjectLayer*>> optional_layer = getLayer(i);
        if(optional_layer){
            std::variant<PixelLayer*, ObjectLayer*> variant_layer = *optional_layer;
            if(std::holds_alternative<PixelLayer*>(variant_layer)){
                PixelLayer* pix_layer = std::get<PixelLayer*>(variant_layer);
                if (pix_layer->getIdLayer() == layerId) {
                    removeLayer(i);
                    return;
                }
            } else {
                ObjectLayer* obj_layer = std::get<ObjectLayer*>(variant_layer);
                if (obj_layer->get_id() == layerId) {
                    removeLayer(i);
                    return;
                }
            }
        }
    }
}

// Fonction qui supprime tous les layers du canvas
void CanvasLogic::clearCanvas(){
    // Supprime tous les objets pointés dans le QVector
    std::optional<std::variant<PixelLayer*, ObjectLayer*>> optional_layer;
    std::variant<PixelLayer*, ObjectLayer*> variant_layer;//containeur de la couche qui est soite objet soite pixel
    for(int i=0; i < m_layers.size(); i++){
        optional_layer = getLayer(i);
        if(optional_layer){
            variant_layer = *optional_layer;
            if(std::holds_alternative<ObjectLayer*>(variant_layer)){ //dans le cas objet
                ObjectLayer* obj_layer = std::get<ObjectLayer*>(variant_layer);
                delete obj_layer;
            } else{ //dans le cas pixel
                PixelLayer* pix_layer = std::get<PixelLayer*>(variant_layer);
                delete pix_layer;
            };
        };
    };

    // Vide complètement le QVector
    m_layers.clear();
    emit layersChanged();
}

// Fonction qui retourne un layer selon son index
std::optional<std::variant<PixelLayer*, ObjectLayer*>> CanvasLogic::getLayer(int index) const{
    // Vérifie si l'index est invalide
    if (index < 0 || index >= m_layers.size())
        return std::nullopt;

    return m_layers[index];
}

// =====================
// PIXEL CORE
// =====================
void CanvasLogic::addPixelInternal(PixelLayer* layer, int x, int y, const QString& color, int alpha){
    if (!layer) return;
    layer->addPixel(x, y, color, alpha);
    emit layersChanged();
}


// =====================
// PIXEL API
// =====================
void CanvasLogic::addPixelToLayer(int layerIndex, int x, int y, const QString& color, int alpha){
    std::optional<std::variant<PixelLayer*, ObjectLayer*>> optional_layer = getLayer(layerIndex);
    if (!optional_layer) return;

    std::variant<PixelLayer*, ObjectLayer*> variant_layer = *optional_layer;
    if(std::holds_alternative<PixelLayer*>(variant_layer)){
        PixelLayer* layer = std::get<PixelLayer*>(variant_layer);
        addPixelInternal(layer, x, y, color, alpha);
    }
}

void CanvasLogic::addPixelToLayerById(int layerId, int x, int y, QString color, int alpha){
    for (int i = 0; i < m_layers.size(); i++) {
        std::optional<std::variant<PixelLayer*, ObjectLayer*>> optional_layer = getLayer(i);
        if(optional_layer){
            std::variant<PixelLayer*, ObjectLayer*> variant_layer = *optional_layer;
            if(std::holds_alternative<PixelLayer*>(variant_layer)){
                PixelLayer* layer = std::get<PixelLayer*>(variant_layer);
                if (layer && layer->getIdLayer() == layerId) {
                    addPixelInternal(layer, x, y, color, alpha);
                    return;
                }
            }
        }
    }
}

void CanvasLogic::erasePixelFromLayerById(int layerId, int x, int y){
    for (int i = 0; i < m_layers.size(); i++) {
        std::optional<std::variant<PixelLayer*, ObjectLayer*>> optional_layer = getLayer(i);
        if(optional_layer){
            std::variant<PixelLayer*, ObjectLayer*> variant_layer = *optional_layer;
            if(std::holds_alternative<PixelLayer*>(variant_layer)){
                PixelLayer* layer = std::get<PixelLayer*>(variant_layer);
                if (layer && layer->getIdLayer() == layerId) {
                    Pixel* p = layer->getPixelAt(x, y);
                    if (p) {
                        p->setAlpha(0);
                        emit layersChanged();
                    }
                    return;
                }
            }
        }
    }
}


// =====================
// PIXEL LIST
// =====================
QVariantList CanvasLogic::getLayerPixels(int index){
    QVariantList result;
    PixelLayer* layer = nullptr;
    std::optional<std::variant<PixelLayer*, ObjectLayer*>> optional_layer = getLayer(index); //containeur de variant qui peut être soite nullopt soite variant
    if (!optional_layer) return result;
    std::variant<PixelLayer*, ObjectLayer*> variant_layer = *optional_layer; //containeur de la couche qui est soite objet soite pixel
    if(std::holds_alternative<PixelLayer*>(variant_layer)){ //dans le cas pixel
        layer = std::get<PixelLayer*>(variant_layer);

    } else{ //dans le cas objet il faut retourner vide car la couche est une couche objet (pas de pixels)
        return result;
    };

    for (Pixel* p : layer->getPixels()){
        QVariantMap pixelMap;
        pixelMap["x"] = p->getX();
        pixelMap["y"] = p->getY();
        pixelMap["color"] = p->getColor();
        pixelMap["alpha"] = p->getAlpha();
        result.append(pixelMap);
    }
    return result;
}

// =====================
// VISIBILITY / LOCK
// ====================

bool CanvasLogic::getLayerVisible(int index) const {
    if (index < 0 || index >= m_layers.size()) return false;

    std::variant<PixelLayer*, ObjectLayer*> variant_layer = *(getLayer(index)); //containeur de la couche qui contient un objet PixelLayer* ou ObjectLayer*

    if(std::holds_alternative<ObjectLayer*>(variant_layer)){ //dans le cas objet
        ObjectLayer* obj_layer = std::get<ObjectLayer*>(variant_layer);
        return obj_layer->get_visible();

    } else{ //dans le cas pixel
        PixelLayer* pix_layer = std::get<PixelLayer*>(variant_layer);
        return pix_layer->isVisible();
    };
}

void CanvasLogic::setLayerVisible(int index, bool visible){
    if (index < 0 || index >= m_layers.size()) return;

    std::variant<PixelLayer*, ObjectLayer*> variant_layer = *(getLayer(index)); //containeur de la couche qui contient un objet PixelLayer* ou ObjectLayer*

    if(std::holds_alternative<ObjectLayer*>(variant_layer)){ //dans le cas objet
        ObjectLayer* obj_layer = std::get<ObjectLayer*>(variant_layer);
        obj_layer->set_visible(visible);

    } else{ //dans le cas pixel
        PixelLayer* pix_layer = std::get<PixelLayer*>(variant_layer);
        pix_layer->setVisible(visible);

    };
    emit layersChanged();
}

bool CanvasLogic::getLayerLocked(int index) const {
    if (index < 0 || index >= m_layers.size()) return false;
    std::optional<std::variant<PixelLayer*, ObjectLayer*>> optional_layer = getLayer(index);
    if(optional_layer){
        std::variant<PixelLayer*, ObjectLayer*> variant_layer = *optional_layer; //containeur de la couche qui contient un objet PixelLayer* ou ObjectLayer*

        if(std::holds_alternative<ObjectLayer*>(variant_layer)){ //dans le cas objet
            ObjectLayer* obj_layer = std::get<ObjectLayer*>(variant_layer);
            return obj_layer->get_locked();

        } else{ //dans le cas pixel
            PixelLayer* pix_layer = std::get<PixelLayer*>(variant_layer);
            return pix_layer->isLocked();
        };
    }else{return false;};
}


void CanvasLogic::setLayerLocked(int index, bool locked) {
    if (index < 0 || index >= m_layers.size()) return;
    std::optional<std::variant<PixelLayer*, ObjectLayer*>> optional_layer = getLayer(index);
    if(optional_layer){
        std::variant<PixelLayer*, ObjectLayer*> variant_layer = *optional_layer; //containeur de la couche qui contient un objet PixelLayer* ou ObjectLayer*

        if(std::holds_alternative<ObjectLayer*>(variant_layer)){ //dans le cas objet
            ObjectLayer* obj_layer = std::get<ObjectLayer*>(variant_layer);
            obj_layer->set_locked(locked);

        } else{ //dans le cas pixel
            PixelLayer* pix_layer = std::get<PixelLayer*>(variant_layer);
            pix_layer->setLocked(locked);
        };
    }else{return;};
    emit layersChanged();
}

void CanvasLogic::setLayerLockedById(int layerId, bool locked) {
    for (int i = 0; i < m_layers.size(); i++) {
        auto optional_layer = getLayer(i);
        if (!optional_layer)
            continue;

        auto variant_layer = *optional_layer;

        if (std::holds_alternative<PixelLayer*>(variant_layer)) {
            PixelLayer* pix_layer = std::get<PixelLayer*>(variant_layer);
            if (pix_layer->getIdLayer() == layerId) {
                pix_layer->setLocked(locked);
                emit layersChanged();
                return;
            }
        } else {
            ObjectLayer* obj_layer = std::get<ObjectLayer*>(variant_layer);
            if (obj_layer->get_id() == layerId) {
                obj_layer->set_locked(locked);
                emit layersChanged();
                return;
            }
        }
    }
}
void CanvasLogic::setLayerVisibleById(int layerId, bool visible) {

    // Parcourt toutes les couches connues localement
    for (int i = 0; i < m_layers.size(); i++) {

        // Récupère la couche à l'index i
        // Une couche peut être soit PixelLayer*, soit ObjectLayer*
        std::optional<std::variant<PixelLayer*, ObjectLayer*>> optional_layer = getLayer(i);

        // Si aucune couche n'existe à cet index, on passe à la suivante
        if (!optional_layer)
            continue;

        // Récupère la vraie couche contenue dans le variant
        std::variant<PixelLayer*, ObjectLayer*> variant_layer = *optional_layer;

        // Cas 1 : la couche est une couche pixel
        if (std::holds_alternative<PixelLayer*>(variant_layer)) {

            PixelLayer* pix_layer = std::get<PixelLayer*>(variant_layer);

            // Vérifie que c'est bien la couche recherchée via son id réseau
            if (pix_layer->getIdLayer() == layerId) {

                // Met à jour sa visibilité
                pix_layer->setVisible(visible);

                // Informe QML / l'UI qu'une couche a changé
                emit layersChanged();
                return;
            }

        } else {

            // Cas 2 : la couche est une couche objet
            ObjectLayer* obj_layer = std::get<ObjectLayer*>(variant_layer);

            // Vérifie que c'est bien la couche recherchée
            if (obj_layer->get_id() == layerId) {

                // Met à jour sa visibilité
                obj_layer->set_visible(visible);

                // Informe QML / l'UI qu'il faut rafraîchir
                emit layersChanged();
                return;
            }
        }
    }
}

// =====================
// ACTIVE
// =====================
int CanvasLogic::getActiveLayerIndex() const {
    bool is_active = false;
    for (int i = 0; i < m_layers.size(); i++){
        std::optional<std::variant<PixelLayer*, ObjectLayer*>> optional_layer = getLayer(i);
        if(optional_layer){
            std::variant<PixelLayer*, ObjectLayer*> variant_layer = *optional_layer; //containeur de la couche qui contient un objet PixelLayer* ou ObjectLayer*

            if(std::holds_alternative<ObjectLayer*>(variant_layer)){ //dans le cas objet
                ObjectLayer* obj_layer = std::get<ObjectLayer*>(variant_layer);
                if (obj_layer->get_active()) return i;

            } else{ //dans le cas pixel
                PixelLayer* pix_layer = std::get<PixelLayer*>(variant_layer);
                if (pix_layer->get_active()) return i;
            };
        }
    }
    return -1;
}

void CanvasLogic::setActiveLayer(int index) {
    for (int i = 0; i < m_layers.size(); i++){
        std::optional<std::variant<PixelLayer*, ObjectLayer*>> optional_layer = getLayer(i);
        if(optional_layer){
            std::variant<PixelLayer*, ObjectLayer*> variant_layer = *optional_layer; //containeur de la couche qui contient un objet PixelLayer* ou ObjectLayer*
            if(std::holds_alternative<ObjectLayer*>(variant_layer)){ //dans le cas objet
                ObjectLayer* obj_layer = std::get<ObjectLayer*>(variant_layer);
                obj_layer->set_active(i == index);

            } else{ //dans le cas pixel
                PixelLayer* pix_layer = std::get<PixelLayer*>(variant_layer);
                pix_layer->set_active(i == index);

            };
        };
    };
    emit activeLayerChanged();
    emit layersChanged();
};

// =====================
// Reorganisation
// =====================

// Monter la couche d'un rang
void CanvasLogic::moveLayerUp(int index) {
    if (index <= 0 || index >= m_layers.size()) return;
    m_layers.swapItemsAt(index, index - 1);
    emit layersChanged();
}

// Descendre la couche d'un rang
void CanvasLogic::moveLayerDown(int index) {
    if (index < 0 || index >= m_layers.size() - 1) return;
    m_layers.swapItemsAt(index, index + 1);
    emit layersChanged();
}
// réseau
void CanvasLogic::moveLayerUpById(int layerId) {
    for (int i = 0; i < m_layers.size(); i++) {
        auto optional_layer = getLayer(i);
        if (!optional_layer)
            continue;

        auto variant_layer = *optional_layer;

        if (std::holds_alternative<PixelLayer*>(variant_layer)) {
            PixelLayer* pix_layer = std::get<PixelLayer*>(variant_layer);
            if (pix_layer->getIdLayer() == layerId) {
                moveLayerUp(i);
                return;
            }
        } else {
            ObjectLayer* obj_layer = std::get<ObjectLayer*>(variant_layer);
            if (obj_layer->get_id() == layerId) {
                moveLayerUp(i);
                return;
            }
        }
    }
}

void CanvasLogic::moveLayerDownById(int layerId) {
    for (int i = 0; i < m_layers.size(); i++) {
        auto optional_layer = getLayer(i);
        if (!optional_layer)
            continue;

        auto variant_layer = *optional_layer;

        if (std::holds_alternative<PixelLayer*>(variant_layer)) {
            PixelLayer* pix_layer = std::get<PixelLayer*>(variant_layer);
            if (pix_layer->getIdLayer() == layerId) {
                moveLayerDown(i);
                return;
            }
        } else {
            ObjectLayer* obj_layer = std::get<ObjectLayer*>(variant_layer);
            if (obj_layer->get_id() == layerId) {
                moveLayerDown(i);
                return;
            }
        }
    }
}
// =====================
// RENAME
// =====================

void CanvasLogic::renameLayer(int index, const QString& name) {
    if (index < 0 || index >= m_layers.size()) return;
    std::optional<std::variant<PixelLayer*, ObjectLayer*>> optional_layer = getLayer(index);
    if(optional_layer){
        std::variant<PixelLayer*, ObjectLayer*> variant_layer = *optional_layer; //containeur de la couche qui contient un objet PixelLayer* ou ObjectLayer*

        if(std::holds_alternative<ObjectLayer*>(variant_layer)){ //dans le cas objet
            ObjectLayer* obj_layer = std::get<ObjectLayer*>(variant_layer);
            obj_layer->set_name(name);

        } else{ //dans le cas pixel
            PixelLayer* pix_layer = std::get<PixelLayer*>(variant_layer);
            pix_layer->setName(name);
        };
    }else{return;};
    emit layersChanged();
}

void CanvasLogic::renameLayerById(int layerId, const QString& name) {
    for (int i = 0; i < m_layers.size(); i++) {
        auto optional_layer = getLayer(i);
        if (!optional_layer)
            continue;

        auto variant_layer = *optional_layer;

        if (std::holds_alternative<PixelLayer*>(variant_layer)) {
            PixelLayer* pix_layer = std::get<PixelLayer*>(variant_layer);
            if (pix_layer->getIdLayer() == layerId) {
                pix_layer->setName(name);
                emit layersChanged();
                return;
            }
        } else {
            ObjectLayer* obj_layer = std::get<ObjectLayer*>(variant_layer);
            if (obj_layer->get_id() == layerId) {
                obj_layer->set_name(name);
                emit layersChanged();
                return;
            }
        }
    }
}

// =====================
// OFFSET
// =====================

int CanvasLogic::getLayerOffsetX(int index) const {
    if (index < 0 || index >= m_layers.size()) return 0;
    std::optional<std::variant<PixelLayer*, ObjectLayer*>> optional_layer = getLayer(index);
    if(optional_layer){
        std::variant<PixelLayer*, ObjectLayer*> variant_layer = *optional_layer; //containeur de la couche qui contient un objet PixelLayer* ou ObjectLayer*

        if(std::holds_alternative<ObjectLayer*>(variant_layer)){ //dans le cas objet
            ObjectLayer* obj_layer = std::get<ObjectLayer*>(variant_layer);
            return obj_layer->get_offsetX();

        } else{ //dans le cas pixel
            PixelLayer* pix_layer = std::get<PixelLayer*>(variant_layer);
            return pix_layer->getOffsetX();
        };
    }else{return 0;};
};

int CanvasLogic::getLayerOffsetY(int index) const {
    if (index < 0 || index >= m_layers.size()) return 0;
    std::optional<std::variant<PixelLayer*, ObjectLayer*>> optional_layer = getLayer(index);
    if(optional_layer){
        std::variant<PixelLayer*, ObjectLayer*> variant_layer = *optional_layer; //containeur de la couche qui contient un objet PixelLayer* ou ObjectLayer*

        if(std::holds_alternative<ObjectLayer*>(variant_layer)){ //dans le cas objet
            ObjectLayer* obj_layer = std::get<ObjectLayer*>(variant_layer);
            return obj_layer->get_offsetY();

        } else{ //dans le cas pixel
            PixelLayer* pix_layer = std::get<PixelLayer*>(variant_layer);
            return pix_layer->getOffsetY();
        };
    }else{return 0;};
}

void CanvasLogic::setLayerOffsetX(int index, int x){
    if (index < 0 || index >= m_layers.size()) return;
    std::optional<std::variant<PixelLayer*, ObjectLayer*>> optional_layer = getLayer(index);
    if(optional_layer){
        std::variant<PixelLayer*, ObjectLayer*> variant_layer = *optional_layer; //containeur de la couche qui contient un objet PixelLayer* ou ObjectLayer*

        if(std::holds_alternative<ObjectLayer*>(variant_layer)){ //dans le cas objet
            ObjectLayer* obj_layer = std::get<ObjectLayer*>(variant_layer);
            obj_layer->set_offsetX(x);

        } else{ //dans le cas pixel
            PixelLayer* pix_layer = std::get<PixelLayer*>(variant_layer);
            pix_layer->setOffsetX(x);
        };
    }else{return;};
    emit layersChanged();
}

void CanvasLogic::setLayerOffsetY(int index, int y){
    if (index < 0 || index >= m_layers.size()) return;
    std::optional<std::variant<PixelLayer*, ObjectLayer*>> optional_layer = getLayer(index);
    if(optional_layer){
        std::variant<PixelLayer*, ObjectLayer*> variant_layer = *optional_layer; //containeur de la couche qui contient un objet PixelLayer* ou ObjectLayer*

        if(std::holds_alternative<ObjectLayer*>(variant_layer)){ //dans le cas objet
            ObjectLayer* obj_layer = std::get<ObjectLayer*>(variant_layer);
            obj_layer->set_offsetY(y);

        } else{ //dans le cas pixel
            PixelLayer* pix_layer = std::get<PixelLayer*>(variant_layer);
            pix_layer->setOffsetY(y);
        };
    }else{return;};
    emit layersChanged();
}
// réseau

void CanvasLogic::setLayerOffsetById(int layerId, int x, int y) {
    for (int i = 0; i < m_layers.size(); i++) {
        auto optional_layer = getLayer(i);
        if (!optional_layer)
            continue;

        auto variant_layer = *optional_layer;

        if (std::holds_alternative<PixelLayer*>(variant_layer)) {
            PixelLayer* pix_layer = std::get<PixelLayer*>(variant_layer);
            if (pix_layer->getIdLayer() == layerId) {
                pix_layer->setOffsetX(x);
                pix_layer->setOffsetY(y);
                emit layersChanged();
                return;
            }
        } else {
            ObjectLayer* obj_layer = std::get<ObjectLayer*>(variant_layer);
            if (obj_layer->get_id() == layerId) {
                obj_layer->set_offsetX(x);
                obj_layer->set_offsetY(y);
                emit layersChanged();
                return;
            }
        }
    }
}

//###Objets image###

QVector<ObjectImage*> CanvasLogic::get_objects(void){
    return this->objects;
};

void CanvasLogic::set_objects(QVector<ObjectImage*> newObjects){
    this->objects = newObjects;
}

void CanvasLogic::add_object_to_objects(ObjectImage* image){
    this->objects.append(image);
}

ObjectImage* CanvasLogic::get_object_from_objects(int index){
    QVector<ObjectImage*> objects = this->get_objects();
    if(index >= 0 && index < this->get_objects_length()){
        return this->objects[index];
    };
    return nullptr;
};

QString CanvasLogic::resolve_sprite_path(const QString folder_path){
    /*
     * Cette fonction aide à trouver le directoire des sprites en utilisant le chemin de l'executable de l'application
    */
    //donner l'endroit où existe l'application à root(), et root() retourne un objet QDir qui pointe au directoire où existe l'application
    QDir root(QCoreApplication::applicationDirPath());
    //joindre le chemin des sprites local, par exemple "res/sprites", à celle de l'application, par exemple "/home/user/RPG_CREATOR" => "/home/user/RPG_CREATOR/res/sprites"
    return root.filePath(folder_path);

};

void CanvasLogic::load_image_objects(const QString folder_path){

    const QString resolvedFolderPath = this->resolve_sprite_path(folder_path);

    QDirIterator iterator(resolvedFolderPath,QDir::Files | QDir::Dirs,QDirIterator::Subdirectories); //objet qui itère sur les fichiers d'un directoire

    while (iterator.hasNext()){ //s'il y a encore des fichiers dans le directoire
        iterator.next(); //prendre le fichier
        if(QFileInfo(iterator.filePath()).isFile() && (QFileInfo(iterator.filePath()).suffix() == "png")){
            ObjectImage* sprite = new ObjectImage(); //initier un objet à partir du fichier
            if(sprite){
                sprite->set_image_obj(QImage(iterator.filePath())); //initialiser et sauvegarder un objet image
                this->add_object_to_objects(sprite); //mettre l'objet image dans la structure
            };
        };
    };

    baseSpriteCount = objects.size();
};

int CanvasLogic::get_objects_length(void){
    return this->get_objects().size();
};

CanvasLogic::~CanvasLogic(){
    this->clearCanvas();
    QVector<ObjectImage*> objects = this->get_objects();
    for(int i=0; i < objects.size(); i++){
        delete objects[i];
    };
}


//Manipulation de couche object
bool CanvasLogic::isObjectLayer(int index) const {
    auto opt = getLayer(index);
    if (!opt) return false;
    return std::holds_alternative<ObjectLayer*>(*opt);
}

QVariantList CanvasLogic::getLayerObjects(int index) const {
    auto opt = getLayer(index);
    if (!opt) return QVariantList();
    auto var = *opt;
    if (!std::holds_alternative<ObjectLayer*>(var)) return QVariantList();
    return std::get<ObjectLayer*>(var)->getImagesAsVariantList();
}

int CanvasLogic::getSpriteCount() const {
    return objects.size();
}
//Ajouter un object à une couche object actif
bool CanvasLogic::addImageToActiveObjectLayer(int spriteIndex, int x, int y, qreal scale) {
    if (spriteIndex < 0 || spriteIndex >= objects.size()) return false;
    auto opt = getActiveLayer();
    if (!opt) return false;
    auto var = *opt;
    if (!std::holds_alternative<ObjectLayer*>(var)) return false;
    ObjectLayer* layer = std::get<ObjectLayer*>(var);
    layer->addImage(objects[spriteIndex]->get_image_obj(), x, y, scale, 0.0, spriteIndex);
    emit layersChanged();
    return true;

}
//Ajouter un object sur couche object
bool CanvasLogic::addObjectToLayer(int layerIndex, int spriteIndex, int x, int y, qreal scale, qreal rotation, int objectId) {
    if (spriteIndex < 0 || spriteIndex >= objects.size()) return false;

    auto opt = getLayer(layerIndex);
    if (!opt) return false;

    auto var = *opt;
    if (!std::holds_alternative<ObjectLayer*>(var)) return false;

    ObjectLayer* layer = std::get<ObjectLayer*>(var);
    layer->addImage(objects[spriteIndex]->get_image_obj(), x, y, scale, rotation, spriteIndex, objectId);
    emit layersChanged();
    return true;
}

//Importer des sprites localement
int CanvasLogic::importSprite(const QString& filePath) {
    QFileInfo fi(filePath);
    if (!fi.exists() || fi.suffix().toLower() != "png"){return -1;};
    QImage img(filePath);
    if (img.isNull()){return -1;};
    ObjectImage* sprite = new ObjectImage(this);
    sprite->set_image_obj(img);
    this->get_objects().append(sprite);
    emit objectsChanged();
    emit objects_lengthChanged();
    return objects.size() - 1;
}

int CanvasLogic::importSpriteFromBase64AtIndex(int spriteIndex,
                                               const QString& base64Data,
                                               const QString& fileName)
{
    // Le nom du fichier n'est pas utilisé ici,
    // mais on le garde dans les paramètres pour rester compatible
    // avec le reste du code et éventuellement l'utiliser plus tard.
    Q_UNUSED(fileName)

    // Convertit la chaîne base64 reçue du réseau en bytes bruts
    QByteArray bytes = QByteArray::fromBase64(base64Data.toLatin1());

    // Tente de reconstruire une image PNG à partir de ces bytes
    QImage img;

    // Si l'image ne peut pas être chargée, on signale l'échec
    if (!img.loadFromData(bytes, "PNG"))
        return -1;

    // IMPORTANT :
    // Les indices envoyés par le serveur commencent à 0, 1, 2...
    // Mais localement, on a déjà les sprites de base chargés depuis res/sprites.
    //
    // Donc on décale tous les sprites réseau après les sprites locaux
    // pour éviter qu'ils écrasent les premiers.
    //
    // Exemple :
    // si on a 10 sprites de base :
    // serveur 0 -> local 10
    // serveur 1 -> local 11
    int localIndex = baseSpriteCount + spriteIndex;

    // Si le tableau objects n'est pas assez grand pour contenir cet index,
    // on l'agrandit en ajoutant des nullptr jusqu'à atteindre localIndex.
    while (objects.size() <= localIndex) {
        objects.append(nullptr);
    }

    // Si un sprite existe déjà à cet index, on le supprime
    // avant de le remplacer pour éviter une fuite mémoire.
    if (objects[localIndex] != nullptr) {
        delete objects[localIndex];
    }

    // Crée le nouvel objet sprite à partir de l'image reconstruite
    ObjectImage* sprite = new ObjectImage(this);

    // Associe l'image PNG au sprite
    sprite->set_image_obj(img);

    // Stocke le sprite dans le tableau à son index local final
    objects[localIndex] = sprite;

    // Informe QML que la liste des sprites a changé
    emit objectsChanged();
    emit objects_lengthChanged();

    // Retourne l'index local utilisé, pour que QML puisse charger l'image
    return localIndex;
}

void CanvasLogic::deleteObjectsByIds(int layerIndex, const QVariantList& objectIds) {
    auto opt = getLayer(layerIndex);
    if (!opt) return;

    auto var = *opt;
    if (!std::holds_alternative<ObjectLayer*>(var)) return;

    ObjectLayer* layer = std::get<ObjectLayer*>(var);
    if (!layer) return;

    for (const QVariant& v : objectIds) {
        layer->removeImageById(v.toInt());
    }

    emit layersChanged();
}

void CanvasLogic::moveObjects(int layerIndex, const QVariantList& objects) {
    auto opt = getLayer(layerIndex);
    if (!opt) return;

    auto var = *opt;
    if (!std::holds_alternative<ObjectLayer*>(var)) return;

    ObjectLayer* layer = std::get<ObjectLayer*>(var);
    if (!layer) return;

    QVector<ObjectImage*> imgs = layer->get_images();

    for (const QVariant& v : objects) {
        QVariantMap obj = v.toMap();
        int id = obj["id"].toInt();

        for (ObjectImage* img : imgs) {
            if (img && img->get_id() == id) {
                img->set_x(obj["x"].toInt());
                img->set_y(obj["y"].toInt());
                break;
            }
        }
    }

    emit layersChanged();
}

void CanvasLogic::rotateObjects(int layerIndex, const QVariantList& objects) {
    auto opt = getLayer(layerIndex);
    if (!opt) return;

    auto var = *opt;
    if (!std::holds_alternative<ObjectLayer*>(var)) return;

    ObjectLayer* layer = std::get<ObjectLayer*>(var);
    if (!layer) return;

    QVector<ObjectImage*> imgs = layer->get_images();

    for (const QVariant& v : objects) {
        QVariantMap obj = v.toMap();
        int id = obj["id"].toInt();

        for (ObjectImage* img : imgs) {
            if (img && img->get_id() == id) {
                img->set_x(obj["x"].toInt());
                img->set_y(obj["y"].toInt());
                img->set_rotation(obj["rotation"].toReal());
                break;
            }
        }
    }

    emit layersChanged();
}

void CanvasLogic::resizeObjects(int layerIndex, const QVariantList& objects) {
    auto opt = getLayer(layerIndex);
    if (!opt) return;

    auto var = *opt;
    if (!std::holds_alternative<ObjectLayer*>(var)) return;

    ObjectLayer* layer = std::get<ObjectLayer*>(var);
    if (!layer) return;

    QVector<ObjectImage*> imgs = layer->get_images();

    for (const QVariant& v : objects) {
        QVariantMap obj = v.toMap();
        int id = obj["id"].toInt();

        for (ObjectImage* img : imgs) {
            if (img && img->get_id() == id) {
                img->set_x(obj["x"].toInt());
                img->set_y(obj["y"].toInt());
                img->set_scale(obj["scale"].toReal());
                break;
            }
        }
    }

    emit layersChanged();
}
