// PalettePopup.qml
// Popup sélection palette — Repeater sur liste locale, preview + confirmation
import QtQuick
import QtQuick.Controls

Popup {
    id: palettePopup

    // Signal émis à la confirmation — reçu par tool_main pour appliquer le thème
    signal paletteApplied(var palette)

    // Palette actuellement active, passée depuis tool_main
    property var currentPalette: ({
        id: "lavender", name: "Lavender", mainColor: "#6E7AC5",
        colors: ["#6E7AC5", "#9DAEE0", "#272d3f", "#1e2330", "#3a4055"]
    })

    // Palette en preview (change au clic, appliquée seulement au "Appliquer")
    property var previewPalette: currentPalette

    // Liste locale hardcodée — évite le problème model QML avec array JS
    property var allPalettes: [
        { id: "lavender",    name: "Lavender",          mainColor: "#6E7AC5",
          colors: ["#6E7AC5","#9DAEE0","#272d3f","#1e2330","#3a4055"] },
        { id: "apple_tree",  name: "Apple Tree",         mainColor: "#94B16F",
          colors: ["#94B16F","#B3D07E","#BEDA9D","#E4F1D7","#644A3B"] },
        { id: "wasabi_cream",name: "Wasabi Cream",       mainColor: "#C0D47F",
          colors: ["#C0D47F","#D8ECB9","#FBF6D9","#644A3B"] },
        { id: "blossom",     name: "Blossom",            mainColor: "#C6ACA5",
          colors: ["#EFEBE8","#E7D4D2","#C6ACA5","#956467"] },
        { id: "autumn_sea",  name: "Autumn Sea",         mainColor: "#387C85",
          colors: ["#387C85","#4792A9","#9CBAC2","#854D3E","#B5876D"] },
        { id: "dark_red",    name: "Dark Red",           mainColor: "#B51A2B",
          colors: ["#1A152F","#242F49","#384358","#FFA586","#B51A2B","#341A2B"] },
        { id: "vanilla",     name: "Vanilla Ice Cream",  mainColor: "#D4C4B0",
          colors: ["#E4DDCD","#D4C4B0","#C3A27C","#A98862"] }
    ]

    // Remet le preview à la palette active à chaque ouverture
    onAboutToShow: {
        previewPalette = currentPalette
    }

    anchors.centerIn: Overlay.overlay
    modal: true
    closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutside
    width: 760
    height: 340
    padding: 0

    // Fond du popup — couleur la plus foncée du preview
    background: Rectangle {
        color: palettePopup.previewPalette && palettePopup.previewPalette.colors
               ? Qt.darker(palettePopup.previewPalette.colors[palettePopup.previewPalette.colors.length - 1], 1.3)
               : "#1e2330"
        radius: 18
        border.color: palettePopup.previewPalette && palettePopup.previewPalette.colors
                      ? palettePopup.previewPalette.colors[0]
                      : "#6E7AC5"
        border.width: 2
        Behavior on color      { ColorAnimation { duration: 200 } }
        Behavior on border.color { ColorAnimation { duration: 200 } }
    }

    Column {
        anchors.fill: parent
        anchors.margins: 16
        spacing: 12

        // Titre
        Text {
            text: "Choisir une palette"
            color: "white"
            font.bold: true
            font.pixelSize: 15
            anchors.horizontalCenter: parent.horizontalCenter
        }

        // Zone scrollable horizontale
        Flickable {
            id: palFlickable
            width: parent.width
            height: 230
            // Largeur totale : 7 cartes * 150px + 6 espaces * 10px
            contentWidth: 7 * 150 + 6 * 10
            contentHeight: height
            clip: true
            flickableDirection: Flickable.HorizontalFlick
            boundsBehavior: Flickable.StopAtBounds
            ScrollBar.horizontal: ScrollBar { policy: ScrollBar.AsNeeded }

            Row {
                spacing: 10
                height: parent.height

                // Repeater sur la liste locale — fiable car count est connu
                Repeater {
                    id: palRepeater
                    model: palettePopup.allPalettes.length

                    delegate: Rectangle {
                        id: card

                        // Récupère la palette de cet index
                        property var pal: palettePopup.allPalettes[index]

                        // Vrai si cette carte est celle en preview
                        property bool isSelected: palettePopup.previewPalette
                                                  && pal
                                                  && palettePopup.previewPalette.id === pal.id

                        width: 150
                        height: 210
                        radius: 12
                        clip: true
                        border.color: isSelected ? "white" : Qt.rgba(1,1,1,0.2)
                        border.width: isSelected ? 2 : 1

                        // Légère mise en avant si sélectionnée
                        scale: isSelected ? 1.03 : 1.0
                        Behavior on scale { NumberAnimation { duration: 120 } }

                        // ── Blocs de couleur empilés verticalement ──
                        // Chaque couleur occupe une fraction égale de la hauteur
                        Column {
                            anchors.fill: parent
                            spacing: 0

                            Repeater {
                                // On itère sur le nombre de couleurs de cette palette
                                model: card.pal ? card.pal.colors.length : 0

                                Rectangle {
                                    width: card.width
                                    // Hauteur = (total - bandeau nom) / nombre de couleurs
                                    height: (card.height - 38) / (card.pal ? card.pal.colors.length : 1)
                                    color: card.pal ? card.pal.colors[index] : "transparent"
                                    // Coins ronds seulement sur le premier bloc
                                    radius: index === 0 ? 12 : 0

                                    // Patch anti-gap : couvre l'arrondi du premier bloc
                                    Rectangle {
                                        visible: index === 0
                                        anchors.bottom: parent.bottom
                                        width: parent.width
                                        height: 12
                                        color: parent.color
                                    }
                                }
                            }
                        }

                        // ── Bandeau nom en bas ──
                        Rectangle {
                            anchors.bottom: parent.bottom
                            anchors.left:   parent.left
                            anchors.right:  parent.right
                            height: 38
                            color: Qt.rgba(0, 0, 0, isSelected ? 0.6 : 0.45)

                            // Point coloré = couleur principale de la palette
                            Rectangle {
                                id: dot
                                width: 10; height: 10; radius: 5
                                color: card.pal ? card.pal.mainColor : "white"
                                anchors.verticalCenter: parent.verticalCenter
                                anchors.left: parent.left
                                anchors.leftMargin: 8
                                border.color: Qt.rgba(1,1,1,0.4)
                                border.width: 1
                            }

                            // Nom de la palette
                            Text {
                                anchors.verticalCenter: parent.verticalCenter
                                anchors.left: dot.right
                                anchors.leftMargin: 6
                                anchors.right: parent.right
                                anchors.rightMargin: 6
                                text: card.pal ? card.pal.name : ""
                                color: "white"
                                font.pixelSize: 11
                                font.bold: isSelected
                                elide: Text.ElideRight
                            }
                        }

                        // ── Check en haut à droite si sélectionnée ──
                        Rectangle {
                            visible: isSelected
                            anchors.top: parent.top
                            anchors.right: parent.right
                            anchors.margins: 6
                            width: 20; height: 20; radius: 10
                            color: Qt.rgba(1,1,1,0.3)
                            Text {
                                anchors.centerIn: parent
                                text: "✓"; color: "white"
                                font.pixelSize: 11; font.bold: true
                            }
                        }

                        MouseArea {
                            anchors.fill: parent
                            hoverEnabled: true
                            // Clic = preview immédiat de la palette
                            onClicked: {
                                if (card.pal) {
                                    // Force la réassignation pour que QML détecte le changement
                                    palettePopup.previewPalette = null
                                    palettePopup.previewPalette = card.pal
                                }
                            }
                        }
                    }
                }
            }
        }

        // ── Bouton Appliquer ──
        Rectangle {
            width: 160; height: 36; radius: 10
            anchors.horizontalCenter: parent.horizontalCenter
            color: palettePopup.previewPalette && palettePopup.previewPalette.colors
                   ? Qt.lighter(palettePopup.previewPalette.colors[0], 1.2)
                   : "#6E7AC5"
            border.color: Qt.rgba(1,1,1,0.7)
            border.width: 1
            Behavior on color { ColorAnimation { duration: 200 } }

            Text {
                anchors.centerIn: parent
                text: "✓  Appliquer"
                color: "white"; font.pixelSize: 13; font.bold: true
            }

            MouseArea {
                anchors.fill: parent
                onClicked: {
                    // Envoie la palette confirmée vers tool_main
                    palettePopup.paletteApplied(palettePopup.previewPalette)
                    palettePopup.close()
                }
            }
        }
    }
}
