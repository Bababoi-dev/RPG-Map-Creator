#include <QObject>
#include "objectImage.h"
#include <QString>

//###constructeurs###
ObjectImage::ObjectImage(QObject* _parent):parent(_parent){}; //par défaut
ObjectImage::ObjectImage(QImage _image_obj,int _id, int _x, int _y, QObject* _parent):image_obj(_image_obj), id(_id), x(_x), y(_y), parent(_parent){};
ObjectImage::ObjectImage(QImage _image_obj, QObject* _parent): image_obj(_image_obj), parent(_parent){} //pour avoir les images
//###getters###
QImage ObjectImage::get_image_obj(void){
    return this->image_obj;
};

int ObjectImage::get_id(void){
    return this->id;
};

int ObjectImage::get_x(void){
    return this->x;
};

int ObjectImage::get_y(void){
    return this->y;
};

QObject* ObjectImage::get_parent(void){
    return this->parent;
}

//###setters###
void ObjectImage::set_image_obj(QImage newPath_to_image){
    this->image_obj = newPath_to_image;
};

void ObjectImage::set_id(int newId){
    this->id = newId;
};

void ObjectImage::set_x(int newX){
    this->x = newX;
};

void ObjectImage::set_y(int newY){
    this->y = newY;
};

void ObjectImage::set_parent(QObject* newParent){
    this->parent = newParent;
}



qreal ObjectImage::get_scale()       const { return scale; }

qreal ObjectImage::get_rotation()    const { return rotation; }

int   ObjectImage::get_spriteIndex() const { return spriteIndex; }

bool  ObjectImage::get_selected()    const { return selected; }

void  ObjectImage::set_scale(qreal v)     { scale = v;        emit scaleChanged(); }

void  ObjectImage::set_rotation(qreal v)  { rotation = v;     emit rotationChanged(); }

void  ObjectImage::set_spriteIndex(int v) { spriteIndex = v;  emit spriteIndexChanged(); }

void  ObjectImage::set_selected(bool v)   { selected = v;     emit selectedChanged(); }


int ObjectImage::displayWidth() const {
    return image_obj.isNull() ? (int)(10*scale) : (int)(image_obj.width()*scale);
}

int ObjectImage::displayHeight() const {
    return image_obj.isNull() ? (int)(10*scale) : (int)(image_obj.height()*scale);
}

bool ObjectImage::containsPoint(int px, int py) const {
    int hw = displayWidth()/2, hh = displayHeight()/2;
    return (px >= x-hw && px <= x+hw && py >= y-hh && py <= y+hh);
}

bool ObjectImage::intersectsRect(int rx, int ry, int rw, int rh) const {
    int hw = displayWidth()/2, hh = displayHeight()/2;
    return !(x+hw < rx || x-hw > rx+rw || y+hh < ry || y-hh > ry+rh);
}
