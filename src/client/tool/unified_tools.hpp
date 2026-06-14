#ifndef UNIFIED_TOOLS_HPP
#define UNIFIED_TOOLS_HPP

/*
 * unified_tools.hpp
 *
 * Ce fichier définit trois classes qui unifient le comportement des outils
 * sur les couches PIXEL et OBJET.
 *
 * Principe :
 *   - UnifiedBrush  : quand on appelle draw(), il regarde si la couche active
 *                     est un PixelLayer → délègue à Pencil
 *                     est un ObjectLayer → délègue à ObjectBrush
 *   - UnifiedEraser : même logique mais pour l'effacement
 *   - SelectionTool : outil de sélection/déplacement/copie pour les ObjectLayer
 *
 * Pourquoi un fichier séparé ?
 *   Pour ne pas modifier pixel_tools.hpp original et éviter tout conflit.
 *
 * Ce que le QML doit faire :
 *   - Remplacer pencil.draw() / eraser.draw() par unifiedBrush.draw() / unifiedEraser.draw()
 *   - Garder EXACTEMENT la même UI
 *   - Appeler unifiedBrush.set_color(), set_opacity(), set_brush_size(), set_shape()
 *     => propagation automatique aux outils internes
 */

#include <QObject>
#include <QString>
#include <QVariantList>
#include <QMap>
#include <QPoint>
#include <QImage>
#include <QVector>
#include "pixel_tools.hpp"
#include "objectLayer.h"
#include "objectImage.h"



// ============================================================
// UnifiedBrush
// Expose exactement la même interface que Pencil.
// Dispatch automatique : PixelLayer → Pencil, ObjectLayer → ObjectBrush.
// ============================================================
class UnifiedBrush : public QObject {
    Q_OBJECT
    // Propriétés identiques à Pencil → le QML ne change pas
    Q_PROPERTY(int brush_size READ get_brush_size WRITE set_brush_size NOTIFY brush_sizeChanged)
    Q_PROPERTY(ToolShape shape READ get_shape WRITE set_shape NOTIFY shapeChanged)
    Q_PROPERTY(QString color READ get_color WRITE set_color NOTIFY colorChanged)
    Q_PROPERTY(int opacity READ get_opacity WRITE set_opacity NOTIFY opacityChanged)
    // Propriétés supplémentaires pour ObjectBrush (ignorées sur couche pixel)
    Q_PROPERTY(int spacing READ get_spacing WRITE set_spacing NOTIFY spacingChanged)
    Q_PROPERTY(QVariantList selectedSpriteIndices
                   READ  get_selectedSpriteIndices
                       WRITE set_selectedSpriteIndices
                           NOTIFY selectedSpriteIndicesChanged)

private:
    Pencil*      pencil;
    ObjectBrush* objBrush;
    CanvasLogic* canvas;
    bool activeLayerIsObject() const;

public:
    Q_INVOKABLE explicit UnifiedBrush(QObject* parent = nullptr);

    // Interface commune (identique à l'ancien Pencil dans le QML)
    Q_INVOKABLE int  get_brush_size() const;
    Q_INVOKABLE void set_brush_size(int s);
    Q_INVOKABLE ToolShape get_shape() const;
    Q_INVOKABLE void set_shape(ToolShape s);
    Q_INVOKABLE QString get_color() const;
    Q_INVOKABLE void set_color(const QString& c);
    Q_INVOKABLE int  get_opacity() const;
    Q_INVOKABLE void set_opacity(int o);

    // Interface objet (nouvelles propriétés)
    Q_INVOKABLE int  get_spacing() const;
    Q_INVOKABLE void set_spacing(int s);
    Q_INVOKABLE QVariantList get_selectedSpriteIndices() const;
    Q_INVOKABLE void set_selectedSpriteIndices(const QVariantList& list);

    Q_INVOKABLE CanvasLogic* get_canvas() const;
    Q_INVOKABLE void set_canvas(CanvasLogic* c);

    // draw() remplace pencil.draw() dans le QML
    Q_INVOKABLE void draw(int x, int y);

    // resetLastPlaced() à appeler sur onPressed (pour l'espacement objet)
    Q_INVOKABLE void resetLastPlaced();

    // getAffectedPixels() pour l'envoi réseau pixel (retourne [] sur couche objet)
    Q_INVOKABLE QVariantList getAffectedPixels(int x, int y) const;

signals:
    void brush_sizeChanged();
    void shapeChanged();
    void colorChanged();
    void opacityChanged();
    void spacingChanged();
    void selectedSpriteIndicesChanged();
};

// ============================================================
// UnifiedEraser
// Expose la même interface qu'Eraser.
// Dispatch : PixelLayer → Eraser, ObjectLayer → ObjectEraser.
// ============================================================
class UnifiedEraser : public QObject {
    Q_OBJECT
    Q_PROPERTY(int brush_size READ get_brush_size WRITE set_brush_size NOTIFY brush_sizeChanged)
    Q_PROPERTY(ToolShape shape READ get_shape WRITE set_shape NOTIFY shapeChanged)

private:
    Eraser*       eraser;
    ObjectEraser* objEraser;
    CanvasLogic*  canvas;
    bool activeLayerIsObject() const;

public:
    Q_INVOKABLE explicit UnifiedEraser(QObject* parent = nullptr);

    Q_INVOKABLE int  get_brush_size() const;
    Q_INVOKABLE void set_brush_size(int s);
    Q_INVOKABLE ToolShape get_shape() const;
    Q_INVOKABLE void set_shape(ToolShape s);
    Q_INVOKABLE CanvasLogic* get_canvas() const;
    Q_INVOKABLE void set_canvas(CanvasLogic* c);

    // draw() remplace eraser.draw() dans le QML
    Q_INVOKABLE void draw(int x, int y);

    // getAffectedPixels() pour l'envoi réseau pixel
    Q_INVOKABLE QVariantList getAffectedPixels(int x, int y) const;
    Q_INVOKABLE QVariantList getAffectedObjectIds(int x, int y) const;

signals:
    void brush_sizeChanged();
    void shapeChanged();
};



#endif // UNIFIED_TOOLS_HPP
