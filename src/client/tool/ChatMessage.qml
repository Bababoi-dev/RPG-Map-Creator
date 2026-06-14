/*
  Représente une bulle de message dans le chat.
  - Bulle à droite si c'est mon message, à gauche sinon
  - Messages APP (connexion/déconnexion) : ligne centrée discrète
*/

import QtQuick

Item {
    id: root

    // --- Propriétés publiques passées depuis le delegate de ChatBox ---
    property string message_tex:  ""
    property string username_tex: "Unknown"
    property string date_tex:     ""
    property string role_tex:     "Unknown"

    // Nom de l'utilisateur local, passé depuis ChatBox pour identifier "mon" message
    property string localUsername: ""

    // --- Calculé ---
    readonly property bool isMe:  username_tex === localUsername && role_tex !== "APP"
    readonly property bool isApp: role_tex === "APP"

    width: parent ? parent.width : 0
    implicitHeight: isApp
                    ? appLine.implicitHeight + 18          // ligne APP : espace vertical minimal
                    : bubbleItem.implicitHeight + 12       // bulle normale : marge haut/bas
    height: implicitHeight

    // --- Animation d'apparition en fondu ---
    opacity: 0
    Component.onCompleted: appearAnim.start()

    NumberAnimation {
        id: appearAnim
        target: root
        property: "opacity"
        from: 0; to: 1
        duration: 180
        easing.type: Easing.OutCubic
    }

    // 
    // CAS 1 : message APP (petite ligne italique grise centrée)
    // 
    Text {
        id: appLine
        visible: root.isApp
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.verticalCenter:   parent.verticalCenter
        text: "— " + root.message_tex + " —"
        color: Qt.rgba(1, 1, 1, 0.48)
        font.pixelSize: 11
        font.italic: true
        wrapMode: Text.WordWrap
        width: root.width * 0.85
        horizontalAlignment: Text.AlignHCenter
    }

    // 
    // CAS 2 : message normal (bulle alignée gauche ou droite)
    // 
    Item {
        id: bubbleItem
        visible: !root.isApp

        // Alignement : mes messages à droite, les autres à gauche
        anchors.left:        root.isMe ? undefined   : parent.left
        anchors.right:       root.isMe ? parent.right : undefined
        anchors.leftMargin:  10
        anchors.rightMargin: 14
        anchors.top:         parent.top
        anchors.topMargin:   6

        // Largeur calculée : s'adapte au contenu, plafonée à 80% du chat
        width:  Math.min(Math.max(innerCol.implicitWidth + 24, 150), root.width * 0.74)
        implicitHeight: innerCol.implicitHeight + 20
        height: implicitHeight

        // --- Fond de la bulle ---
        Rectangle {
            id: bubbleBg
            anchors.fill: parent
            radius: 12

            // Mon message : couleur accent du thème ; autres : panel mid
            color: root.isMe
                   ? Qt.lighter(chat.themeAccent, 1.08)
                   : Qt.lighter(chat.themePanelMid, 1.05)

            border.color: root.isMe
                          ? Qt.lighter(chat.themeAccent2, 1.1)
                          : Qt.lighter(chat.themeBorder, 1.1)
            border.width: 1

            // Ombre simulée — rectangle semi-transparent décalé en dessous
            Rectangle {
                anchors.fill:       parent
                anchors.topMargin:  3
                anchors.leftMargin: root.isMe ? -2 : 2
                radius:             parent.radius
                color:              Qt.rgba(0, 0, 0, 0.18)
                z:                  -1
            }
        }

        //  Contenu de la bulle 
        Column {
            id: innerCol
            anchors.left:    parent.left
            anchors.right:   parent.right
            anchors.top:     parent.top
            anchors.margins: 10
            spacing:         4

            // Ligne 1 : nom + badge de rôle
            Row {
                spacing: 6

                // Nom de l'utilisateur  blanc et gras
                Text {
                    text:           root.username_tex
                    color:          "#ffffff"
                    font.pixelSize: 12
                    font.bold:      true
                }

                // Badge rôle — coloré selon le rôle, discret
                Rectangle {
                    visible: root.role_tex !== "" && root.role_tex !== "Unknown"
                    height:  14
                    width:   roleLabel.implicitWidth + 8
                    radius:  4
                    anchors.verticalCenter: parent.verticalCenter

                    // Couleur de fond selon le rôle
                    color: {
                        switch (root.role_tex.toLowerCase()) {
                            case "owner":     return "#9d1d2a"
                            case "editor":    return "#1c7c38"
                            case "spectator": return "#2f5597"
                            default:          return Qt.darker(chat.themeAccent, 1.35)
                        }
                    }

                    Text {
                        id:             roleLabel
                        anchors.centerIn: parent
                        text:           root.role_tex
                        color:          "#ffffff"
                        font.pixelSize: 8
                        font.bold:      true
                    }
                }
            }

            // Ligne 2 : texte du message
            Text {
                text:           root.message_tex
                color:          "#ffffff"
                font.pixelSize: 13
                font.bold:      true
                wrapMode:       Text.WrapAnywhere
                width:          innerCol.width   // s'étire sur toute la largeur de la bulle
            }

            // Ligne 3 : heure  
            Text {
                text:           root.date_tex
                color:          Qt.rgba(1, 1, 1, 0.48)
                font.pixelSize: 8
                font.italic:    true
                anchors.right:  parent.right
            }
        }
    }
}
