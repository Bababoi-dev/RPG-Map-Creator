#ifndef IMAGEPROVIDER_H
#define IMAGEPROVIDER_H

#include <QQuickImageProvider>
#include "tool_logic.h"

class ImageProvider: public QQuickImageProvider{
    Q_OBJECT;
private:
    CanvasLogic* canvas_instance;

public:
    //constructeurs
    Q_INVOKABLE ImageProvider(void);

    //getters
    Q_INVOKABLE CanvasLogic* get_canvas_instance(void);

    //setters
    Q_INVOKABLE void set_canvas_instance(QObject*);

    //autres fonctions
    QImage requestImage(const QString&, QSize* size, const QSize &requestedSize) override;


};

#endif // IMAGEPROVIDER_H
