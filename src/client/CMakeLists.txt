cmake_minimum_required(VERSION 3.16)

project(RPG_CREATOR VERSION 0.1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Qt6 REQUIRED COMPONENTS Quick QuickDialogs2 Multimedia)

qt_standard_project_setup(REQUIRES 6.4)

qt_add_executable(RPG_CREATOR_app
    main.cpp
)


qt_add_qml_module(RPG_CREATOR_app
    VERSION 6.4
    URI RPG_CREATOR
    QML_FILES
        mn_menu_src/Main.qml
        SOURCES
        SOURCES
        QML_FILES mn_menu_src/project_list.qml
        QML_FILES mn_menu_src/loginpopup.qml
        SOURCES network_src/Message.cpp
        SOURCES network_src/Message.hpp
        SOURCES network_src/Client.hpp
        SOURCES network_src/json.hpp

        SOURCES network_src/Client.cpp
        QML_FILES tool/tool_main.qml
        SOURCES tool/tool_logic.cpp
        SOURCES tool/tool_logic.h
        SOURCES tool/pixel.h
        SOURCES tool/pixelLayer.h
        SOURCES tool/pixel.cpp
        SOURCES tool/pixelLayer.cpp
        SOURCES tool/pixel_tools.cpp
        SOURCES tool/pixel_tools.hpp
        QML_FILES tool/MiniMap.qml
        SOURCES mn_menu_src/canvas_network.cpp
        SOURCES tool/objectLayer.h
        SOURCES tool/objectLayer.cpp
        SOURCES tool/objectImage.h
        SOURCES tool/objectImage.cpp
        SOURCES tool/unified_tools.hpp
        SOURCES tool/unified_tools.cpp
        SOURCES tool/imageProvider.h
        SOURCES tool/imageProvider.cpp
        SOURCES tool/chatbox.h
        SOURCES tool/chatbox.cpp
        SOURCES tool/AudioManager.h
        SOURCES tool/AudioManager.cpp
        QML_FILES tool/ChatBox.qml
        QML_FILES tool/AutoFillPopup.qml
        QML_FILES tool/ChatMessage.qml
        QML_FILES tool/PaletteData.qml
        QML_FILES tool/PalettePopup.qml
        QML_FILES tool/TopToolbar.qml
        SOURCES tool/chat_message_structure.hpp
        SOURCES mn_menu_src/logbutton.hpp
        SOURCES mn_menu_src/logbutton.cpp
        SOURCES mn_menu_src/socketholder.hpp
        SOURCES mn_menu_src/socketholder.cpp
        SOURCES mn_menu_src/buttonfunction.hpp
        SOURCES mn_menu_src/buttonfunction.cpp
)

qt_add_resources(RPG_CREATOR_app "images"
    PREFIX "/"
    FILES
        ../../res/images/lobby_wallpaper_1920x1080.png
)

qt_add_resources(RPG_CREATOR_app "sounds"
    PREFIX "/sounds"
    BASE "../../res/sounds"
    FILES
        ../../res/sounds/chat_notification.mp3
        ../../res/sounds/canvas.mp3
)

# Qt for iOS sets MACOSX_BUNDLE_GUI_IDENTIFIER automatically since Qt 6.1.
# If you are developing for iOS or macOS you should consider setting an
# explicit, fixed bundle identifier manually though.
set_target_properties(RPG_CREATOR_app PROPERTIES
#    MACOSX_BUNDLE_GUI_IDENTIFIER com.example.RPG_CREATOR
    MACOSX_BUNDLE_BUNDLE_VERSION ${PROJECT_VERSION}
    MACOSX_BUNDLE_SHORT_VERSION_STRING ${PROJECT_VERSION_MAJOR}.${PROJECT_VERSION_MINOR}
    MACOSX_BUNDLE TRUE
    WIN32_EXECUTABLE TRUE
)

target_link_libraries(RPG_CREATOR_app
    PRIVATE Qt6::Quick
    PRIVATE Qt6::QuickDialogs2
    PRIVATE Qt6::Multimedia
)

#La structure de directoires pourrait changer, alors pour charger les sprites, on copie /res dans le directoire de l'executable
add_custom_command(
    TARGET RPG_CREATOR_app POST_BUILD #apreès le build
    COMMAND ${CMAKE_COMMAND} -E copy_directory
            "${CMAKE_SOURCE_DIR}/../../res" # -> / => group-1/res
            "$<TARGET_FILE_DIR:RPG_CREATOR_app>/res"
)

include(GNUInstallDirs)
install(TARGETS RPG_CREATOR_app
    BUNDLE DESTINATION .
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)
