import QtQuick
import QtQuick.Controls

Rectangle {
    id: miniMap
    width: 220
    height: 160
    radius: 8
    property color themeAccent: "#6E7AC5"
    property color themePanelDark: "#1e2330"
    property color themeBorder: "#3a4055"
    color: themePanelDark
    border.color: themeBorder
    border.width: 1
    clip: true
    z: 100

    property var sourceItem
    property var flickable
    property real zoomFactor: 1.0

    property real margin: 6

    readonly property real availableWidth: width - 2 * margin
    readonly property real availableHeight: height - 2 * margin

    readonly property real scaleFactor: {
        if (!sourceItem || sourceItem.width <= 0 || sourceItem.height <= 0)
            return 1
        return Math.min(availableWidth / sourceItem.width,
                        availableHeight / sourceItem.height)
    }

    readonly property real previewWidth: sourceItem ? sourceItem.width * scaleFactor : 0
    readonly property real previewHeight: sourceItem ? sourceItem.height * scaleFactor : 0

    readonly property real previewX: margin + (availableWidth - previewWidth) / 2
    readonly property real previewY: margin + (availableHeight - previewHeight) / 2

    function centerViewFromMini(mx, my) {
        if (!sourceItem || !flickable)
            return

        // position dans l’aperçu
        var localX = mx - previewX
        var localY = my - previewY

        // rester dans la zone utile
        localX = Math.max(0, Math.min(previewWidth, localX))
        localY = Math.max(0, Math.min(previewHeight, localY))

        // convertir position minimap -> position réelle dans sourceItem
        var targetXInSource = localX / scaleFactor
        var targetYInSource = localY / scaleFactor

        // centrer le Flickable autour du point cliqué
        var newContentX = sourceItem.x + targetXInSource - flickable.width / 2
        var newContentY = sourceItem.y + targetYInSource - flickable.height / 2

        // borner dans les limites
        newContentX = Math.max(0, Math.min(flickable.contentWidth - flickable.width, newContentX))
        newContentY = Math.max(0, Math.min(flickable.contentHeight - flickable.height, newContentY))

        flickable.contentX = newContentX
        flickable.contentY = newContentY
    }

    Rectangle {
        anchors.fill: parent
        color: Qt.darker(themePanelDark, 1.3)
    }

    Item {
        anchors.fill: parent
        clip: true

        ShaderEffectSource {
            id: previewSource
            sourceItem: miniMap.sourceItem
            live: true
            recursive: false
            hideSource: false
            smooth: true
            visible: miniMap.sourceItem !== null

            x: miniMap.previewX
            y: miniMap.previewY
            width: miniMap.previewWidth
            height: miniMap.previewHeight
        }

        Rectangle {
            id: viewportIndicator
            visible: miniMap.flickable !== null

            x: miniMap.previewX + (miniMap.flickable ? miniMap.flickable.contentX / miniMap.flickable.contentWidth * miniMap.previewWidth : 0)
            y: miniMap.previewY + (miniMap.flickable ? miniMap.flickable.contentY / miniMap.flickable.contentHeight * miniMap.previewHeight : 0)

            width: miniMap.flickable
                ? (miniMap.flickable.width / miniMap.flickable.contentWidth) * miniMap.previewWidth
                : 0
            height: miniMap.flickable
                ? (miniMap.flickable.height / miniMap.flickable.contentHeight) * miniMap.previewHeight
                : 0

            radius: 4                      // ← coins arrondis du cadre
            color: "transparent"
            border.color: "#00bfff"        // bleu vif, bien visible
            border.width: 1.5
        }

    }

    MouseArea {
        anchors.fill: parent
        acceptedButtons: Qt.LeftButton | Qt.RightButton
        cursorShape: Qt.OpenHandCursor

        property bool dragMode: false

        onPressed: function(mouse) {
            var insidePreview =
                mouse.x >= miniMap.previewX &&
                mouse.x <= miniMap.previewX + miniMap.previewWidth &&
                mouse.y >= miniMap.previewY &&
                mouse.y <= miniMap.previewY + miniMap.previewHeight

            if (insidePreview) {
                dragMode = false
                cursorShape = Qt.CrossCursor   // ← curseur "ciblage" plus intuitif
                miniMap.centerViewFromMini(mouse.x, mouse.y)
            } else {
                dragMode = true
                cursorShape = Qt.ClosedHandCursor
            }
        }

        onPositionChanged: function(mouse) {
            // si on glisse dans la preview, on continue à naviguer
            if (pressed && !dragMode) {
                miniMap.centerViewFromMini(mouse.x, mouse.y)
            }
        }

        onReleased: {
            dragMode = false
            cursorShape = Qt.OpenHandCursor   // reset dans les deux cas
        }

        drag.target: dragMode ? miniMap : null
        drag.minimumX: 0
        drag.minimumY: 0
        drag.maximumX: miniMap.parent ? miniMap.parent.width - miniMap.width : 10000
        drag.maximumY: miniMap.parent ? miniMap.parent.height - miniMap.height : 10000
    }
}
