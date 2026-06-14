#include "pixel.h"

// Constructeur par défaut de la classe Pixel
// parent : permet la gestion automatique de la mémoire via QObject
// m_x(0), m_y(0) : initialise les coordonnées à 0
// m_color("white") : initialise la couleur par défaut à blanc
Pixel::Pixel(QObject *parent): QObject(parent), m_x(0), m_y(0), m_color("#000000"), m_alpha(255){}

// Constructeur avec paramètres
// Permet d'initialiser directement les coordonnées et la couleur
Pixel::Pixel(int x, int y, QString color, int alpha, QObject *parent)
    : QObject(parent), m_x(x), m_y(y), m_color(color), m_alpha(alpha)
{}

// Getter qui retourne la valeur de la coordonnée X
int Pixel::getX() const { return m_x; }

// Getter qui retourne la valeur de la coordonnée Y
int Pixel::getY() const { return m_y; }

// Getter qui retourne la couleur du pixel
QString Pixel::getColor() const { return m_color; }

// Getter qui retourne alpha
int Pixel::getAlpha() const {return m_alpha;}

// Setter qui modifie la coordonnée X
void Pixel::setX(int x){
    // Si la nouvelle valeur est identique à l'ancienne, on ne fait rien
    if (m_x == x) return;

    // Mise à jour de la valeur
    m_x = x;

    // Émission du signal pour notifier un changement
    emit xChanged();
}

// Setter qui modifie la coordonnée Y
void Pixel::setY(int y)
{
    // Si la nouvelle valeur est identique, on ne fait rien
    if (m_y == y) return;

    // Mise à jour de la valeur
    m_y = y;

    // Émission du signal pour notifier le changement
    emit yChanged();
}

// Setter qui modifie la couleur du pixel
void Pixel::setColor(QString color)
{
    // Si la nouvelle couleur est identique, on ne fait rien
    if (m_color == color) return;

    // Mise à jour de la couleur
    m_color = color;

    // Émission du signal pour notifier le changement
    emit colorChanged();
}

// Setter qui modifie alpha
void Pixel::setAlpha(int alpha) {

    if (alpha < 0) alpha = 0;
    if (alpha > 255) alpha = 255;

    if (m_alpha == alpha) return;

    m_alpha = alpha;
    emit alphaChanged();
}
