#ifndef OBJECTLAYER_H
#define OBJECTLAYER_H

#include <QObject>
#include <QString>
#include "objectImage.h"

class ObjectLayer : public QObject {
    /*
     * Cette classe gère les couches objects qui ont un fonctionnement distinct par rapport au couches pixel
    */
    Q_OBJECT

    Q_PROPERTY(bool active READ get_active WRITE set_active NOTIFY activeChanged)
    Q_PROPERTY(bool locked READ get_locked WRITE set_locked NOTIFY lockedChanged)
    Q_PROPERTY(bool visible READ get_visible WRITE set_visible NOTIFY visibleChanged)
    Q_PROPERTY(QString name READ get_name WRITE set_name NOTIFY nameChanged)
    Q_PROPERTY(QObject* parent READ get_parent WRITE set_parent NOTIFY parentChanged)
    Q_PROPERTY(int offsetX READ get_offsetX WRITE set_offsetX NOTIFY offsetXChanged)
    Q_PROPERTY(int offsetY READ get_offsetY WRITE set_offsetY NOTIFY offsetYChanged)
    Q_PROPERTY(int id READ get_id WRITE set_id NOTIFY idChanged)
    Q_PROPERTY(QVector<ObjectImage*> images READ get_images WRITE set_images NOTIFY imagesChanged)

private:
    bool active = false;
    bool visible = true;
    bool locked = false;
    QObject* parent = nullptr;
    QString name = "Object Layer";
    int offsetX = 0;
    int offsetY = 0;
    QVector<ObjectImage*> images;
    int id = -1;

public:
    //constructeurs
    explicit ObjectLayer(QObject* parent = nullptr); //défaut
    ObjectLayer(bool, bool, QString, QObject* parent = nullptr);
    ~ObjectLayer();

    //getters
    bool get_active(void);
    bool get_visible(void);
    bool get_locked(void);
    QObject* get_parent(void);
    QString get_name(void);
    int get_id(void);
    int get_offsetX(void);
    int get_offsetY(void);
    QVector<ObjectImage*> get_images(void);

    //setters
    void set_active(bool);
    void set_visible(bool);
    void set_locked(bool);
    void set_parent(QObject*);
    void set_name(QString);
    void set_offsetX(int);
    void set_id(int);
    void set_offsetY(int);
    void set_images(QVector<ObjectImage*>);

    //autres fonctions
    void load_image_objects(QString);


    ObjectImage* addImage(const QImage& img, int x, int y, qreal scale, qreal rotation, int spriteIndex, int objectId = -1);
    void removeImageById(int id);
    ObjectImage* getImageAtPoint(int x, int y) const;
    QVector<ObjectImage*> getImagesInRect(int rx, int ry, int rw, int rh) const;
    void clearSelection();
    QVector<ObjectImage*> getSelectedImages() const;
    QVariantList getImagesAsVariantList() const;

signals:
    void activeChanged(void);
    void visibleChanged(void);
    void parentChanged(void);
    void nameChanged(void);
    void offsetXChanged(void);
    void offsetYChanged(void);
    void lockedChanged(void);
    void imagesChanged(void);
    void idChanged(void);
};

#endif // OBJECTLAYER_H
