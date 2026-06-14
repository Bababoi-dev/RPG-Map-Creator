#ifndef OBJECTIMAGE_H
#define OBJECTIMAGE_H

#include <QObject>
#include <QString>
#include <QImage>

class ObjectImage: public QObject {
    Q_OBJECT;
    Q_PROPERTY(QImage image_obj READ get_image_obj WRITE set_image_obj NOTIFY image_objChanged);
    Q_PROPERTY(int id READ get_id WRITE set_id NOTIFY idChanged);
    Q_PROPERTY(int x READ get_x WRITE set_x NOTIFY xChanged);
    Q_PROPERTY(int y READ get_y WRITE set_y NOTIFY yChanged);
    Q_PROPERTY(QObject* parent READ get_parent WRITE set_parent NOTIFY parentChanged);

    Q_PROPERTY(qreal scale       READ get_scale       WRITE set_scale       NOTIFY scaleChanged)
    Q_PROPERTY(qreal rotation    READ get_rotation    WRITE set_rotation    NOTIFY rotationChanged)
    Q_PROPERTY(int   spriteIndex READ get_spriteIndex WRITE set_spriteIndex NOTIFY spriteIndexChanged)
    Q_PROPERTY(bool  selected    READ get_selected    WRITE set_selected    NOTIFY selectedChanged)

private:
    int id = -1;
    int x = 0;
    int y = 0;
    QObject* parent = nullptr;
    QImage image_obj;

    qreal scale       = 1.0;
    qreal rotation    = 0.0;
    int   spriteIndex = -1;
    bool  selected    = false;

public:
    //constructeurs
    explicit ObjectImage(QObject* _parent = nullptr); //par défaut
    ObjectImage(QImage, QObject* _parent = nullptr); //pour des initialisations d'images
    ObjectImage(QImage, int, int, int, QObject* _parent = nullptr);

    //getters
    QImage get_image_obj(void);
    int get_id(void);
    int get_x(void);
    int get_y(void);
    QObject* get_parent(void);

    //setters
    void set_image_obj(QImage);
    void set_id(int);
    void set_x(int);
    void set_y(int);
    void set_parent(QObject*);


    qreal get_scale()       const;
    qreal get_rotation()    const;
    int   get_spriteIndex() const;
    bool  get_selected()    const;
    void  set_scale(qreal);
    void  set_rotation(qreal);
    void  set_spriteIndex(int);
    void  set_selected(bool);
    int   displayWidth()  const;
    int   displayHeight() const;
    bool  containsPoint(int px, int py) const;
    bool  intersectsRect(int rx, int ry, int rw, int rh) const;



signals:
    void image_objChanged(void);
    void idChanged(void);
    void xChanged(void);
    void yChanged(void);
    void parentChanged(void);

    void scaleChanged();
    void rotationChanged();
    void spriteIndexChanged();
    void selectedChanged();
};

#endif // OBJECTIMAGE_H
