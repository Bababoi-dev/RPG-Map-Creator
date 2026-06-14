/*
 * Ce fichier est celui qui gère l'implémentation de la classe objetLayer et le système d'ajout de
 * couches objets à la hiérarchie de couches
*/

#include <QObject>
#include "objectLayer.h"
#include <QVariant>

//###constructeurs###
ObjectLayer::ObjectLayer(QObject* _parent)
    : QObject(_parent), parent(_parent) {} //par défaut

ObjectLayer::ObjectLayer(bool _active, bool _visible, QString _name, QObject* _parent)
    : QObject(_parent), active(_active), visible(_visible), parent(_parent), name(_name) {}

ObjectLayer::~ObjectLayer() {
    for (ObjectImage* img : images) delete img;
    images.clear();
}
//######

//###getters###
bool ObjectLayer::get_active(void){
    return this->active;
};

bool ObjectLayer::get_visible(void){
    return this->visible;
};

bool ObjectLayer::get_locked(void){
    return this->locked;
};

QObject* ObjectLayer::get_parent(void){
    return this->parent;
};

QString ObjectLayer::get_name(void){
    return this->name;
};

int ObjectLayer::get_offsetX(void){
    return this->offsetX;
};

int ObjectLayer::get_offsetY(void){
    return this->offsetY;
};

int ObjectLayer::get_id(void){
    return this->id;
};

QVector<ObjectImage*> ObjectLayer::get_images(void){
    return this->images;
};
//######

//###setters###
void ObjectLayer::set_active(bool newActive){
    if (this->active == newActive) return;
    this->active = newActive;
    emit activeChanged();
};

void ObjectLayer::set_visible(bool newVisible){
    if (this->visible == newVisible) return;
    this->visible = newVisible;
    emit visibleChanged();
};

void ObjectLayer::set_locked(bool newLocked){
    if (this->locked == newLocked) return;
    this->locked = newLocked;
    emit lockedChanged();
};

void ObjectLayer::set_parent(QObject* newParent){
    if (this->parent == newParent) return;
    this->parent = newParent;
    emit parentChanged();
};

void ObjectLayer::set_name(QString new_name){
    if (this->name == new_name) return;
    this->name = new_name;
    emit nameChanged();
};

void ObjectLayer::set_offsetX(int new_offsetX){
    if (this->offsetX == new_offsetX) return;
    this->offsetX = new_offsetX;
    emit offsetXChanged();
};

void ObjectLayer::set_offsetY(int new_offsetY){
    if (this->offsetY == new_offsetY) return;
    this->offsetY = new_offsetY;
    emit offsetYChanged();
};

void ObjectLayer::set_id(int newId){
    if (this->id == newId) return;
    this->id = newId;
    emit idChanged();
};

void ObjectLayer::set_images(QVector<ObjectImage*> newImages){
    this->images = newImages;
    emit imagesChanged();
};
//######

//###autres fonctions###
ObjectImage* ObjectLayer::addImage(const QImage& img, int x, int y, qreal scale, qreal rotation, int spriteIndex, int objectId) {
    ObjectImage* obj = new ObjectImage(this);
    obj->set_image_obj(img);
    obj->set_x(x);
    obj->set_y(y);
    obj->set_scale(scale);
    obj->set_rotation(rotation);
    obj->set_spriteIndex(spriteIndex);
    obj->set_id(objectId);
    obj->set_selected(false);
    images.append(obj);
    emit imagesChanged();
    return obj;
}

void ObjectLayer::removeImageById(int id) {
    for (int i = 0; i < images.size(); ++i)
        if (images[i]->get_id() == id) { delete images[i]; images.remove(i); emit imagesChanged(); return; }
}
ObjectImage* ObjectLayer::getImageAtPoint(int x, int y) const {
    for (int i = images.size()-1; i >= 0; --i)
        if (images[i]->containsPoint(x, y)) return images[i];
    return nullptr;
}
QVector<ObjectImage*> ObjectLayer::getImagesInRect(int rx, int ry, int rw, int rh) const {
    QVector<ObjectImage*> res;
    for (ObjectImage* img : images) if (img->intersectsRect(rx, ry, rw, rh)) res.append(img);
    return res;
}
void ObjectLayer::clearSelection() { for (ObjectImage* img : images) img->set_selected(false); }
QVector<ObjectImage*> ObjectLayer::getSelectedImages() const {
    QVector<ObjectImage*> res;
    for (ObjectImage* img : images) if (img->get_selected()) res.append(img);
    return res;
}
QVariantList ObjectLayer::getImagesAsVariantList() const {
    QVariantList result;
    for (ObjectImage* img : images) {
        QVariantMap m;
        m["id"]=img->get_id(); m["x"]=img->get_x(); m["y"]=img->get_y();
        m["scale"]=img->get_scale(); m["rotation"]=img->get_rotation();
        m["spriteIndex"]=img->get_spriteIndex(); m["selected"]=img->get_selected();
        m["width"]=img->displayWidth(); m["height"]=img->displayHeight();
        result.append(m);
    }
    return result;
}
//######
