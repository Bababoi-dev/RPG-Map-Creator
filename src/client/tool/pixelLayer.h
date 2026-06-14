
#ifndef PIXELLAYER_H
#define PIXELLAYER_H

#include <QObject>

#include <QVector>
#include <QHash>

#include "pixel.h"

class PixelLayer : public QObject{

    Q_OBJECT
    // visible : nom de la propriété
    // READ isVisible : fonction qui retourne la valeur
    // WRITE setVisible : fonction qui modifie la valeur
    // NOTIFY visibilityChanged : signal émis lorsque la valeur change
    Q_PROPERTY(bool visible READ isVisible WRITE setVisible NOTIFY visibilityChanged)

private:
    // Conteneur dynamique qui stocke des pointeurs vers des objets Pixel
    QVector<Pixel*> m_pixels;
    QHash<quint64, Pixel*> m_pixelIndex;

    // Variable qui indique si le layer est visible ou non
    bool m_visible;
    QString m_name;
    bool is_active=false; //une seule instance de Layer a is_active = true
    bool m_locked = false;   // verrouillage
    int m_offsetX = 0;       // décalage X
    int m_offsetY = 0;       // décalage Y
    int m_id_layer = -1;    // id layer
    int m_alpha = 255;

    static quint64 pixelKey(int x, int y);

public:
    // Constructeur explicite de la classe Layer
    explicit PixelLayer(QObject *parent = nullptr);

    Q_INVOKABLE void set_active(bool);

    Q_INVOKABLE bool get_active(void);

    QString getName() const;
    void setName(const QString& name);

    // Fonction pour ajouter un pixel
    // x et y : position du pixel
    // color : couleur du pixel
    Q_INVOKABLE void addPixel(int x, int y, QString color, int m_alpha);


    // Fonction pour supprimer un pixel
    // x et y : position du pixel à supprimer
    Q_INVOKABLE void removePixel(int x, int y);

    // Fonction  pour supprimer tous les pixels du layer
    Q_INVOKABLE void clearLayer();

    // Fonction qui retourne la liste des pixels du layer
    QVector<Pixel*> getPixels() const;

    // Fonction qui retourne l'état de visibilité du layer
    bool isVisible() const;

    // Fonction qui permet de modifier l'état de visibilité du layer
    void setVisible(bool visible);

    // Fonction qui retourne un pixel selon ses coordonnées
    // Retourne nullptr si aucun pixel n'est trouvé
    Q_INVOKABLE Pixel* getPixelAt(int x, int y) const;

    // Verrouillage
    bool isLocked() const;
    void setLocked(bool locked);

    // Décalage
    int getOffsetX() const;
    int getOffsetY() const;
    void setOffsetX(int x);
    void setOffsetY(int y);

    // getter et setter pour le id du layer
    int getIdLayer() const;
    void setIdLayer(int id);


signals:
    // Signal émis lorsque la visibilité change
    void visibilityChanged();
    void nameChanged();

    void lockedChanged();
    void offsetChanged();
};


// Fin de la protection contre les inclusions multiples
#endif
