/*
  Ce fichier est instancié sur l'ouverture et la création de la fênetre de dessin et représente le Chat
*/

import QtQuick
import QtQuick.Controls
import RPG_CREATOR 1.0
import QtMultimedia

Rectangle{
    id: chat
    width: Math.max(250, Math.min(300, tool.width * 0.22)) // petit calcul de la largeur du chat
    height: Math.max(360, Math.min(430, tool.height * 0.56)) // petit calcul de la hauteur du chat
    radius: 8 // arrondir les bords
    color: themePanelDark
    border.color: themeBorder
    border.width: 1
    clip: true
    z: 100 // apparaitre au dessus des autres éléments

    property var socket: ref.get_socket() //servira pour un signal de messages nouveau du chat
    property bool loaded_messages: false //sert pour ne pas émettre des notifications sonores lorsque des messages anciens sont chargés

    // Couleurs du thème lues depuis tool — utilisées par les bulles ChatMessage via chat.
    property color themeAccent:   tool.themeAccent
    property color themeAccent2:  tool.themeAccent2
    property color themePanelDark: tool.themePanelDark
    property color themePanelMid: tool.themePanelMid
    property color themeBorder:   tool.themeBorder

    function sendCurrentMessage() {
        var trimmed = chat_field.text.trim()
        if (trimmed.length === 0)
            return

        messageList.createMessage(message_handler.create_message(ref.get_local_user_name(), ref.get_currentProjectRole(), message_handler.qget_current_time(), trimmed, 0))
        message_handler.share_message(ref.get_socket(), trimmed, ref.get_local_user_name(), ref.get_currentProjectRole(), ref.get_projectId(), ref.get_requestCounter())
        chat_field.text = ""
        chat_field.forceActiveFocus()
    }

    MediaPlayer {
       id: notification_handler
       source: "qrc:/sounds/chat_notification.mp3"
       audioOutput: AudioOutput { volume: 1.0 }
    }

    ChatBoxHandler {
        id: message_handler

        function get_and_display_distant_messages(){
            //Cherche les messages distants et les mets sur le chat (visiblement)
            var received_messages = message_handler.receive_messages(ref.get_socket(), ref.get_projectId(), ref.get_requestCounter()) //recevoir les messages distants
            ref.set_requestCounter(ref.get_requestCounter() + 1) //metter à jour le compteur de ID
            for (let msg of received_messages) { //un loop style JavaScript, car QML traduit les vecteurs en array de type JavaScript, msg est de type ChatMessageObject
                if(chat.loaded_messages){notification_handler.play();};
                messageList.createMessage(msg); //afficher visuellement chaque message
            }
        }

        Component.onCompleted: { //recevoir les messages du server sur startup
            message_handler.get_and_display_distant_messages();
            chat.loaded_messages = true;

            //création du message "user connected"
            messageList.createMessage(message_handler.create_message("Application", "APP", message_handler.qget_current_time(), "User joined: " + ref.get_local_user_name(), 0))

            //sauvegarde sur la DB du message de connexion
            message_handler.share_message(ref.get_socket(), "User joined: " + ref.get_local_user_name(), "Application", "APP", ref.get_projectId(), ref.get_requestCounter());
        }
    }

    Rectangle {
        id: chatHeader
        anchors.top: parent.top
        anchors.left: parent.left
        anchors.right: parent.right
        height: 38
        color: Qt.lighter(themePanelDark, 1.18)

        Row {
            anchors.left: parent.left
            anchors.verticalCenter: parent.verticalCenter
            anchors.leftMargin: 14
            spacing: 9

            Rectangle {
                width: 8
                height: 8
                radius: 4
                color: themeAccent
                anchors.verticalCenter: parent.verticalCenter
            }

            Text {
                text: "Chat du projet"
                color: themeAccent2
                font.pixelSize: 13
                font.bold: true
                anchors.verticalCenter: parent.verticalCenter
            }
        }
    }

    ListView{
        id: messageList
        // anchors: s'attacher au rectangle de fond, mais au dessus de l'entrée du texte
        anchors.top: chatHeader.bottom
        anchors.left: chat.left
        anchors.right: chat.right
        anchors.bottom: composer.top
        anchors.margins: 8
        anchors.bottomMargin: 6
        clip: true
        spacing: 4
        property int message_y: messageList.x //garde en mémoire la position du dernier message du chat

        function scroll_to_bottom(){
            if (chatModel.count > 0)
                messageList.positionViewAtIndex(chatModel.count - 1, ListView.End)
        }

        function createMessage(message){

            var msg = { //conversion de Q_GADGET en objet JS pure
                message_tex: String(message.text),
                username_tex: String(message.username),
                date_tex: String(message.date),
                role_tex: String(message.role),
                localUsername: ref.get_local_user_name()   // pour identifier "mon" message côté bulle
            }

            chatModel.append(msg) //ajouter le message au chat
            messageList.scroll_to_bottom()
        }

        ListModel {
            id: chatModel
        }

        model: chatModel

        delegate: ChatMessage {
            width: messageList.width
            message_tex: model.message_tex
            username_tex:  model.username_tex
            date_tex:      model.date_tex
            role_tex:      model.role_tex
            localUsername: model.localUsername   // transmis à chaque bulle pour l'alignement
        }

        onWidthChanged: { //si la taille de la fênetre est réajustée, il faut aller tout en bas du chat
            messageList.scroll_to_bottom()
        }

        onHeightChanged: { //si la taille de la fênetre est réajustée, il faut aller tout en bas du chat
            messageList.scroll_to_bottom()
        }

        ScrollBar.vertical: ScrollBar {
            policy: ScrollBar.AsNeeded
            width: 10
            contentItem: Rectangle {
                implicitWidth: 6
                radius: 3
                color: Qt.rgba(1, 1, 1, 0.55)
            }
            background: Rectangle {
                radius: 3
                color: Qt.rgba(0, 0, 0, 0.18)
            }
        }
    }

    Rectangle {
        id: composer
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: chat.bottom
        height: 56
        color: Qt.darker(themePanelDark, 1.08)
        z: 5

        Row {
            anchors.fill: parent
            anchors.margins: 10
            spacing: 8

            TextField{
                id: chat_field
                width: parent.width - sendButton.width - parent.spacing
                height: parent.height
                color: "#f5f7ff"
                placeholderText: "Enter message..."
                placeholderTextColor: Qt.rgba(1, 1, 1, 0.45)
                font.pixelSize: 14
                selectByMouse: true
                verticalAlignment: TextInput.AlignVCenter

                background: Rectangle {
                    radius: 6
                    color: Qt.darker(chat.themePanelMid, 1.28)
                    border.color: chat_field.activeFocus ? chat.themeAccent : chat.themeBorder
                    border.width: 1
                }

                Keys.onPressed: function(event) {
                    if (event.key === Qt.Key_Enter || event.key === Qt.Key_Execute || event.key === Qt.Key_Return) {
                        chat.sendCurrentMessage()
                        event.accepted = true
                    }
                }
            }

            Button {
                id: sendButton
                width: 66
                height: parent.height
                text: "Send"
                enabled: chat_field.text.trim().length > 0

                contentItem: Text {
                    text: sendButton.text
                    color: sendButton.enabled ? "#ffffff" : Qt.rgba(1, 1, 1, 0.38)
                    font.pixelSize: 13
                    font.bold: true
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                }

                background: Rectangle {
                    radius: 7
                    color: sendButton.enabled
                           ? (sendButton.down ? Qt.darker(chat.themeAccent, 1.25) : chat.themeAccent)
                           : Qt.darker(chat.themePanelMid, 1.15)
                    border.color: sendButton.enabled ? chat.themeAccent2 : chat.themeBorder
                    border.width: 1
                }

                onClicked: chat.sendCurrentMessage()
            }
        }
     }

    Keys.onPressed: function(event){

        if((event.key === Qt.Key_Enter || event.key === Qt.Key_Execute || event.key === Qt.Key_Return) && chat_field.focus){ //enter keypad ou enter normal && doit être focus
            chat.sendCurrentMessage()
            event.accepted = true
        }
    }

    Connections{
        target: socket
        function onMessageReceived(command, data){
            if(command === "chat.give_message.broadcast" && data.id_project === ref.get_projectId()){
                //un nouveau message a été sauvegardé sur la DB, il faut l'ajouter au chat
                message_handler.get_and_display_distant_messages()
            }
        }
    }

    Connections{
        target: tool
        function onClosing(){
            //création du message "user disconnected"
            messageList.createMessage(message_handler.create_message("Application", "APP", message_handler.qget_current_time(), "User left: " + ref.get_local_user_name(), 0))

            //sauvegarde sur la DB du message de déconnexion
            message_handler.share_message(ref.get_socket(), "User left: " + ref.get_local_user_name(), "Application", "APP", ref.get_projectId(), ref.get_requestCounter());
        }

    }
}
