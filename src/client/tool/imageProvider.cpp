#include "imageProvider.h"

//##Constructeurs###
ImageProvider::ImageProvider(void):QQuickImageProvider(QQuickImageProvider::Image), canvas_instance(nullptr){};

//###Getters###
CanvasLogic* ImageProvider::get_canvas_instance(){
    return this->canvas_instance;
};

//###Setters###
void ImageProvider::set_canvas_instance(QObject* newInstance){
    this->canvas_instance = qobject_cast<CanvasLogic*>(newInstance);
};

//###Autres Fonctions###
QImage ImageProvider::requestImage(const QString& id, QSize* size, const QSize &requestedSize){
    CanvasLogic* canvas = this->get_canvas_instance();
    if (!canvas){
        return QImage(); //fallback
    }

    int index = id.toInt();
    ObjectImage* image_obj = canvas->get_object_from_objects(index);
    if(!image_obj){
        return QImage(); //fallback
    };

    QImage image = image_obj->get_image_obj();

    if(size){
        *size = image.size();
    }
    return image;
};
