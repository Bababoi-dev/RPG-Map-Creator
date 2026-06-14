#ifndef PIXEL_TOOLS_HPP
#define PIXEL_TOOLS_HPP

#include <QObject>
#include <QString>
#include <vector>
#include "tool/tool_logic.h"
#include <QMap>
#include <QPoint>
#include <QImage>
#include "objectLayer.h"


class ToolEnums : public QObject {
    Q_OBJECT
public:
    enum ToolShape { Circle = 0, Square = 1, Diamond = 2 };
    Q_ENUM(ToolShape)
};
using ToolShape = ToolEnums::ToolShape;


// =====================
// Classe mère
// =====================
class ToolBase : public QObject {
    Q_OBJECT

    Q_PROPERTY(int brush_size READ get_brush_size WRITE set_brush_size NOTIFY brush_sizeChanged)
    Q_PROPERTY(ToolShape shape READ get_shape WRITE set_shape NOTIFY shapeChanged)

protected:
    int brush_size;
    CanvasLogic* canvas;
    ToolShape shape;

public:
    explicit ToolBase(QObject* parent = nullptr);

    // getters/setters communs
    Q_INVOKABLE int get_brush_size() const;
    Q_INVOKABLE void set_brush_size(int);

    Q_INVOKABLE CanvasLogic* get_canvas() const;
    Q_INVOKABLE void set_canvas(CanvasLogic*);

    Q_INVOKABLE ToolShape get_shape() const;
    Q_INVOKABLE void set_shape(ToolShape);

    // commun
    std::vector<std::vector<int>> calculate_radius(int x, int y) const;

    // chaque outil implémente son draw
    Q_INVOKABLE virtual void draw(int center_x, int center_y) = 0;

    Q_INVOKABLE QVariantList getAffectedPixels(int center_x, int center_y) const;

signals:
    void brush_sizeChanged();
    void shapeChanged();
};

//Partie outils pixels (Hasna)

// =====================
// Pencil
// =====================
class Pencil : public ToolBase {
    Q_OBJECT
    Q_PROPERTY(QString color READ get_color WRITE set_color NOTIFY colorChanged)
    Q_PROPERTY(int opacity READ get_opacity WRITE set_opacity NOTIFY opacityChanged)

private:
    QString color;
    int opacity;

public:
    Q_INVOKABLE explicit Pencil(QObject* parent = nullptr);

    Q_INVOKABLE QString get_color() const;
    Q_INVOKABLE void set_color(const QString&);
    Q_INVOKABLE int get_opacity() const;
    Q_INVOKABLE void set_opacity(int);

    Q_INVOKABLE void draw(int center_x, int center_y) override;

signals:
    void colorChanged();
    void opacityChanged();
};

// =====================
// Eraser
// =====================
class Eraser : public ToolBase {
    Q_OBJECT
public:
    Q_INVOKABLE explicit Eraser(QObject* parent = nullptr);

    Q_INVOKABLE void draw(int center_x, int center_y) override;
};

//Partie outils object (Marwa)


// =====================
// ObjectBrush
// =====================
class ObjectBrush : public QObject {
    Q_OBJECT
    Q_PROPERTY(int brush_size READ get_brush_size WRITE set_brush_size NOTIFY brush_sizeChanged)
    Q_PROPERTY(int spacing    READ get_spacing    WRITE set_spacing    NOTIFY spacingChanged)
    Q_PROPERTY(QVariantList selectedSpriteIndices
                   READ  get_selectedSpriteIndices
                       WRITE set_selectedSpriteIndices
                           NOTIFY selectedSpriteIndicesChanged)
private:
    int brush_size;
    int spacing;
    CanvasLogic* canvas;
    QVariantList selectedSpriteIndices;
    int lastPlacedX;
    int lastPlacedY;
public:
    Q_INVOKABLE explicit ObjectBrush(QObject* parent = nullptr);
    Q_INVOKABLE int  get_brush_size() const;
    Q_INVOKABLE void set_brush_size(int s);
    Q_INVOKABLE int  get_spacing() const;
    Q_INVOKABLE void set_spacing(int s);
    Q_INVOKABLE CanvasLogic* get_canvas() const;
    Q_INVOKABLE void set_canvas(CanvasLogic* c);
    Q_INVOKABLE QVariantList get_selectedSpriteIndices() const;
    Q_INVOKABLE void set_selectedSpriteIndices(const QVariantList& list);
    Q_INVOKABLE bool placeObject(int x, int y);
    Q_INVOKABLE void resetLastPlaced();
signals:
    void brush_sizeChanged();
    void spacingChanged();
    void selectedSpriteIndicesChanged();
};

// =====================
// ObjectEraser
// =====================
class ObjectEraser : public QObject {
    Q_OBJECT
    Q_PROPERTY(int brush_size READ get_brush_size WRITE set_brush_size NOTIFY brush_sizeChanged)
    Q_PROPERTY(ToolShape shape READ get_shape WRITE set_shape NOTIFY shapeChanged)
private:
    int brush_size;
    ToolShape shape;
    CanvasLogic* canvas;
    std::vector<std::vector<int>> calculate_radius(int x, int y) const;
public:
    Q_INVOKABLE explicit ObjectEraser(QObject* parent = nullptr);
    Q_INVOKABLE int  get_brush_size() const;
    Q_INVOKABLE void set_brush_size(int s);
    Q_INVOKABLE ToolShape get_shape() const;
    Q_INVOKABLE void set_shape(ToolShape s);
    Q_INVOKABLE CanvasLogic* get_canvas() const;
    Q_INVOKABLE void set_canvas(CanvasLogic* c);
    Q_INVOKABLE void erase(int x, int y);
    Q_INVOKABLE QVariantList getAffectedObjectIds(int x, int y) const;
signals:
    void brush_sizeChanged();
    void shapeChanged();
};

// =====================
// SelectionTool
// =====================
class SelectionTool : public QObject {
    Q_OBJECT
    Q_PROPERTY(bool isDragging   READ get_isDragging   NOTIFY isDraggingChanged)
    Q_PROPERTY(bool hasSelection READ get_hasSelection NOTIFY hasSelectionChanged)
private:
    CanvasLogic* canvas;
    bool rectSelecting;
    int selRectStartX, selRectStartY;
    int selRectCurrentX, selRectCurrentY;
    bool isDraggingObj;
    int dragStartX, dragStartY;
    QMap<int, QPoint> dragStartPositions;
    struct ClipboardEntry {
        QImage image;
        int relX, relY;
        qreal scale, rotation;
        int spriteIndex;
    };
    QVector<ClipboardEntry> clipboard;
    ObjectLayer* getActiveObjectLayer() const;
    bool getSelectionCenter(ObjectLayer* layer, qreal& cx, qreal& cy) const;
    QVariantList getSelectedObjectIds() const;
    QVariantList getSelectedObjectStates() const;

public:
    Q_INVOKABLE explicit SelectionTool(QObject* parent = nullptr);
    Q_INVOKABLE CanvasLogic* get_canvas() const;
    Q_INVOKABLE void set_canvas(CanvasLogic* c);
    Q_INVOKABLE bool get_isDragging()   const;
    Q_INVOKABLE bool get_hasSelection() const;
    Q_INVOKABLE bool onPressed(int x, int y, bool ctrlHeld);
    Q_INVOKABLE void onMoved(int x, int y);
    Q_INVOKABLE void onReleased(int x, int y);
    Q_INVOKABLE void deleteSelected();
    Q_INVOKABLE void copySelected();
    Q_INVOKABLE void pasteSelected(int pasteX, int pasteY);
    Q_INVOKABLE void resizeSelected(qreal factor, int canvasW, int canvasH);
    Q_INVOKABLE void rotateSelected(qreal degrees, int canvasW, int canvasH);
    Q_INVOKABLE void clearSelection();
    Q_INVOKABLE bool isRectSelecting() const;
    Q_INVOKABLE int  getSelRectX() const;
    Q_INVOKABLE int  getSelRectY() const;
    Q_INVOKABLE int  getSelRectW() const;
    Q_INVOKABLE int  getSelRectH() const;
signals:
    void isDraggingChanged();
    void hasSelectionChanged();
    void selectionChanged();
    void deleteRequested(QVariantList objectIds);
    void moveRequested(QVariantList objectStates);
    void pasteRequested(QVariantList objectsData);
    void rotateRequested(QVariantList objectStates);
    void resizeRequested(QVariantList objectStates);
};


// =====================
// AutoFillTool
// Génère aléatoirement des objets dans une zone rectangulaire.
// La couche est temporaire (locale) jusqu'à ce que l'utilisateur appuie sur "Appliquer".
// =====================
class AutoFillTool : public QObject {
    Q_OBJECT
    Q_PROPERTY(bool isDrawingRect READ get_isDrawingRect NOTIFY isDrawingRectChanged)
    Q_PROPERTY(int rectX READ get_rectX NOTIFY rectChanged)
    Q_PROPERTY(int rectY READ get_rectY NOTIFY rectChanged)
    Q_PROPERTY(int rectW READ get_rectW NOTIFY rectChanged)
    Q_PROPERTY(int rectH READ get_rectH NOTIFY rectChanged)

private:
    CanvasLogic* canvas;
    bool  isDrawingRect = false;
    int   startX = 0, startY = 0;
    int   currentX = 0, currentY = 0;

    // Stockage local des objets générés (pas dans m_layers)
    struct GeneratedObject {
        int   spriteIndex;
        int   x, y;
        qreal scale, rotation;
        int   width;
        int   height;
    };
    QVector<GeneratedObject> generatedObjects;

public:
    Q_INVOKABLE explicit AutoFillTool(QObject* parent = nullptr);

    Q_INVOKABLE CanvasLogic* get_canvas() const;
    Q_INVOKABLE void set_canvas(CanvasLogic* c);

    Q_INVOKABLE void onPressed(int x, int y);
    Q_INVOKABLE void onMoved(int x, int y);
    Q_INVOKABLE void onReleased(int x, int y);

    Q_INVOKABLE void generate(QVariantList spriteIndices,
                              int spacing,
                              qreal minScale, qreal maxScale,
                              qreal minRot, qreal maxRot,
                              int seed);

    // Vide juste les objets générés sans toucher aux couches
    Q_INVOKABLE void cancel();

    // Retourne les objets pour affichage preview ET pour envoi réseau
    Q_INVOKABLE QVariantList getGeneratedObjects() const;

    // Applique les objets sur la couche objet active
    Q_INVOKABLE void applyToActiveLayer();

    bool get_isDrawingRect() const;
    int  get_rectX() const;
    int  get_rectY() const;
    int  get_rectW() const;
    int  get_rectH() const;

signals:
    void isDrawingRectChanged();
    void rectChanged();
    void rectFinished();
};

#endif
