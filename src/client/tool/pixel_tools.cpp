#include "pixel_tools.hpp"
#include "pixelLayer.h"
#include "pixel.h"
#include <cstdlib>
#include <QRandomGenerator>
#include "objectLayer.h"
#include "objectImage.h"
#include <QRandomGenerator>
#include <QSet>

// =====================
// ToolBase
// =====================
ToolBase::ToolBase(QObject* parent): QObject(parent), brush_size(1), canvas(nullptr), shape(ToolShape::Circle) {}

int ToolBase::get_brush_size() const { return brush_size; }
void ToolBase::set_brush_size(int s) {
    if (brush_size == s) return;
    brush_size = s;
    emit brush_sizeChanged();
}

CanvasLogic* ToolBase::get_canvas() const { return canvas; }
void ToolBase::set_canvas(CanvasLogic* c) { canvas = c; }

ToolShape ToolBase::get_shape() const { return shape; }
void ToolBase::set_shape(ToolShape s) {
    if (shape == s) return;
    shape = s;
    emit shapeChanged();
}

std::vector<std::vector<int>> ToolBase::calculate_radius(int x, int y) const {
    std::vector<std::vector<int>> res;
    int r = brush_size;

    for (int i = x - r; i <= x + r; ++i) {
        for (int j = y - r; j <= y + r; ++j) {
            int dx = i - x;
            int dy = j - y;

            bool inside = false;

            if (shape == ToolShape::Circle) {
                inside = (dx*dx + dy*dy <= r*r);
            } else if (shape == ToolShape::Square) {
                inside = (std::abs(dx) <= r && std::abs(dy) <= r);
            } else if (shape == ToolShape::Diamond) {
                inside = (std::abs(dx) + std::abs(dy) <= r);
            }

            if (inside) res.push_back({i, j});
        }
    }
    return res;
}

// pour récupérer la liste des pixels calculés par calculate_radius
QVariantList ToolBase::getAffectedPixels(int center_x, int center_y) const {
    QVariantList result;
    auto pixels = calculate_radius(center_x, center_y);

    for (const auto& pt : pixels) {
        QVariantMap m;
        m["x"] = pt[0];
        m["y"] = pt[1];
        result.append(m);
    }

    return result;
}

// =====================
// Pencil
// =====================
Pencil::Pencil(QObject* parent) : ToolBase(parent), color("#000000"), opacity(255)  {}

QString Pencil::get_color() const { return color; }

void Pencil::set_color(const QString& c) {
    if (color == c) return;
    color = c;
    emit colorChanged();
}

int Pencil::get_opacity() const {
    return opacity;
}

void Pencil::set_opacity(int newOpacity){
    if (opacity == newOpacity) return;
    opacity = newOpacity;
    emit opacityChanged();
}

void Pencil::draw(int center_x, int center_y) {

    if (!canvas){
        return;
    }

    PixelLayer* layer = nullptr;

    std::optional<std::variant<PixelLayer*, ObjectLayer*>> optional_layer = canvas->getActiveLayer();
    if(optional_layer){
        std::variant<PixelLayer*, ObjectLayer*> variant_layer = *optional_layer; //containeur de la couche qui contient un objet PixelLayer* ou ObjectLayer*

        if(std::holds_alternative<ObjectLayer*>(variant_layer)){ //dans le cas objet
            return;
        } else{ //dans le cas pixel
            layer = std::get<PixelLayer*>(variant_layer);
        };
    }else{return;};

    if (!layer) {
        return;
    }

    auto pixels = calculate_radius(center_x, center_y);

    for (int i = 0; i < (int)pixels.size(); ++i) {
        int x = pixels[i][0];
        int y = pixels[i][1];

        Pixel* p = layer->getPixelAt(x, y);
        if (p) {
            p->setColor(color);
            p->setAlpha(opacity);
        } else {
            layer->addPixel(x, y, color, opacity);
            Pixel* created = layer->getPixelAt(x, y);
            qDebug() << "created =" << created;
            if (created) created->setAlpha(opacity);
        }
    }
}

// =====================
// Eraser
// =====================
Eraser::Eraser(QObject* parent)
    : ToolBase(parent)
{}

void Eraser::draw(int center_x, int center_y) {
    if (!canvas) return;

    PixelLayer* layer = nullptr;

    std::optional<std::variant<PixelLayer*, ObjectLayer*>> optional_layer = canvas->getActiveLayer();
    if(optional_layer){
        std::variant<PixelLayer*, ObjectLayer*> variant_layer = *optional_layer; //containeur de la couche qui contient un objet PixelLayer* ou ObjectLayer*

        if(std::holds_alternative<ObjectLayer*>(variant_layer)){ //dans le cas objet
            return;
        } else{ //dans le cas pixel
            layer = std::get<PixelLayer*>(variant_layer);
        };
    }else{return;};

    if (!layer) return;

    std::vector<std::vector<int>> pixels = calculate_radius(center_x, center_y);
    for (int i = 0; i < (int)pixels.size(); ++i) {
        int x = pixels[i][0];
        int y = pixels[i][1];

        Pixel* p = layer->getPixelAt(x, y);
        if (p) p->setAlpha(0);
    }
}




// =====================
// ObjectBrush
// =====================
ObjectBrush::ObjectBrush(QObject* parent)
    : QObject(parent), brush_size(1), spacing(0), canvas(nullptr),
    lastPlacedX(-99999), lastPlacedY(-99999) {}

int  ObjectBrush::get_brush_size() const { return brush_size; }
void ObjectBrush::set_brush_size(int s) {
    if (brush_size == s) return;
    brush_size = s;
    emit brush_sizeChanged();
}
int  ObjectBrush::get_spacing() const { return spacing; }
void ObjectBrush::set_spacing(int s) {
    if (spacing == s) return;
    spacing = s;
    emit spacingChanged();
}
CanvasLogic* ObjectBrush::get_canvas() const { return canvas; }
void ObjectBrush::set_canvas(CanvasLogic* c) { canvas = c; }
QVariantList ObjectBrush::get_selectedSpriteIndices() const { return selectedSpriteIndices; }
void ObjectBrush::set_selectedSpriteIndices(const QVariantList& list) {
    selectedSpriteIndices = list;
    emit selectedSpriteIndicesChanged();
}
void ObjectBrush::resetLastPlaced() { lastPlacedX = -99999; lastPlacedY = -99999; }

bool ObjectBrush::placeObject(int x, int y) {
    if (!canvas) return false;
    if (spacing > 0) {
        int dx = x - lastPlacedX, dy = y - lastPlacedY;
        if (dx*dx + dy*dy < spacing*spacing) return false;
    }
    auto opt = canvas->getActiveLayer();
    if (!opt) return false;
    auto var = *opt;
    if (!std::holds_alternative<ObjectLayer*>(var)) return false;
    ObjectLayer* layer = std::get<ObjectLayer*>(var);
    QVector<ObjectImage*> sprites = canvas->get_objects();
    if (sprites.isEmpty() || selectedSpriteIndices.isEmpty()) return false;
    int pick      = QRandomGenerator::global()->bounded(selectedSpriteIndices.size());
    int spriteIdx = selectedSpriteIndices[pick].toInt();
    if (spriteIdx < 0 || spriteIdx >= sprites.size()) return false;
    layer->addImage(sprites[spriteIdx]->get_image_obj(), x, y, static_cast<qreal>(brush_size), 0.0, spriteIdx);
    lastPlacedX = x; lastPlacedY = y;
    return true;
}

// =====================
// ObjectEraser
// =====================
ObjectEraser::ObjectEraser(QObject* parent)
    : QObject(parent), brush_size(1), shape(ToolShape::Circle), canvas(nullptr) {}

int  ObjectEraser::get_brush_size() const { return brush_size; }
void ObjectEraser::set_brush_size(int s) {
    if (brush_size == s) return;
    brush_size = s;
    emit brush_sizeChanged();
}
ToolShape ObjectEraser::get_shape() const { return shape; }
void ObjectEraser::set_shape(ToolShape s) {
    if (shape == s) return;
    shape = s;
    emit shapeChanged();
}
CanvasLogic* ObjectEraser::get_canvas() const { return canvas; }
void ObjectEraser::set_canvas(CanvasLogic* c) { canvas = c; }

std::vector<std::vector<int>> ObjectEraser::calculate_radius(int x, int y) const {
    std::vector<std::vector<int>> res;
    int r = brush_size;
    for (int i = x-r; i <= x+r; ++i) {
        for (int j = y-r; j <= y+r; ++j) {
            int dx = i-x, dy = j-y;
            bool inside = false;
            if      (shape == ToolShape::Circle)  inside = (dx*dx + dy*dy <= r*r);
            else if (shape == ToolShape::Square)  inside = (std::abs(dx) <= r && std::abs(dy) <= r);
            else if (shape == ToolShape::Diamond) inside = (std::abs(dx) + std::abs(dy) <= r);
            if (inside) res.push_back({i, j});
        }
    }
    return res;
}

void ObjectEraser::erase(int x, int y) {
    if (!canvas) return;
    auto opt = canvas->getActiveLayer();
    if (!opt) return;
    auto var = *opt;
    if (!std::holds_alternative<ObjectLayer*>(var)) return;
    ObjectLayer* layer = std::get<ObjectLayer*>(var);
    for (auto& pt : calculate_radius(x, y)) {
        QVector<ObjectImage*> imgs = layer->get_images();
        for (int i = imgs.size()-1; i >= 0; --i)
            if (imgs[i]->containsPoint(pt[0], pt[1]))
                layer->removeImageById(imgs[i]->get_id());
    }
}

QVariantList ObjectEraser::getAffectedObjectIds(int x, int y) const {
    QVariantList result;

    if (!canvas)
        return result;

    auto opt = canvas->getActiveLayer();
    if (!opt)
        return result;

    if (!std::holds_alternative<ObjectLayer*>(*opt))
        return result;

    ObjectLayer* layer = std::get<ObjectLayer*>(*opt);
    if (!layer)
        return result;

    QSet<int> seenIds;

    for (const auto& pt : calculate_radius(x, y)) {
        int px = pt[0];
        int py = pt[1];

        QVector<ObjectImage*> images = layer->get_images();
        for (ObjectImage* img : images) {
            if (!img)
                continue;

            if (img->containsPoint(px, py) && !seenIds.contains(img->get_id())) {
                seenIds.insert(img->get_id());
                result.append(img->get_id());
            }
        }
    }

    return result;
}
// =====================
// SelectionTool
// =====================
SelectionTool::SelectionTool(QObject* parent)
    : QObject(parent), canvas(nullptr),
    rectSelecting(false), selRectStartX(0), selRectStartY(0),
    selRectCurrentX(0), selRectCurrentY(0),
    isDraggingObj(false), dragStartX(0), dragStartY(0) {}

CanvasLogic* SelectionTool::get_canvas() const { return canvas; }
void SelectionTool::set_canvas(CanvasLogic* c) { canvas = c; }
bool SelectionTool::get_isDragging()   const { return isDraggingObj; }
bool SelectionTool::get_hasSelection() const {
    ObjectLayer* l = getActiveObjectLayer();
    return l && !l->getSelectedImages().isEmpty();
}

ObjectLayer* SelectionTool::getActiveObjectLayer() const {
    if (!canvas) return nullptr;
    auto opt = canvas->getActiveLayer();
    if (!opt) return nullptr;
    auto var = *opt;
    if (!std::holds_alternative<ObjectLayer*>(var)) return nullptr;
    return std::get<ObjectLayer*>(var);
}

bool SelectionTool::onPressed(int x, int y, bool ctrlHeld) {
    ObjectLayer* layer = getActiveObjectLayer();
    if (!layer) return false;
    ObjectImage* hit = layer->getImageAtPoint(x, y);
    if (hit) {
        if (ctrlHeld) {
            hit->set_selected(!hit->get_selected());
        } else {
            if (!hit->get_selected()) { layer->clearSelection(); hit->set_selected(true); }
            isDraggingObj = true;
            dragStartX = x; dragStartY = y;
            dragStartPositions.clear();
            for (ObjectImage* img : layer->getSelectedImages())
                dragStartPositions[img->get_id()] = QPoint(img->get_x(), img->get_y());
        }
        emit isDraggingChanged(); emit hasSelectionChanged(); emit selectionChanged();
        return true;
    } else {
        if (!ctrlHeld) layer->clearSelection();
        rectSelecting = true; isDraggingObj = false;
        selRectStartX = selRectCurrentX = x;
        selRectStartY = selRectCurrentY = y;
        emit selectionChanged();
        return false;
    }
}

void SelectionTool::onMoved(int x, int y) {
    if (isDraggingObj) {
        // ne rien appliquer localement ici
        return;
    } else if (rectSelecting) {
        selRectCurrentX = x;
        selRectCurrentY = y;
        emit selectionChanged();
    }
}

void SelectionTool::onReleased(int x, int y) {
    if (isDraggingObj) {
        ObjectLayer* layer = getActiveObjectLayer();
        if (layer) {
            int dx = x - dragStartX;
            int dy = y - dragStartY;

            QVariantList objectStates;

            for (ObjectImage* img : layer->getSelectedImages()) {
                QPoint s = dragStartPositions.value(
                    img->get_id(),
                    QPoint(img->get_x(), img->get_y())
                    );

                QVariantMap obj;
                obj["id"] = img->get_id();
                obj["x"] = s.x() + dx;
                obj["y"] = s.y() + dy;
                obj["scale"] = img->get_scale();
                obj["rotation"] = img->get_rotation();
                obj["spriteIndex"] = img->get_spriteIndex();
                objectStates.append(obj);
            }

            emit moveRequested(objectStates);
        }

        isDraggingObj = false;
        emit isDraggingChanged();
    }

    if (rectSelecting) {
        rectSelecting = false;
        ObjectLayer* layer = getActiveObjectLayer();
        if (layer) {
            int rx = std::min(selRectStartX, x), ry = std::min(selRectStartY, y);
            int rw = std::abs(x - selRectStartX), rh = std::abs(y - selRectStartY);
            for (ObjectImage* img : layer->getImagesInRect(rx, ry, rw, rh))
                img->set_selected(true);
        }
        emit selectionChanged();
        emit hasSelectionChanged();
    }
}

QVariantList SelectionTool::getSelectedObjectIds() const {
    QVariantList ids;
    ObjectLayer* layer = getActiveObjectLayer();
    if (!layer) return ids;

    for (ObjectImage* img : layer->getSelectedImages()) {
        ids.append(img->get_id());
    }
    return ids;
}

QVariantList SelectionTool::getSelectedObjectStates() const {
    QVariantList result;
    ObjectLayer* layer = getActiveObjectLayer();
    if (!layer) return result;

    for (ObjectImage* img : layer->getSelectedImages()) {
        QVariantMap obj;
        obj["id"] = img->get_id();
        obj["x"] = img->get_x();
        obj["y"] = img->get_y();
        obj["scale"] = img->get_scale();
        obj["rotation"] = img->get_rotation();
        obj["spriteIndex"] = img->get_spriteIndex();
        result.append(obj);
    }
    return result;
}

void SelectionTool::deleteSelected() {
    ObjectLayer* layer = getActiveObjectLayer();
    if (!layer) return;

    QVariantList ids = getSelectedObjectIds();
    if (ids.isEmpty()) return;

    emit deleteRequested(ids);
}

void SelectionTool::copySelected() {
    ObjectLayer* layer = getActiveObjectLayer(); if (!layer) return;
    auto selected = layer->getSelectedImages(); if (selected.isEmpty()) return;
    qreal cx = 0, cy = 0;
    for (ObjectImage* img : selected) { cx += img->get_x(); cy += img->get_y(); }
    cx /= selected.size(); cy /= selected.size();
    clipboard.clear();
    for (ObjectImage* img : selected)
        clipboard.append({img->get_image_obj(),
                          img->get_x() - (int)cx, img->get_y() - (int)cy,
                          img->get_scale(), img->get_rotation(), img->get_spriteIndex()});
}

void SelectionTool::pasteSelected(int pasteX, int pasteY) {
    ObjectLayer* layer = getActiveObjectLayer();
    if (!layer || clipboard.isEmpty()) return;

    QVariantList objectsData;

    for (auto& e : clipboard) {
        QVariantMap obj;
        obj["x"] = pasteX + e.relX;
        obj["y"] = pasteY + e.relY;
        obj["scale"] = e.scale;
        obj["rotation"] = e.rotation;
        obj["spriteIndex"] = e.spriteIndex;
        objectsData.append(obj);
    }

    emit pasteRequested(objectsData);
}

bool SelectionTool::getSelectionCenter(ObjectLayer* layer, qreal& cx, qreal& cy) const {
    auto sel = layer->getSelectedImages(); if (sel.isEmpty()) return false;
    cx = 0; cy = 0;
    for (ObjectImage* img : sel) { cx += img->get_x(); cy += img->get_y(); }
    cx /= sel.size(); cy /= sel.size();
    return true;
}

void SelectionTool::resizeSelected(qreal factor, int canvasW, int canvasH) {
    Q_UNUSED(canvasW)
    Q_UNUSED(canvasH)

    ObjectLayer* layer = getActiveObjectLayer();
    if (!layer || factor <= 0) return;

    qreal cx, cy;
    if (!getSelectionCenter(layer, cx, cy)) return;

    QVariantList objectStates;

    for (ObjectImage* img : layer->getSelectedImages()) {
        QVariantMap obj;
        obj["id"] = img->get_id();
        obj["x"] = (int)(cx + (img->get_x() - cx) * factor);
        obj["y"] = (int)(cy + (img->get_y() - cy) * factor);
        obj["scale"] = img->get_scale() * factor;
        obj["rotation"] = img->get_rotation();
        obj["spriteIndex"] = img->get_spriteIndex();
        objectStates.append(obj);
    }

    emit resizeRequested(objectStates);
}

void SelectionTool::rotateSelected(qreal degrees, int canvasW, int canvasH) {
    Q_UNUSED(canvasW)
    Q_UNUSED(canvasH)

    ObjectLayer* layer = getActiveObjectLayer();
    if (!layer) return;

    qreal cx, cy;
    if (!getSelectionCenter(layer, cx, cy)) return;

    qreal rad = degrees * M_PI / 180.0;
    qreal cosA = std::cos(rad);
    qreal sinA = std::sin(rad);

    QVariantList objectStates;

    for (ObjectImage* img : layer->getSelectedImages()) {
        qreal dx = img->get_x() - cx;
        qreal dy = img->get_y() - cy;

        QVariantMap obj;
        obj["id"] = img->get_id();
        obj["x"] = (int)(cx + dx * cosA - dy * sinA);
        obj["y"] = (int)(cy + dx * sinA + dy * cosA);
        obj["scale"] = img->get_scale();
        obj["rotation"] = img->get_rotation() + degrees;
        obj["spriteIndex"] = img->get_spriteIndex();
        objectStates.append(obj);
    }

    emit rotateRequested(objectStates);
}

void SelectionTool::clearSelection() {
    ObjectLayer* l = getActiveObjectLayer();
    if (l) l->clearSelection();
    emit selectionChanged(); emit hasSelectionChanged();
}

bool SelectionTool::isRectSelecting() const { return rectSelecting; }
int  SelectionTool::getSelRectX()     const { return std::min(selRectStartX,  selRectCurrentX); }
int  SelectionTool::getSelRectY()     const { return std::min(selRectStartY,  selRectCurrentY); }
int  SelectionTool::getSelRectW()     const { return std::abs(selRectCurrentX - selRectStartX); }
int  SelectionTool::getSelRectH()     const { return std::abs(selRectCurrentY - selRectStartY); }



// =====================
// AutoFillTool
// =====================
AutoFillTool::AutoFillTool(QObject* parent)
    : QObject(parent), canvas(nullptr) {}

CanvasLogic* AutoFillTool::get_canvas() const { return canvas; }
void AutoFillTool::set_canvas(CanvasLogic* c) { canvas = c; }

void AutoFillTool::onPressed(int x, int y) {
    isDrawingRect = true;
    startX = currentX = x;
    startY = currentY = y;
    emit isDrawingRectChanged();
    emit rectChanged();
}

void AutoFillTool::onMoved(int x, int y) {
    if (!isDrawingRect) return;
    currentX = x;
    currentY = y;
    emit rectChanged();
}

void AutoFillTool::onReleased(int x, int y) {
    if (!isDrawingRect) return;
    currentX = x;
    currentY = y;
    isDrawingRect = false;
    emit isDrawingRectChanged();
    emit rectChanged();
    emit rectFinished();
}

void AutoFillTool::generate(QVariantList spriteIndices,
                            int spacing,
                            qreal minScale, qreal maxScale,
                            qreal minRot, qreal maxRot,
                            int seed)
{
    if (!canvas || spriteIndices.isEmpty()) return;

    // Vide les objets précédents SANS toucher aux couches existantes
    generatedObjects.clear();

    int rx = get_rectX(), ry = get_rectY();
    int rw = get_rectW(), rh = get_rectH();
    if (rw <= 0 || rh <= 0) return;

    QRandomGenerator rng(static_cast<quint32>(seed));
    int step = qMax(1, spacing);
    QVector<ObjectImage*> sprites = canvas->get_objects();
    int spriteCount = spriteIndices.size();

    for (int gx = rx + step/2; gx < rx + rw; gx += step) {
        for (int gy = ry + step/2; gy < ry + rh; gy += step) {

            int jitterRange = qMax(1, step / 2);
            int px = gx + (int)(rng.bounded(jitterRange * 2) - jitterRange);
            int py = gy + (int)(rng.bounded(jitterRange * 2) - jitterRange);

            px = qBound(rx, px, rx + rw - 1);
            py = qBound(ry, py, ry + rh - 1);

            int pick      = rng.bounded(spriteCount);
            int spriteIdx = spriteIndices[pick].toInt();
            if (spriteIdx < 0 || spriteIdx >= sprites.size()) continue;

            // Taille et rotation aléatoires dans les fourchettes
            qreal scale = minScale + (maxScale - minScale) * rng.generateDouble();
            qreal rot   = minRot   + (maxRot   - minRot)   * rng.generateDouble();

            // Récupère les dimensions natives du sprite pour le rendu correct
            int sw = sprites[spriteIdx]->get_image_obj().width();
            int sh = sprites[spriteIdx]->get_image_obj().height();

            // Stocke l'objet localement sans toucher aux couches
            generatedObjects.append({spriteIdx, px, py, scale, rot, sw, sh});
        }
    }
}

void AutoFillTool::cancel() {
    // Vide juste la liste locale, ne touche à aucune couche
    generatedObjects.clear();
}

QVariantList AutoFillTool::getGeneratedObjects() const {
    QVariantList result;
    for (const auto& obj : generatedObjects) {
        QVariantMap m;
        m["spriteIndex"] = obj.spriteIndex;
        m["x"]           = obj.x;
        m["y"]           = obj.y;
        m["scale"]       = obj.scale;
        m["rotation"]    = obj.rotation;
        m["width"]       = obj.width;   
        m["height"]      = obj.height;
        result.append(m);
    }
    return result;
}

void AutoFillTool::applyToActiveLayer() {
    if (!canvas || generatedObjects.isEmpty()) return;

    // Récupère la couche objet active
    auto opt = canvas->getActiveLayer();
    if (!opt) return;
    auto var = *opt;
    if (!std::holds_alternative<ObjectLayer*>(var)) return;

    // Place chaque objet sur la couche active
    for (const auto& obj : generatedObjects) {
        canvas->addObjectToLayer(
            canvas->getActiveLayerIndex(),
            obj.spriteIndex,
            obj.x, obj.y,
            obj.scale,
            obj.rotation,
            -1
            );
    }

    // Vide la liste après application
    generatedObjects.clear();
}

bool AutoFillTool::get_isDrawingRect() const { return isDrawingRect; }
int  AutoFillTool::get_rectX() const { return qMin(startX, currentX); }
int  AutoFillTool::get_rectY() const { return qMin(startY, currentY); }
int  AutoFillTool::get_rectW() const { return qAbs(currentX - startX); }
int  AutoFillTool::get_rectH() const { return qAbs(currentY - startY); }
