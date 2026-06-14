
#include "pixelLayer.h"

// Constructeur de la classe Layer
// parent : permet la gestion automatique de la mémoire via QObject
// m_visible(true) : initialise le layer comme visible par défaut

PixelLayer::PixelLayer(QObject *parent): QObject(parent), m_visible(true), is_active(false), m_name("Layer"){}
void PixelLayer::set_active(bool newActive){this->is_active = newActive;};
bool PixelLayer::get_active(void){return this->is_active;};

quint64 PixelLayer::pixelKey(int x, int y) {
    return (quint64(static_cast<quint32>(x)) << 32) | quint32(y);
}

QString PixelLayer::getName() const { return m_name; }

void PixelLayer::setName(const QString& name) {
    if (m_name == name) return;
    m_name = name;
    emit nameChanged();
}

int PixelLayer::getIdLayer() const {
    return m_id_layer;
}

void PixelLayer::setIdLayer(int id) {
    m_id_layer = id;
}


// Fonction qui ajoute un pixel au layer
// x : position horizontale
// y : position verticale
// color : couleur du pixel
// alpha : opacité
void PixelLayer::addPixel(int x, int y, QString color, int m_alpha){
    Pixel* existing = getPixelAt(x, y);
    if (existing != nullptr) {
        existing->setColor(color);
        existing->setAlpha(m_alpha);
        return;
    }
    Pixel* pixel = new Pixel(x, y, color, m_alpha, this);
    m_pixels.append(pixel);
    m_pixelIndex.insert(pixelKey(x, y), pixel);
}

// Fonction qui supprime un pixel selon ses coordonnées
void PixelLayer::removePixel(int x, int y){
    // Parcours de tous les pixels du layer
    for (int i = 0; i < m_pixels.size(); ++i){
        // Vérifie si les coordonnées correspondent
        if (m_pixels[i]->getX() == x && m_pixels[i]->getY() == y)
        {
            m_pixelIndex.remove(pixelKey(x, y));
            // Libère la mémoire du pixel trouvé
            delete m_pixels[i];

            // Supprime le pointeur du QVector
            m_pixels.remove(i);

            // Quitte la fonction après suppression
            return;
        }
    }
}

// Fonction qui supprime tous les pixels du layer
void PixelLayer::clearLayer(){
    // Supprime tous les objets pointés dans le QVector
    qDeleteAll(m_pixels);

    m_pixels.clear();
    m_pixelIndex.clear();
}

// Fonction qui retourne la liste des pixels du layer
QVector<Pixel*> PixelLayer::getPixels() const{
    return this->m_pixels;
}

// Getter qui retourne l'état de visibilité du layer
bool PixelLayer::isVisible() const{
    return m_visible;
}

// Setter qui modifie l'état de visibilité
void PixelLayer::setVisible(bool visible){
    // Si la valeur est identique, on ne fait rien
    if (m_visible == visible) return;

    // Mise à jour de la valeur
    m_visible = visible;

    // Émission du signal pour notifier QML ou d'autres objets
    emit visibilityChanged();
}

// Fonction qui retourne un pixel selon ses coordonnées
// x : position horizontale
// y : position verticale
// Retourne un pointeur vers le pixel trouvé, ou nullptr si inexistant
Pixel* PixelLayer::getPixelAt(int x, int y) const{
    return m_pixelIndex.value(pixelKey(x, y), nullptr);
}

bool PixelLayer::isLocked() const { return m_locked; }

void PixelLayer::setLocked(bool locked) {
    if (m_locked == locked) return;
    m_locked = locked;
    emit lockedChanged();
}

int PixelLayer::getOffsetX() const { return m_offsetX; }
int PixelLayer::getOffsetY() const { return m_offsetY; }

void PixelLayer::setOffsetX(int x) {
    if (m_offsetX == x) return;
    m_offsetX = x;
    emit offsetChanged();
}

void PixelLayer::setOffsetY(int y) {
    if (m_offsetY == y) return;
    m_offsetY = y;
    emit offsetChanged();
}
