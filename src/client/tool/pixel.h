#ifndef PIXEL_H
#define PIXEL_H

#include <QObject>

#include <QString>

class Pixel : public QObject{

    Q_OBJECT

    // la coordonnée X
    // READ getX : fonction qui retourne la valeur
    // WRITE setX : fonction qui modifie la valeur
    // NOTIFY xChanged : signal émis quand la valeur change
    Q_PROPERTY(int x READ getX WRITE setX NOTIFY xChanged)

    // la coordonnée Y
    // READ getY : fonction qui retourne la valeur
    // WRITE setY : fonction qui modifie la valeur
    // NOTIFY yChanged : signal émis quand la valeur change
    Q_PROPERTY(int y READ getY WRITE setY NOTIFY yChanged)

    // couleur du pixel
    // READ getColor : fonction qui retourne la valeur
    // WRITE setColor : fonction qui modifie la valeur
    // NOTIFY colorChanged : signal émis quand la valeur change
    Q_PROPERTY(QString color READ getColor WRITE setColor NOTIFY colorChanged)

    // opacité du pixel (canal alpha)
    // READ getAlpha : retourne la valeur
    // WRITE setAlpha : modifie la valeur
    // NOTIFY alphaChanged : signal émis quand la valeur change
    Q_PROPERTY(int alpha READ getAlpha WRITE setAlpha NOTIFY alphaChanged)

private:
    // Variable qui stocke la position X du pixel
    int m_x;

    // Variable qui stocke la position Y du pixel
    int m_y;

    // Variable qui stocke la couleur du pixel
    QString m_color;

    // opacité du pixel (0 = transparent, 255 = opaque)
    int m_alpha;

public:
    // Constructeur par défaut
    explicit Pixel(QObject *parent = nullptr);

    // Constructeur avec paramètres
    Pixel(int x, int y, QString color,int alpha, QObject *parent = nullptr);

    // Getter pour récupérer la valeur de X
    int getX() const;

    // Getter pour récupérer la valeur de Y
    int getY() const;

    // Getter pour récupérer la couleur
    QString getColor() const;

    // Getter pour récupérer alpha
    int getAlpha() const;


    // Setter pour modifier la valeur de X
    void setX(int x);

    // Setter pour modifier la valeur de Y
    void setY(int y);

    // Setter pour modifier la couleur
    void setColor(QString color);

    // Setter pour modifier alpha
    void setAlpha(int alpha);

signals:
    // Signal émis lorsque la valeur de X change
    void xChanged();

    // Signal émis lorsque la valeur de Y change
    void yChanged();

    // Signal émis lorsque la couleur change
    void colorChanged();

    // Signal émis lorsque alpha change
    void alphaChanged();

};

#endif

