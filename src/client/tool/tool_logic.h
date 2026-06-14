#ifndef TOOL_LOGIC_H
#define TOOL_LOGIC_H

#include <QObject>
#include <QVector>
#include <QVariant>
#include <optional>
#include "pixelLayer.h"
#include "objectLayer.h"
#include "objectImage.h"

class Layer;

class CanvasLogic : public QObject {
    Q_OBJECT

    // READ : fonction de lecture
    // WRITE : fonction de modification
    // NOTIFY : signal émis lors d’un changement
    Q_PROPERTY(int c_height READ get_c_height WRITE set_c_height NOTIFY c_heightChanged);

    // Propriété Qt représentant la largeur du canvas
    Q_PROPERTY(int c_width READ get_c_width WRITE set_c_width NOTIFY c_widthChanged);

    Q_PROPERTY(QVector<ObjectImage*> objects READ get_objects WRITE set_objects NOTIFY objectsChanged);
    Q_PROPERTY(int objects_length READ get_objects_length NOTIFY objects_lengthChanged);

private:
    int c_height = 0;
    int c_width = 0;
    int objects_length = 0;
    // compteur de sprites
    int baseSpriteCount = 0;

    // Conteneur dynamique stockant les pointeurs vers les objets Layer
    QVector<std::variant<PixelLayer*, ObjectLayer*>> m_layers;
    void addPixelInternal(PixelLayer* layer, int x, int y, const QString& color, int alpha);

    QVector<ObjectImage*> objects;

public:
    explicit CanvasLogic(QObject *parent = nullptr);
    CanvasLogic(int h, int w, QObject *parent = nullptr);

    ~CanvasLogic(); //destructeur

    // Getter pour récupérer la hauteur du canvas
    int get_c_height() const;
    int get_c_width() const;

    void set_c_height(int h);
    void set_c_width(int w);

    Q_INVOKABLE void set_canvas_info(int h, int w);

    // =========================
    // Gestion des layers
    // =========================

    // Fonction pour ajouter un nouveau layer pixel
    Q_INVOKABLE void addPixelLayer();

    // Fonction pour ajouter un nouveau layer object
    Q_INVOKABLE void addObjectLayer();

    // Fonction pour supprimer un layer selon son index

    Q_INVOKABLE void removeLayer(int index);
    Q_INVOKABLE void clearCanvas();

    // Fonction pour récupérer un layer via son index
    Q_INVOKABLE std::optional<std::variant<PixelLayer*, ObjectLayer*>> getLayer(int index) const;
    Q_INVOKABLE std::optional<std::variant<PixelLayer*, ObjectLayer*>> getActiveLayer();

    //Retourne les pixels du layer
    Q_INVOKABLE QVariantList getLayerPixels(int index);
    Q_INVOKABLE QVariantList getActiveLayerPixels();

    Q_INVOKABLE int layerCount() const;
    Q_INVOKABLE QString getLayerName(int index) const;
    Q_INVOKABLE bool getLayerVisible(int index) const;
    Q_INVOKABLE void setLayerVisible(int index, bool visible);

    // pour réseau
    Q_INVOKABLE void setLayerVisibleById(int layerId, bool visible);

    Q_INVOKABLE int getActiveLayerIndex() const;
    Q_INVOKABLE void setActiveLayer(int index);

    QString resolve_sprite_path(const QString); //fonction qui aide à trouver le chemin des sprites depuis l'executable

     //Charge les images (sprites)
    Q_INVOKABLE void load_image_objects(const QString);

    Q_INVOKABLE QVector<ObjectImage*> get_objects(void);

    Q_INVOKABLE void set_objects(QVector<ObjectImage*>);

    Q_INVOKABLE void add_object_to_objects(ObjectImage*);

    Q_INVOKABLE int get_objects_length(void);

    Q_INVOKABLE ObjectImage* get_object_from_objects(int);

    // Réorganisation
    Q_INVOKABLE void moveLayerUp(int index);
    Q_INVOKABLE void moveLayerDown(int index);

    // Réorganisation réseau
    Q_INVOKABLE void moveLayerUpById(int layerId);
    Q_INVOKABLE void moveLayerDownById(int layerId);

    // Rename pour le client local
    Q_INVOKABLE void renameLayer(int index, const QString& name);
    // Rename pour appliquer le rename reçu du réseau
    Q_INVOKABLE void renameLayerById(int layerId, const QString& name);



    Q_INVOKABLE int getLayerOffsetX(int index) const;
    Q_INVOKABLE int getLayerOffsetY(int index) const;
    Q_INVOKABLE void setLayerOffsetX(int index, int x);
    Q_INVOKABLE void setLayerOffsetY(int index, int y);

    Q_INVOKABLE bool getLayerLocked(int index) const;
    //local
    Q_INVOKABLE void setLayerLocked(int index, bool locked);
    // réseau
    Q_INVOKABLE void setLayerLockedById(int layerId, bool locked);

    Q_INVOKABLE void addLayerWithName(const QString& name);
    Q_INVOKABLE void addLayerWithNameAndId(const QString& name, int layerId);
    Q_INVOKABLE void addLayerWithNameTypeAndId(const QString& name, const QString& type, int layerId);

    Q_INVOKABLE void addPixelToLayer(int layerIndex, int x, int y, const QString& color, int alpha);
    Q_INVOKABLE void addPixelToLayerById(int layerId, int x, int y, QString color, int alpha);
    Q_INVOKABLE void erasePixelFromLayerById(int layerId, int x, int y);
    Q_INVOKABLE void removeLayerById(int layerId);
    Q_INVOKABLE void setLayerOffsetById(int layerId, int x, int y);

    //Manipulation de couche object
    Q_INVOKABLE bool isObjectLayer(int index) const;
    Q_INVOKABLE QVariantList getLayerObjects(int index) const;
    Q_INVOKABLE int getSpriteCount() const;

    Q_INVOKABLE bool addImageToActiveObjectLayer(int spriteIndex, int x, int y, qreal scale);
    Q_INVOKABLE bool addObjectToLayer(int layerIndex, int spriteIndex, int x, int y, qreal scale, qreal rotation, int objectId = -1);
    Q_INVOKABLE int  importSprite(const QString& filePath);

    //Manipulation des sorites importer
    Q_INVOKABLE int importSpriteFromBase64AtIndex(int spriteIndex,
                                                  const QString& base64Data,
                                                  const QString& fileName);

    Q_INVOKABLE void deleteObjectsByIds(int layerIndex, const QVariantList& objectIds);
    Q_INVOKABLE void moveObjects(int layerIndex, const QVariantList& objects);
    Q_INVOKABLE void rotateObjects(int layerIndex, const QVariantList& objects);
    Q_INVOKABLE void resizeObjects(int layerIndex, const QVariantList& objects);


signals:
    void c_heightChanged();
    void c_widthChanged();
    void layersChanged();
    void activeLayerChanged();
    void objectsChanged(void);
    void objects_lengthChanged(void);
};

#endif
