
// Barre d'outils centrée en haut — contient le bouton palette
import QtQuick
import QtQuick.Controls

// Rectangle = bon type de base, supporte anchors contrairement à Popup
Rectangle {
    id: topToolbar

    // Signal émis quand l'utilisateur clique sur le bouton palette
    signal openPalette()

    // Couleurs du thème
    property color themeAccent: "#6E7AC5"
    property color themeDark:   "#1e2330"
    property color themeBorder: "#3a4055"

    height: 48
    radius: 12
    color: themeDark
    border.color: themeBorder
    border.width: 1

    Row {
        anchors.centerIn: parent
        spacing: 10

        // Bouton palette 🎨
        Rectangle {
            width: 38
            height: 38
            radius: 8
            color: paletteBtnMouse.containsMouse
                   ? Qt.lighter(topToolbar.themeAccent, 1.3)
                   : topToolbar.themeAccent
            border.color: Qt.lighter(topToolbar.themeAccent, 1.5)
            border.width: 1

            Behavior on color { ColorAnimation { duration: 150 } }

            Text {
                anchors.centerIn: parent
                text: "🎨"
                font.pixelSize: 18
            }

            MouseArea {
                id: paletteBtnMouse
                anchors.fill: parent
                hoverEnabled: true
                // Émet le signal vers tool_main pour ouvrir le popup
                onClicked: topToolbar.openPalette()
            }
        }

        // Bouton musique 🔊/🔇
        Rectangle {
            width: 38
            height: 38
            radius: 8
            color: musicBtnMouse.containsMouse
                   ? Qt.lighter(topToolbar.themeAccent, 1.3)
                   : topToolbar.themeAccent
            border.color: Qt.lighter(topToolbar.themeAccent, 1.5)
            border.width: 1

            Behavior on color { ColorAnimation { duration: 150 } }

            Text {
                anchors.centerIn: parent
                // Icône change en temps réel selon l'état
                text: audioManager.playing ? "🔊" : "🔇"
                font.pixelSize: 18
            }

            MouseArea {
                id: musicBtnMouse
                anchors.fill: parent
                hoverEnabled: true
                onClicked: audioManager.toggleMusic()
            }
        }
    }
}
