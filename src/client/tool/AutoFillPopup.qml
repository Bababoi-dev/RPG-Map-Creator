import QtQuick
import QtQuick.Controls
import RPG_CREATOR 1.0

// Popup de configuration du remplissage automatique
// Reçoit depuis tool_main : autoFillTool, canvasLogic, ref, tool (les propriétés nécessaires)
Popup {
    id: autoFillPopup
    modal: true
    width: 340
    padding: 0
    closePolicy: Popup.NoAutoClose

    // Offsets de déplacement — initialisés pour centrer le popup
    property real dragOffsetX: 0
    property real dragOffsetY: 0
    property color themeAccent: "#6E7AC5"
    property color themeAccent2: "#9DAEE0"
    property color themePanelDark: "#1e2330"
    property color themePanelMid: "#272d3f"
    property color themeBorder: "#3a4055"

    x: (Overlay.overlay ? (Overlay.overlay.width  - width)  / 2 : 0) + dragOffsetX
    y: (Overlay.overlay ? (Overlay.overlay.height - height) / 2 : 0) + dragOffsetY

    // Recentre à chaque ouverture
    onAboutToShow: { dragOffsetX = 0; dragOffsetY = 0 }

    // ---- Propriétés exposées depuis tool_main ----
    // Ces propriétés font le pont entre tool_main et ce fichier
    required property var autoFillToolRef    // référence à l'instance AutoFillTool
    required property var canvasLogicRef     // référence à canvasLogic
    required property var refObj             // référence à ref (ButtonFunction)
    required property var selectedSprites    // tool.selectedSpriteIndices
    required property var layerIdsRef        // tool.layerIds (binding)
    required property var layerListViewRef   // référence à layerListView

    // Signal émis vers tool_main pour mettre à jour layerIds et layersCountLocal
    signal layerApplied(var newLayerIds, int newLayerCount)

    // Signal pour demander un repaint du canvas
    signal requestRepaint()

    // ---- Paramètres internes du popup ----
    property int    seedVal:      42
    property int    spacingVal:   30
    property real   minScaleVal:  0.8
    property real   maxScaleVal:  1.2
    property real   minRotVal:    0.0
    property real   maxRotVal:    0.0

    background: Rectangle {
        color: autoFillPopup.themePanelDark
        radius: 14
        border.color: autoFillPopup.themeBorder
        border.width: 1
    }

    Column {
        width: parent.width
        spacing: 0

        // Titre (déplaçable)
        Rectangle {
            id: titleBar
            width: parent.width
            height: 44
            color: "transparent"
            radius: 14

            Text {
                anchors.centerIn: parent
                text: "✦ AutoFill"
                color: "white"
                font.pixelSize: 15
                font.bold: true
            }

            // Curseur main pour indiquer que la barre est draggable
            HoverHandler { cursorShape: Qt.SizeAllCursor }

            MouseArea {
                anchors.fill: parent
                property real pressX: 0
                property real pressY: 0
                onPressed: { pressX = mouseX; pressY = mouseY }
                onPositionChanged: {
                    autoFillPopup.dragOffsetX += mouseX - pressX
                    autoFillPopup.dragOffsetY += mouseY - pressY
                }
            }
        }

        Rectangle { width: parent.width; height: 1; color: "#3a4055" }

        // ---- Corps scrollable ----
        Flickable {
            width: parent.width
            height: Math.min(contentHeight, 420)
            contentHeight: popupBody.implicitHeight
            clip: true

            Column {
                id: popupBody
                width: parent.width
                spacing: 14
                padding: 18

                // -- Espacement --
                Column {
                    width: parent.width - 36
                    spacing: 4
                    Text { text: "Espacement : " + autoFillPopup.spacingVal + " px"
                        color: autoFillPopup.themeAccent2; font.pixelSize: 11 }
                    Slider {
                        width: parent.width
                        from: 5; to: 200; value: autoFillPopup.spacingVal; stepSize: 1
                        palette.highlight: autoFillPopup.themeAccent
                        palette.dark: autoFillPopup.themeBorder
                        onValueChanged: autoFillPopup.spacingVal = Math.round(value)
                    }
                }

                // -- Taille min --
                Column {
                    width: parent.width - 36
                    spacing: 4
                    Text { text: "Taille min : " + autoFillPopup.minScaleVal.toFixed(2)
                        color: autoFillPopup.themeAccent2; font.pixelSize: 11 }
                    Slider {
                        width: parent.width
                        from: 0.1; to: 5.0; value: autoFillPopup.minScaleVal; stepSize: 0.05
                        palette.highlight: autoFillPopup.themeAccent
                        palette.dark: autoFillPopup.themeBorder
                        onValueChanged: {
                            autoFillPopup.minScaleVal = parseFloat(value.toFixed(2))
                            if (autoFillPopup.minScaleVal > autoFillPopup.maxScaleVal)
                                autoFillPopup.maxScaleVal = autoFillPopup.minScaleVal
                        }
                    }
                }

                // -- Taille max --
                Column {
                    width: parent.width - 36
                    spacing: 4
                    Text { text: "Taille max : " + autoFillPopup.maxScaleVal.toFixed(2)
                        color: autoFillPopup.themeAccent2; font.pixelSize: 11 }
                    Slider {
                        width: parent.width
                        from: 0.1; to: 5.0; value: autoFillPopup.maxScaleVal; stepSize: 0.05
                        palette.highlight: autoFillPopup.themeAccent
                        palette.dark: autoFillPopup.themeBorder
                        onValueChanged: {
                            autoFillPopup.maxScaleVal = parseFloat(value.toFixed(2))
                            if (autoFillPopup.maxScaleVal < autoFillPopup.minScaleVal)
                                autoFillPopup.minScaleVal = autoFillPopup.maxScaleVal
                        }
                    }
                }

                // -- Rotation min --
                Column {
                    width: parent.width - 36
                    spacing: 4
                    Text { text: "Rotation min : " + autoFillPopup.minRotVal.toFixed(0) + "°"
                        color: autoFillPopup.themeAccent2; font.pixelSize: 11 }
                    Slider {
                        width: parent.width
                        from: 0; to: 360; value: autoFillPopup.minRotVal; stepSize: 1
                        palette.highlight: autoFillPopup.themeAccent
                        palette.dark: autoFillPopup.themeBorder
                        onValueChanged: {
                            autoFillPopup.minRotVal = Math.round(value)
                            if (autoFillPopup.minRotVal > autoFillPopup.maxRotVal)
                                autoFillPopup.maxRotVal = autoFillPopup.minRotVal
                        }
                    }
                }

                // -- Rotation max --
                Column {
                    width: parent.width - 36
                    spacing: 4
                    Text { text: "Rotation max : " + autoFillPopup.maxRotVal.toFixed(0) + "°"
                        color: autoFillPopup.themeAccent2; font.pixelSize: 11 }
                    Slider {
                        width: parent.width
                        from: 0; to: 360; value: autoFillPopup.maxRotVal; stepSize: 1
                        palette.highlight: autoFillPopup.themeAccent
                        palette.dark: autoFillPopup.themeBorder
                        onValueChanged: {
                            autoFillPopup.maxRotVal = Math.round(value)
                            if (autoFillPopup.maxRotVal < autoFillPopup.minRotVal)
                                autoFillPopup.minRotVal = autoFillPopup.maxRotVal
                        }
                    }
                }

                // -- Seed --
                Column {
                    width: parent.width - 36
                    spacing: 4
                    Text { text: "Seed : " + autoFillPopup.seedVal
                        color: autoFillPopup.themeAccent2; font.pixelSize: 11 }
                    Row {
                        spacing: 8
                        Slider {
                            width: (popupBody.width - 36) - 60
                            from: 1; to: 9999; value: autoFillPopup.seedVal; stepSize: 1
                            palette.highlight: autoFillPopup.themeAccent
                            palette.dark: autoFillPopup.themeBorder
                            onValueChanged: autoFillPopup.seedVal = Math.round(value)
                        }
                        // Bouton seed aléatoire
                        Rectangle {
                            width: 44; height: 28; radius: 6
                            color: rndSeedMouse.containsMouse ? Qt.lighter(autoFillPopup.themePanelMid, 1.4) : autoFillPopup.themePanelMid
                            border.color: autoFillPopup.themeAccent
                            Text { anchors.centerIn: parent; text: "🎲"; font.pixelSize: 14 }
                            MouseArea {
                                id: rndSeedMouse
                                anchors.fill: parent
                                hoverEnabled: true
                                onClicked: autoFillPopup.seedVal = Math.floor(Math.random() * 9999) + 1
                            }
                        }
                    }
                }

                // -- Bouton Prévisualiser --
                Rectangle {
                    width: parent.width - 36
                    height: 34; radius: 8
                    color: previewMouse.containsMouse ? Qt.lighter(autoFillPopup.themeAccent, 0.8) : Qt.darker(autoFillPopup.themeAccent, 1.8)
                    border.color: autoFillPopup.themeAccent
                    Text { anchors.centerIn: parent; text: "↺  Prévisualiser"
                        color: "white"; font.pixelSize: 12 }
                    MouseArea {
                        id: previewMouse
                        anchors.fill: parent
                        hoverEnabled: true
                        onClicked: {
                            autoFillPopup.autoFillToolRef.generate(
                                autoFillPopup.selectedSprites,
                                autoFillPopup.spacingVal,
                                autoFillPopup.minScaleVal,
                                autoFillPopup.maxScaleVal,
                                autoFillPopup.minRotVal,
                                autoFillPopup.maxRotVal,
                                autoFillPopup.seedVal
                            )
                            autoFillPopup.requestRepaint()
                        }
                    }
                }
            }
        }

        Rectangle { width: parent.width; height: 1; color: autoFillPopup.themeBorder }

        // ---- Boutons Annuler / Appliquer ----
        Row {
            width: parent.width
            height: 52

            // Annuler
            Rectangle {
                width: parent.width / 2; height: parent.height
                color: cancelMouse.containsMouse ? "#3a1a1a" : "transparent"
                Text { anchors.centerIn: parent; text: "Annuler"
                    color: "#e06060"; font.pixelSize: 13; font.bold: true }
                MouseArea {
                    id: cancelMouse
                    anchors.fill: parent
                    hoverEnabled: true
                    onClicked: {
                        // Vide juste la liste locale sans toucher aux couches
                        autoFillPopup.autoFillToolRef.cancel()
                        autoFillPopup.requestRepaint()
                        autoFillPopup.close()
                    }
                }
            }

            Rectangle { width: 1; height: parent.height; color: autoFillPopup.themeBorder }

            // Appliquer
            Rectangle {
                width: parent.width / 2 - 1; height: parent.height
                color: applyMouse.containsMouse ? "#1a3a1a" : "transparent"
                Text { anchors.centerIn: parent; text: "Appliquer ✓"
                    color: "#60e090"; font.pixelSize: 13; font.bold: true }
                MouseArea {
                    id: applyMouse
                    anchors.fill: parent
                    hoverEnabled: true
                    onClicked: {
                        var activeIdx = autoFillPopup.canvasLogicRef.getActiveLayerIndex()
                        if (activeIdx < 0 || activeIdx >= autoFillPopup.layerIdsRef.length)
                            return

                        // Étape 1 : récupère les objets appliqués pour les envoyer au serveur
                        var layerId = autoFillPopup.layerIdsRef[activeIdx]
                        var objectsData = autoFillPopup.autoFillToolRef.getGeneratedObjects()
                        if (objectsData.length > 0)
                            autoFillPopup.refObj.broadcastObjectPaste(layerId, objectsData)

                        // Étape 2 : redessine le canvas immédiatement
                        autoFillPopup.requestRepaint()

                        // Étape 3 : ferme le popup
                        autoFillPopup.close()
                    }

                }
            }
        }
    }
}
