/*
 * unified_tools.cpp
 *
 * Implémentations de ObjectBrush, ObjectEraser, UnifiedBrush, UnifiedEraser, SelectionTool.
 */

#include "unified_tools.hpp"
#include "pixelLayer.h"
#include "pixel.h"
#include <cmath>
#include <QRandomGenerator>


// ============================================================
// UnifiedBrush
// ============================================================

UnifiedBrush::UnifiedBrush(QObject* parent)
    : QObject(parent), canvas(nullptr) {
    pencil   = new Pencil(this);
    objBrush = new ObjectBrush(this);
}

bool UnifiedBrush::activeLayerIsObject() const {
    if (!canvas) return false;
    auto opt = canvas->getActiveLayer();
    if (!opt) return false;
    return std::holds_alternative<ObjectLayer*>(*opt);
}

// ---- getters / setters qui propagent aux deux outils internes ----

int UnifiedBrush::get_brush_size() const { return pencil->get_brush_size(); }
void UnifiedBrush::set_brush_size(int s) {
    pencil->set_brush_size(s);
    objBrush->set_brush_size(s);    // même taille pour les deux
    emit brush_sizeChanged();
}

ToolShape UnifiedBrush::get_shape() const { return pencil->get_shape(); }
void UnifiedBrush::set_shape(ToolShape s) {
    pencil->set_shape(s);
    // ObjectBrush n'a pas de forme (les objets sont toujours placés au centre)
    // mais on stocke quand même pour cohérence UI si besoin futur
    emit shapeChanged();
}

QString UnifiedBrush::get_color() const { return pencil->get_color(); }
void UnifiedBrush::set_color(const QString& c) {
    pencil->set_color(c);
    emit colorChanged();
}

int UnifiedBrush::get_opacity() const { return pencil->get_opacity(); }
void UnifiedBrush::set_opacity(int o) {
    pencil->set_opacity(o);
    emit opacityChanged();
}

int UnifiedBrush::get_spacing() const { return objBrush->get_spacing(); }
void UnifiedBrush::set_spacing(int s) {
    objBrush->set_spacing(s);
    emit spacingChanged();
}

QVariantList UnifiedBrush::get_selectedSpriteIndices() const { return objBrush->get_selectedSpriteIndices(); }
void UnifiedBrush::set_selectedSpriteIndices(const QVariantList& list) {
    objBrush->set_selectedSpriteIndices(list);
    emit selectedSpriteIndicesChanged();
}

CanvasLogic* UnifiedBrush::get_canvas() const { return canvas; }
void UnifiedBrush::set_canvas(CanvasLogic* c) {
    canvas = c;
    pencil->set_canvas(c);
    objBrush->set_canvas(c);
}

void UnifiedBrush::draw(int x, int y) {
    // Dispatch selon le type de couche active
    if (activeLayerIsObject()) {
        objBrush->placeObject(x, y);
    } else {
        pencil->draw(x, y);
    }
}

void UnifiedBrush::resetLastPlaced() {
    objBrush->resetLastPlaced();
}

QVariantList UnifiedBrush::getAffectedPixels(int x, int y) const {
    // Sur couche pixel : retourne la liste pour l'envoi réseau
    // Sur couche objet : liste vide (le réseau objet n'est pas encore géré)
    if (activeLayerIsObject()) return QVariantList();
    return pencil->getAffectedPixels(x, y);
}

// ============================================================
// UnifiedEraser
// ============================================================

UnifiedEraser::UnifiedEraser(QObject* parent)
    : QObject(parent), canvas(nullptr) {
    eraser    = new Eraser(this);
    objEraser = new ObjectEraser(this);
}

bool UnifiedEraser::activeLayerIsObject() const {
    if (!canvas) return false;
    auto opt = canvas->getActiveLayer();
    if (!opt) return false;
    return std::holds_alternative<ObjectLayer*>(*opt);
}

int UnifiedEraser::get_brush_size() const { return eraser->get_brush_size(); }
void UnifiedEraser::set_brush_size(int s) {
    eraser->set_brush_size(s);
    objEraser->set_brush_size(s);
    emit brush_sizeChanged();
}

ToolShape UnifiedEraser::get_shape() const { return eraser->get_shape(); }
void UnifiedEraser::set_shape(ToolShape s) {
    eraser->set_shape(s);
    objEraser->set_shape(s);    // même forme pour pixel et objet
    emit shapeChanged();
}

CanvasLogic* UnifiedEraser::get_canvas() const { return canvas; }
void UnifiedEraser::set_canvas(CanvasLogic* c) {
    canvas = c;
    eraser->set_canvas(c);
    objEraser->set_canvas(c);
}

void UnifiedEraser::draw(int x, int y) {
    if (activeLayerIsObject()) {
        objEraser->erase(x, y);
    } else {
        eraser->draw(x, y);
    }
}

QVariantList UnifiedEraser::getAffectedPixels(int x, int y) const {
    if (activeLayerIsObject()) return QVariantList();
    return eraser->getAffectedPixels(x, y);
}

QVariantList UnifiedEraser::getAffectedObjectIds(int x, int y) const {
    if (!activeLayerIsObject()) return QVariantList();
    return objEraser->getAffectedObjectIds(x, y);
}

