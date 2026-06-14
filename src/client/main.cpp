#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <qqmlcontext.h>
#include "mn_menu_src/buttonfunction.hpp"
#include "mn_menu_src/socketholder.hpp"
#include "mn_menu_src/logbutton.hpp"
#include "tool/tool_logic.h"
#include "tool/pixel_tools.hpp"
#include "tool/imageProvider.h"
#include "tool/unified_tools.hpp"
#include "tool/objectImage.h"
#include "tool/chatbox.h"
#include "tool/AudioManager.h"



int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);

    qmlRegisterType<LogButton>("RPG_CREATOR", 1, 0, "LogButton"); //Le bouton de login
    qmlRegisterType<CanvasLogic>("RPG_CREATOR", 1, 0, "CanvasLogic"); //Le cadre du projet
    qmlRegisterType<ButtonFunction>("RPG_CREATOR", 1, 0, "ButtonFunction"); //le bouton de la liste de projets
    qmlRegisterType<SocketHolder>("RPG_CREATOR", 1, 0, "SocketHolder"); //le containeur du socket persistant
    qmlRegisterType<Pencil>("RPG_CREATOR", 1, 0, "Pencil"); //l'outil de dessin
    qmlRegisterType<Eraser>("RPG_CREATOR", 1, 0, "Eraser"); //l'outil de gomme
    qmlRegisterUncreatableType<ToolEnums>("RPG_CREATOR", 1, 0, "ToolEnums","Enum container only");
    qmlRegisterType<UnifiedBrush>("RPG_CREATOR", 1, 0, "UnifiedBrush");
    qmlRegisterType<UnifiedEraser>("RPG_CREATOR", 1, 0, "UnifiedEraser");
    qmlRegisterType<SelectionTool>("RPG_CREATOR", 1, 0, "SelectionTool");
    qmlRegisterType<AutoFillTool>("RPG_CREATOR", 1, 0, "AutoFillTool");
    qmlRegisterType<ObjectImage>("RPG_CREATOR", 1, 0, "ObjectImage");
    qmlRegisterType<ChatBoxHandler>("RPG_CREATOR", 1, 0, "ChatBoxHandler");

    QQmlApplicationEngine engine;

    ImageProvider* provider = new ImageProvider();
    engine.addImageProvider("imageObjectProvider", provider);
    engine.rootContext()->setContextProperty("imageObjectProvider", provider);

    QObject::connect(
        &engine,
        &QQmlApplicationEngine::objectCreationFailed,
        &app,
        []() { QCoreApplication::exit(-1); },
        Qt::QueuedConnection);

    engine.load(QUrl(QStringLiteral("qrc:/RPG_CREATOR/mn_menu_src/Main.qml")));

    // Crée et expose l'AudioManager à QML, puis démarre la musique
    AudioManager* audioManager = new AudioManager(&app);
    engine.rootContext()->setContextProperty("audioManager", audioManager);
    audioManager->startMusic();

    return app.exec();
}
