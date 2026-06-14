#ifndef BUTTONFUNCTION_H
#define BUTTONFUNCTION_H
#include <QObject>
#include "network_src/Client.hpp"
#include "network_src/Message.hpp"
#include "buttonfunction_constants.hpp"

class ButtonFunction : public QObject
{
    Q_OBJECT

    Q_PROPERTY(QString local_user_name READ get_local_user_name WRITE set_local_user_name NOTIFY local_user_nameChanged) //pour facilité d'accès
    Q_PROPERTY(QVector<QString> projectVector READ get_projectVector NOTIFY projectVectorChanged)
    Q_PROPERTY(QVariantList projectIds READ get_projectIds NOTIFY projectIdsChanged)
    Q_PROPERTY(QVariantList projectRoles READ get_projectRoles NOTIFY projectRolesChanged)
    Q_PROPERTY(int projectWidth READ get_projectWidth NOTIFY projectWidthChanged)
    Q_PROPERTY(int projectHeight READ get_projectHeight NOTIFY projectHeightChanged)
    Q_PROPERTY(int projectScale READ get_projectScale NOTIFY projectScaleChanged)
    Q_PROPERTY(int requestCounter READ get_requestCounter WRITE set_requestCounter NOTIFY requestCounterChanged)
    Q_PROPERTY(bool canEditProject READ get_canEditProject NOTIFY canEditProjectChanged)
    Q_PROPERTY(QString currentProjectRole READ get_currentProjectRole NOTIFY currentProjectRoleChanged)
    Q_PROPERTY(QVariantList projectUsers READ get_projectUsers NOTIFY projectUsersChanged)
    Q_PROPERTY(QVariantMap openedLayers READ get_openedLayers NOTIFY openedLayersChanged)
    Q_PROPERTY(QVariantList openedLayersOrder READ get_openedLayersOrder NOTIFY openedLayersOrderChanged)
    Q_PROPERTY(QVariantMap openedSprites READ get_openedSprites NOTIFY openedSpritesChanged)
    Q_PROPERTY(ClientSocket* sock READ get_socket WRITE set_socket NOTIFY socketChanged)

private:
    ClientSocket* sock = nullptr;
    bool socketConnectionsSetup = false;

    QVector<QString> projectVector;
    QVariantList projectIds;
    QVariantList projectRoles;
    QVariantList projectUsers;

    QVariantMap openedLayers;
    QVariantList openedLayersOrder;

    int requestCounter = 0;

    int projectWidth = 800;
    int projectHeight = 600;
    int projectScale = 10;
    bool canEditProject = true;
    QString currentProjectRole = "owner";
    QString local_user_name = "user";

    int projectId = -1;
    int layerId = -1;
    QVariantMap openedSprites;

    void parseProjectMeta(const nlohmann::json& data);
    void parseOpenedLayers(const nlohmann::json& data);
    void parseOpenedSprites(const nlohmann::json& data);
    QVariantList parseLayerPixels(const nlohmann::json& layerData);
    QVariantList parseLayerObjects(const nlohmann::json& layerData);



public:
    explicit ButtonFunction(QObject *parent = nullptr);

    Q_INVOKABLE ClientSocket* get_socket();
    void set_socket(ClientSocket*);
    void setupSocketConnections();
    int jsonValueToInt(const nlohmann::json& value, int fallback = -1);

    Q_INVOKABLE QString get_local_user_name(void);
    Q_INVOKABLE void set_local_user_name(QString);

    QVector<QString> get_projectVector();
    QVariantList get_projectIds();
    QVariantList get_projectRoles();

    int get_projectWidth();
    int get_projectHeight();
    int get_projectScale();
    bool get_canEditProject() const;
    Q_INVOKABLE QString get_currentProjectRole() const;

    QVariantList get_projectUsers();

    QVariantMap get_openedLayers() const;
    QVariantList get_openedLayersOrder() const;
    QVariantMap get_openedSprites() const;

    Q_INVOKABLE int get_requestCounter(void);
    Q_INVOKABLE void set_requestCounter(int); //utilisés par d'autres objets pour éviter des requêtes de même ID

    Q_INVOKABLE int get_projectId();
    Q_INVOKABLE void set_projectId(int);

    Q_INVOKABLE int get_layerId();
    Q_INVOKABLE void set_layerId(int);


    Q_INVOKABLE void askForProjects();
    Q_INVOKABLE void createProject(QString name, QString owner, int width, int height, int scale);
    Q_INVOKABLE void deleteProject(int projectId);
    Q_INVOKABLE bool openProject(int projectId);
    Q_INVOKABLE int joinProject(QString code);
    Q_INVOKABLE void renameProject(int projectId, QString newName);
    Q_INVOKABLE QVariantList manageProject(int projectId);
    Q_INVOKABLE void set_role(int projectId, QString idTarget, QString role);
    Q_INVOKABLE QString shareProject(int projectId);
    Q_INVOKABLE void quitProject(int projectId);
    Q_INVOKABLE int duplicateProject(int projectId, QString newName);
    Q_INVOKABLE int importProject(const QString& projectData);
    Q_INVOKABLE void exportProject(int projectId, const QString& filePath);
    Q_INVOKABLE bool exportProjectAsImage(int projectId, QString filePath);





    Q_INVOKABLE int createLayer(QString name, bool type); //type 1: couche pixel, type 0: couche objet
    Q_INVOKABLE void deleteLayer(int idLayer);


    Q_INVOKABLE void drawPixelsBatch(int idLayer, const QVariantList& pixels, const QString& color, int alpha);
    Q_INVOKABLE void erasePixelsBatch(int idLayer, const QVariantList& pixels);
    Q_INVOKABLE void renameLayer(int layerId, const QString& newName);
    Q_INVOKABLE void setLayerVisibility(int layerId, bool visible);
    Q_INVOKABLE void setLayerLocked(int layerId, bool locked);
    Q_INVOKABLE void moveLayer(int layerId, QString direction);
    Q_INVOKABLE void setLayerOffset(int layerId, int offsetX, int offsetY);
    Q_INVOKABLE void broadcastSprite(const QString& filePath);
    Q_INVOKABLE void broadcastObjectAdd(int layerId, int spriteIndex, int x, int y, qreal scale, qreal rotation);
    Q_INVOKABLE void broadcastObjectDelete(int layerId, const QVariantList& objectIds);
    Q_INVOKABLE void broadcastObjectMove(int layerId, const QVariantList& objectStates);
    Q_INVOKABLE void broadcastObjectPaste(int layerId, const QVariantList& objectsData);
    Q_INVOKABLE void broadcastObjectRotate(int layerId, const QVariantList& objectStates);
    Q_INVOKABLE void broadcastObjectResize(int layerId, const QVariantList& objectStates);

signals:
    void local_user_nameChanged(void);
    void projectVectorChanged();
    void projectIdsChanged();
    void projectRolesChanged();
    void projectWidthChanged();
    void projectHeightChanged();
    void projectScaleChanged();
    void canEditProjectChanged();
    void currentProjectRoleChanged();
    void projectUsersChanged();
    void openedLayersChanged();
    void openedLayersOrderChanged();
    void socketChanged();
    void requestCounterChanged(void);
    void openedSpritesChanged();
    void spriteImportError(QString message);

    void remotePixelsDrawBatch(int layerId, QVariantList pixels);
    void remotePixelsEraseBatch(int layerId, QVariantList pixels);
    void remoteLayerCreate(int layerId, QString name, QString type);
    void remoteLayerDelete(int layerId);
    void remoteLayerRename(int layerId, QString newName);
    void remoteLayerVisibility(int layerId, bool visible);
    void remoteLayerLocked(int layerId, bool locked);
    void remoteLayerMove(int layerId, QString direction);
    void remoteLayerOffset(int layerId, int offsetX, int offsetY);
    void remoteSpriteImport(int spriteIndex, QString imageBase64, QString fileName);
    void remoteObjectAdd(int layerId, int objectId, int spriteIndex, int x, int y, qreal scale, qreal rotation);
    void remoteObjectDelete(int layerId, QVariantList objectIds);
    void remoteObjectMove(int layerId, QVariantList objects);
    void remoteObjectPaste(int layerId, QVariantList objects);
    void remoteObjectRotate(int layerId, QVariantList objects);
    void remoteObjectResize(int layerId, QVariantList objects);
};

#endif // BUTTONFUNCTION_H
