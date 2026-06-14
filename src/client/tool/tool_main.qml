import QtQuick
import QtQuick.Controls
import RPG_CREATOR 1.0
import QtQuick.Dialogs

// Fenêtre principale de l'outil de dessin / édition de carte
Window {
    // Référence vers l'objet C++/QML qui gère les infos projet et le réseau
    property ButtonFunction ref

    //Sert pour garder en mémoire le nom de l'utilisateur local (PAS distant(s))
    property string local_username: "user"

    //Sert pour l'attente du chargement de CanvasLogic avant de charger les images
    property bool providerReady: false

    property var canvasRef: canvasLogic

    //Pour l'outils Autofill
    property bool autoFillActive: false

    // id global de la fenêtre
    id: tool

    // Couleur de fond de la fenêtre
    color: Qt.darker(tool.themePanelDark, 1.2)

    // La fenêtre est visible dès sa création
    visible: true

    // Taille fixe de la fenêtre
    width: 1200
    height: 800

    // Facteur de zoom actuel appliqué au canvas
    property real zoomFactor: 1.0

    // Zoom minimal autorisé
    property real zoomMin: 0.2

    // Zoom maximal autorisé
    property real zoomMax: 6.0

    // Pas de zoom utilisé avec la molette
    property real zoomStep: 0.1

    // Nombre de couches actuellement connues côté interface locale
    property int layersCountLocal: 0

    // Index local de la couche active
    property int activeLayerIndexLocal: 0

    // Tableau qui fait le lien entre les index locaux et les vrais id réseau des layers
    property var layerIds: []

    // Empêche de créer plusieurs couches en même temps
    property bool creatingLayer: false

    // Indique si l'outil de déplacement de couche est actif
    property bool movetool: false

    property bool selectToolActive: false

    property int  pasteOffsetX: 0

    property int  pasteOffsetY: 0

    // --- Propriétés du thème actif ---
    // Palette Lavender par défaut
    property var activeTheme: ({
        id: "lavender",
        name: "Lavender",
        mainColor: "#6E7AC5",
        colors: ["#6E7AC5", "#9DAEE0", "#272d3f", "#1e2330", "#3a4055"]
    })

    property color themeAccent:    activeTheme ? activeTheme.colors[0] : "#6E7AC5"
    property color themeAccent2:   activeTheme ? activeTheme.colors[1] : "#9DAEE0"
    property color themePanelDark: activeTheme ? activeTheme.colors[3] : "#1e2330"
    property color themePanelMid:  activeTheme ? activeTheme.colors[2] : "#272d3f"
    property color themeBorder:    activeTheme ? activeTheme.colors[4] : "#3a4055"

    // Fonction qui applique une palette
    function applyPalette(palette) {
        activeTheme = null
        activeTheme = palette
    }

    property int selectedSpriteIndex: -1

    property var selectedSpriteIndices: []

    property real objectSpacingMeters: 0

    property int lastObjectX: -999999

    property int lastObjectY: -999999

    function spriteProviderUrl(index) {
        return "image://imageObjectProvider/" + index
    }

    function preloadSpriteUrls() {
        if (!providerReady || !drawingCanvas.available)
            return

        for (var i = 0; i < canvasLogic.get_objects_length(); i++)
            drawingCanvas.loadImage(spriteProviderUrl(i))
    }



    // Objet principal qui gère le canvas, les couches, les pixels, etc.
    CanvasLogic {
        id: canvasLogic

        // Indique l'image selectionnée
        property int selectedImage: 0

        // Hauteur logique du projet
        c_height: ref.projectHeight

        // Largeur logique du projet
        c_width: ref.projectWidth

        Component.onCompleted: {
            // Donne le focus clavier à l'élément racine
            rootItem.forceActiveFocus()

            // Remonte la fenêtre au premier plan
            tool.raise()

            // Demande au système d'activer cette fenêtre
            tool.requestActivate()

            // Nettoie complètement le canvas local avant rechargement
            canvasLogic.clearCanvas()

            // Réinitialise la liste locale des ids de couches
            tool.layerIds = []

            // passer le canvas aux outils
            unifiedBrush.set_canvas(canvasLogic)
            unifiedEraser.set_canvas(canvasLogic)
            selectionTool.set_canvas(canvasLogic)

            // Récupère les couches ouvertes depuis l'objet ref
            var layers = ref.openedLayers

            // Récupère l'ordre des couches
            var order = ref.openedLayersOrder

            // Cas où aucun layer n'est chargé
            if (order.length === 0) {
                // Crée une couche locale par défaut
                canvasLogic.addLayerWithNameTypeAndId("Layer 1", "pixel", ref.get_layerId())

                // Associe l'id réseau courant à cette couche locale
                tool.layerIds = [ref.get_layerId()]

                // Met à jour la référence de la ListView
                layerListView.layerIdsRef = tool.layerIds

            } else {

                // Tableau temporaire pour reconstruire proprement les ids
                var tmpIds = []

                // Cas où des couches existent déjà : on les recharge une par une
                for (var i = 0; i < order.length; i++) {
                    // Récupère l'id de couche réseau sous forme de texte
                    var layerId = order[i].toString()

                    // Récupère les données complètes de cette couche
                    var layerData = layers[layerId]

                    // Nom par défaut si aucun nom précis n'est stocké
                    var layerName = "Layer " + (i + 1)

                    // Si un nom existe dans les données, on l'utilise
                    if (layerData && layerData.name !== undefined)
                        layerName = layerData.name

                    var layerType = "pixel"
                    if (layerData && layerData.type !== undefined)
                        layerType = layerData.type

                    // Crée localement la couche avec son nom, son type et son vrai id réseau
                    canvasLogic.addLayerWithNameTypeAndId(layerName, layerType, parseInt(layerId))

                    // IMPORTANT :
                    // on remplit un tableau temporaire,
                    // on ne fait pas de push direct sur tool.layerIds
                    tmpIds.push(parseInt(layerId))

                    // L'index local de la couche qu'on vient d'ajouter
                    var localIndex = canvasLogic.layerCount() - 1

                    // Récupère tous les pixels de cette couche
                    var pixels = layerData && layerData.pixels ? layerData.pixels : []

                    // Recharge tous les pixels dans la couche locale
                    for (var j = 0; j < pixels.length; j++) {
                        var p = pixels[j]
                        canvasLogic.addPixelToLayer(localIndex, p.x, p.y, p.color, p.alpha)
                    }

                    var objects = layerData && layerData.objects ? layerData.objects : []
                    for (var k = 0; k < objects.length; k++) {
                        var obj = objects[k]
                        canvasLogic.addObjectToLayer(
                            localIndex,
                            obj.spriteIndex,
                            obj.x,
                            obj.y,
                            obj.scale,
                            obj.rotation,
                            parseInt(obj.id)
                        )
                    }
                }

                // IMPORTANT :
                // on réassigne tout le tableau d'un coup
                // pour que QML refresh correctement la ListView
                tool.layerIds = tmpIds
                layerListView.layerIdsRef = tmpIds

                // Met localement la première couche active
                canvasLogic.setActiveLayer(0)

                // Synchronise aussi l'id actif côté réseau/référence
                if (tool.layerIds.length > 0)
                    ref.set_layerId(tool.layerIds[0])
            }

            // Met à jour le compteur local de couches
            layersCountLocal = canvasLogic.layerCount()

            // Demande un repaint du canvas
            drawingCanvas.requestPaint()
        }
    }

    UnifiedBrush  { id: unifiedBrush }
    UnifiedEraser { id: unifiedEraser }

    SelectionTool {
        id: selectionTool
        onSelectionChanged: drawingCanvas.requestPaint()

        onDeleteRequested: function(objectIds) {
            var activeIdx = canvasLogic.getActiveLayerIndex()
            if (activeIdx < 0 || activeIdx >= tool.layerIds.length)
                return
            ref.broadcastObjectDelete(tool.layerIds[activeIdx], objectIds)
        }

        onMoveRequested: function(objectStates) {
            var activeIdx = canvasLogic.getActiveLayerIndex()
            if (activeIdx < 0 || activeIdx >= tool.layerIds.length) return
            ref.broadcastObjectMove(tool.layerIds[activeIdx], objectStates)
        }

        onPasteRequested: function(objectsData) {
            var activeIdx = canvasLogic.getActiveLayerIndex()
            if (activeIdx < 0 || activeIdx >= tool.layerIds.length) return
            ref.broadcastObjectPaste(tool.layerIds[activeIdx], objectsData)
        }

        onRotateRequested: function(objectStates) {
            var activeIdx = canvasLogic.getActiveLayerIndex()
            if (activeIdx < 0 || activeIdx >= tool.layerIds.length) return
            ref.broadcastObjectRotate(tool.layerIds[activeIdx], objectStates)
        }

        onResizeRequested: function(objectStates) {
            var activeIdx = canvasLogic.getActiveLayerIndex()
            if (activeIdx < 0 || activeIdx >= tool.layerIds.length) return
            ref.broadcastObjectResize(tool.layerIds[activeIdx], objectStates)
        }
    }

    AutoFillTool {
        id: autoFillTool

        // Quand le rectangle est tracé, génère une prévisualisation et ouvre le popup
        onRectFinished: {
            if (autoFillTool.rectW > 5 && autoFillTool.rectH > 5) {
                // Génère une première prévisualisation avec les paramètres par défaut
                autoFillTool.generate(
                    tool.selectedSpriteIndices,
                    autoFillPopup.spacingVal,
                    autoFillPopup.minScaleVal,
                    autoFillPopup.maxScaleVal,
                    autoFillPopup.minRotVal,
                    autoFillPopup.maxRotVal,
                    autoFillPopup.seedVal
                )
                drawingCanvas.requestPaint()
                autoFillPopup.open()
            }
        }

        onRectChanged: drawingCanvas.requestPaint()
    }

    // Réactions aux signaux émis par CanvasLogic
    Connections {
        target: canvasLogic

        function onActiveLayerChanged() {
            // Met à jour l'index local de la couche active
            activeLayerIndexLocal = canvasLogic.getActiveLayerIndex()

            // Le transmet à la liste des layers
            layerListView.activeLayerIndexRef = activeLayerIndexLocal

            // Redessine le canvas
            drawingCanvas.requestPaint()
        }

        function onLayersChanged() {
            var newCount = canvasLogic.layerCount()
            var layerWasDeleted = newCount < layersCountLocal

            // Met à jour le nombre de couches
            layersCountLocal = newCount

            // Met à jour l'index actif
            activeLayerIndexLocal = canvasLogic.getActiveLayerIndex()

            // Le transmet à la liste
            layerListView.activeLayerIndexRef = activeLayerIndexLocal

            // Force le refresh de la ListView
            layerListView.forceLayout()

            // Annule l'autofill UNIQUEMENT si une couche a été supprimée
            // et que la couche active résultante n'est plus un calque objet
            if (layerWasDeleted && !canvasLogic.isObjectLayer(activeLayerIndexLocal)) {
                autoFillTool.cancel()
                if (autoFillPopup.visible) autoFillPopup.close()
                tool.autoFillActive = false
                toolbuttoncontainer.tool_selected = 0
            }

            // Redessine
            drawingCanvas.requestPaint()
        }
    }

    // Réactions aux signaux réseau / distants provenant de ref
    Connections {
        target: ref

        function onRemotePixelsDrawBatch(layerId, pixels) {
            // Réception d'un dessin en lot venant du réseau.
            // On applique localement chaque pixel reçu dans la bonne couche,
            // puis on redessine le canvas une seule fois à la fin.
            for (var i = 0; i < pixels.length; i++) {
                var p = pixels[i]
                canvasLogic.addPixelToLayerById(layerId, p.x, p.y, p.color, p.alpha)
            }
            drawingCanvas.requestPaint()
        }

        function onRemotePixelsEraseBatch(layerId, pixels) {

            // Même principe pour la gomme :
            // on attend la confirmation du serveur avant d'effacer localement.

            for (var i = 0; i < pixels.length; i++) {
                var p = pixels[i]
                canvasLogic.erasePixelFromLayerById(layerId, p.x, p.y)
            }
            drawingCanvas.requestPaint()
        }

        function onRemoteLayerCreate(layerId, name, type) {
            // Crée la couche localement avec le bon id et le bon type
            canvasLogic.addLayerWithNameTypeAndId(name, type, layerId)

            // Copie du tableau actuel pour y ajouter la nouvelle couche
            var tmp = tool.layerIds.slice()
            tmp.push(layerId)

            // Réassigne complètement le tableau
            tool.layerIds = tmp
            layerListView.layerIdsRef = tmp

            // Met à jour le nombre de couches
            layersCountLocal = canvasLogic.layerCount()

            // Force le refresh visuel de la barre des couches
            layerListView.forceLayout()

            // Redessine
            drawingCanvas.requestPaint()
        }

        function onRemoteLayerDelete(layerId) {

            // Supprime la couche localement à partir de son id réseau
            canvasLogic.removeLayerById(layerId)

            // Reconstruit le tableau des ids sans celui supprimé
            var tmp = []
            for (var i = 0; i < tool.layerIds.length; i++) {
                if (tool.layerIds[i] !== layerId)
                    tmp.push(tool.layerIds[i])
            }

            // Met à jour la liste locale
            tool.layerIds = tmp

            // Met à jour la ListView
            layerListView.layerIdsRef = tmp

            // Met à jour les infos locales
            layersCountLocal = canvasLogic.layerCount()
            activeLayerIndexLocal = canvasLogic.getActiveLayerIndex()
            layerListView.activeLayerIndexRef = activeLayerIndexLocal

            // Si une couche active existe encore, on resynchronise l'id actif côté ref
            if (activeLayerIndexLocal >= 0 && activeLayerIndexLocal < tool.layerIds.length) {
                ref.set_layerId(tool.layerIds[activeLayerIndexLocal])
            }


        }

        // fct qui met à jour le UI en cas de renomage d'une couche
        function onRemoteLayerRename(layerId, newName){

            // Met à jour dans canvasLogic le nom de la couche qui possède cet id réseau
            canvasLogic.renameLayerById(layerId, newName)

            // Cherche à quel index local correspond cette couche dans la liste layerIds
            var idx = tool.layerIds.indexOf(layerId)
            if (idx !== -1) {

                // Récupère le delegate visuel correspondant dans la ListView
                var item = layerListView.itemAtIndex(idx)

                // Si le delegate existe, met à jour le texte affiché dans la barre des couches
                if (item)
                    item.layerName = newName
            }

            // Redessine le canvas pour refléter immédiatement le changement
            drawingCanvas.requestPaint()
        }

        function onRemoteLayerVisibility(layerId, visible) {

            // Cherche dans canvasLogic la couche qui a cet layerId réseau, puis change son état visible/invisible
            canvasLogic.setLayerVisibleById(layerId, visible)

            var idx = tool.layerIds.indexOf(layerId)
            if (idx !== -1) {
                var item = layerListView.itemAtIndex(idx)
                if (item)
                    // change le bouton visuel
                    item.layerVisible = visible
            }

            drawingCanvas.requestPaint()
        }

        function onRemoteLayerLocked(layerId, locked) {

            // Mise à jour distante de l'état verrouillé d'une couche.
            // Le serveur reste la source de vérité : on met donc à jour l'état local
            // seulement après réception du message réseau.
            canvasLogic.setLayerLockedById(layerId, locked)
            var idx = tool.layerIds.indexOf(layerId)
            if (idx !== -1) {
                var item = layerListView.itemAtIndex(idx)
                if (item)
                    item.layerLocked = locked
            }

            drawingCanvas.requestPaint()
        }

        function onRemoteLayerMove(layerId, direction) {

            // Cherche à quel index local correspond la couche déplacée
            var idx = layerListView.layerIdsRef.indexOf(layerId)

            // Si la couche n'existe pas dans la liste locale, on arrête
            if (idx === -1)
                return

            // Met à jour l'ordre des couches dans canvasLogic
            if (direction === "left") {

                // Si la couche est déjà tout à gauche / tout en haut, impossible de la déplacer
                if (idx === 0)
                    return

                // Déplace la couche vers le haut dans canvasLogic
                tool.canvasRef.moveLayerUp(idx)

            } else if (direction === "right") {

                // Si la couche est déjà tout à droite / tout en bas, impossible de la déplacer
                if (idx === layerListView.layerIdsRef.length - 1)
                    return

                // Déplace la couche vers le bas dans canvasLogic
                tool.canvasRef.moveLayerDown(idx)
            }

            // Copie du tableau des ids des couches pour pouvoir réordonner l'affichage
            var tmp = layerListView.layerIdsRef.slice()

            // Réordonne les ids localement pour que la ListView reflète le nouvel ordre
            if (direction === "left") {

                // Échange la couche avec celle située juste avant
                var a = tmp[idx]
                tmp[idx] = tmp[idx - 1]
                tmp[idx - 1] = a

            } else if (direction === "right") {

                // Échange la couche avec celle située juste après
                var b = tmp[idx]
                tmp[idx] = tmp[idx + 1]
                tmp[idx + 1] = b
            }

            // Met à jour les références utilisées par l'UI
            tool.layerIds = tmp
            layerListView.layerIdsRef = tmp

            // Met à jour l'index de la couche active dans la ListView
            activeLayerIndexLocal = tool.canvasRef.getActiveLayerIndex()
            layerListView.activeLayerIndexRef = activeLayerIndexLocal

            // Force le refresh visuel de la barre des couches
            layerListView.forceLayout()

            // Redessine le canvas avec le nouvel ordre
            drawingCanvas.requestPaint()
        }

        function onRemoteLayerOffset(layerId, offsetX, offsetY) {
            canvasLogic.setLayerOffsetById(layerId, offsetX, offsetY)
            drawingCanvas.requestPaint()
        }

        // Reçoit un sprite importé par le serveur
        // spriteIndex = index officiel choisi par le serveur pour ce sprite
        // imageBase64 = contenu du fichier PNG encodé en base64
        // fileName = nom du fichier d'origine
        function onRemoteSpriteImport(spriteIndex, imageBase64, fileName) {

            // Importe le sprite exactement à l'index choisi par le serveur
            var newIndex = canvasLogic.importSpriteFromBase64AtIndex(
                spriteIndex,
                imageBase64,
                fileName
            )

            // Vérifie que l'import s'est bien passé
            if (newIndex >= 0) {

                // Charge l'image pour que drawImage puisse l'utiliser dans le canvas
                drawingCanvas.loadImage(tool.spriteProviderUrl(newIndex))

                // Force la grille des sprites à se reconstruire
                spriteRepeater.model = 0
                spriteRepeater.model = canvasLogic.get_objects_length()
            }
        }

        function onRemoteObjectAdd(layerId, objectId, spriteIndex, x, y, scale, rotation) {
            var idx = tool.layerIds.indexOf(layerId)
            if (idx === -1) return

            canvasLogic.addObjectToLayer(idx, spriteIndex, x, y, scale, rotation, objectId)
            drawingCanvas.requestPaint()
        }

        function onSpriteImportError(message) {
            importErrorDialog.text = message
            importErrorDialog.open()
        }

        function onRemoteObjectDelete(layerId, objectIds) {

            var idx = tool.layerIds.indexOf(layerId)
            if (idx === -1) return

            canvasLogic.deleteObjectsByIds(idx, objectIds)
            drawingCanvas.requestPaint()
        }

        function onRemoteObjectMove(layerId, objects) {
            var idx = tool.layerIds.indexOf(layerId)
            if (idx === -1) return

            canvasLogic.moveObjects(idx, objects)
            drawingCanvas.requestPaint()
        }

        function onRemoteObjectPaste(layerId, objects) {
            var idx = tool.layerIds.indexOf(layerId)
            if (idx === -1) return

            for (var i = 0; i < objects.length; i++) {
                var obj = objects[i]
                canvasLogic.addObjectToLayer(
                    idx,
                    obj.spriteIndex,
                    obj.x,
                    obj.y,
                    obj.scale,
                    obj.rotation,
                    parseInt(obj.id)
                )
            }

            drawingCanvas.requestPaint()
        }

        function onRemoteObjectRotate(layerId, objects) {
            var idx = tool.layerIds.indexOf(layerId)
            if (idx === -1) return

            canvasLogic.rotateObjects(idx, objects)
            drawingCanvas.requestPaint()
        }

        function onRemoteObjectResize(layerId, objects) {
            var idx = tool.layerIds.indexOf(layerId)
            if (idx === -1) return

            canvasLogic.resizeObjects(idx, objects)
            drawingCanvas.requestPaint()
        }

    }

    Connections {
        target: ref.get_socket()
        //si le server se ferme il faut fermer l'outil et revenir au menu
        function onServerClosed(){
            //partie main menu
            projects.enabled = false //désactiver le bouton de projects
            display_account.visible = false //cacher le texte qui montre le compte connecté
            login.enabled = true //activer le bouton de connexion pour permettre à l'utilisateur de se reconnecter au server
            logout.enabled = false //désactiver le bouton "logout"
            socketholder.get_holder_socket().stop_listening() //arrêter l'écoute au serveur (join le thread)
            socketholder.get_holder_socket().close_socket() //fermer le socket
            //appel à la fêntre principale car on ne peut pas faire un appel direct pour fermer la liste de projets (les fênetres sont tous les deux liés au main menu par lien de parenté)
            win.close_projects_list()
            tool.close() //fermer cette fênetre
        }
    }

    // Élément racine prenant toute la fenêtre
    Item {
        id: rootItem
        anchors.fill: parent
        focus: true

        // Gestion clavier pour déplacer la vue avec ZQSD
        Keys.onPressed: function(event) {
            var step = 20

            switch (event.key) {
            case Qt.Key_Z:
                // Déplace la vue vers le haut
                flickable.contentY = Math.max(0, flickable.contentY - step)
                break
            case Qt.Key_S:
                // Déplace la vue vers le bas
                flickable.contentY = Math.min(flickable.contentHeight - flickable.height, flickable.contentY + step)
                break
            case Qt.Key_Q:
                // Déplace la vue vers la gauche
                flickable.contentX = Math.max(0, flickable.contentX - step)
                break
            case Qt.Key_D:
                // Si CTRL maintenu, exit
                if(event.modifiers& Qt.ControlModifier){tool.close()}
                // Déplace la vue vers la droite si CTRL n'est pas maintenu
                flickable.contentX = Math.min(flickable.contentWidth - flickable.width, flickable.contentX + step)
                break
            case Qt.Key_Delete:
                if (tool.selectToolActive) {
                    selectionTool.deleteSelected()
                }
                break
            case Qt.Key_C:
                if ((event.modifiers & Qt.ControlModifier) && tool.selectToolActive)
                    selectionTool.copySelected()
                break
            case Qt.Key_V:
                if ((event.modifiers & Qt.ControlModifier) && tool.selectToolActive) {
                    selectionTool.pasteSelected(tool.pasteOffsetX + 10, tool.pasteOffsetY + 10)
                    tool.pasteOffsetX += 10
                    tool.pasteOffsetY += 10
                }
                break
            }


            // Indique que l'événement clavier a été traité
            event.accepted = true
        }


        // Popup AutoFill — fichier séparé AutoFillPopup.qml
        AutoFillPopup {
            id: autoFillPopup

            // Connexion des références nécessaires
            autoFillToolRef:  autoFillTool
            canvasLogicRef:   canvasLogic
            refObj:           ref
            selectedSprites:  tool.selectedSpriteIndices
            layerIdsRef:      tool.layerIds
            layerListViewRef: layerListView

            // Bindings de thème
            themeAccent:    tool.themeAccent
            themeAccent2:   tool.themeAccent2
            themePanelDark: tool.themePanelDark
            themePanelMid:  tool.themePanelMid
            themeBorder:    tool.themeBorder

            // Réception du signal "Appliquer"
            onLayerApplied: function(newLayerIds, newLayerCount) {
                tool.layerIds= newLayerIds
                layerListView.layerIdsRef = newLayerIds
                layersCountLocal= newLayerCount
                layerListView.forceLayout()
            }

            // Réception du signal repaint
            onRequestRepaint: drawingCanvas.requestPaint()
        }

        // Toolbar du haut centrée
        TopToolbar {
            id: topToolbar
            anchors.top: parent.top
            anchors.horizontalCenter: parent.horizontalCenter
            anchors.topMargin: 12
            width: 170
            z: 100

            // Couleurs du thème actuel
            themeAccent:  tool.themeAccent
            themeDark:    tool.themePanelDark
            themeBorder:  tool.themeBorder

            // Ouvre le popup palette
            onOpenPalette: palettePopup.open()
        }

        PaletteData {
            id: paletteData
        }

        // Popup de sélection de palette
        PalettePopup {
            id: palettePopup
            currentPalette: tool.activeTheme

            // Preview immédiat : change l'UI sans confirmer
            onPreviewPaletteChanged: {
                if (palettePopup.previewPalette)
                    tool.activeTheme = palettePopup.previewPalette
            }

            // Appliquer : confirme la palette choisie
            onPaletteApplied: function(palette) {
                tool.applyPalette(palette)
            }
        }

        // Zone déplaçable qui contient le canvas
        Flickable {
            id: flickable
            anchors.top: parent.top
            anchors.bottom: parent.bottom
            anchors.left: toolsPanel.right
            anchors.right: parent.right

            // Marges internes de la zone
            anchors.leftMargin: 20
            anchors.rightMargin: 360
            anchors.topMargin: 20
            anchors.bottomMargin: 100

            // Taille du contenu scrollable
            contentWidth: Math.max(width, canvasLogic.c_width * zoomFactor + 80)
            contentHeight: Math.max(height, canvasLogic.c_height * zoomFactor + 80)

            // Coupe visuellement ce qui sort
            clip: true

            // Défilement désactivé à la souris, on gère autrement
            interactive: false

            // Scrollbars masquées
            ScrollBar.vertical: ScrollBar { policy: ScrollBar.AlwaysOff }
            ScrollBar.horizontal: ScrollBar { policy: ScrollBar.AlwaysOff }

            // Conteneur visuel du canvas
            Rectangle {
                id: canvasContainer
                width: canvasLogic.c_width * zoomFactor
                height: canvasLogic.c_height * zoomFactor
                color: "white"
                radius: 8
                border.color: Qt.darker(tool.themePanelDark, 1.5)
                border.width: 2

                // Centre le canvas dans la vue
                anchors.centerIn: parent

                // Surface de dessin
                Canvas {
                    id: drawingCanvas
                    anchors.fill: parent

                    onAvailableChanged: {
                        // Dès que le canvas est prêt, on force un redraw
                        if (available) {
                            tool.preloadSpriteUrls()
                            requestPaint()
                        }
                    }

                    onImageLoaded: requestPaint()

                    // Zone qui capte les clics / déplacements souris sur le canvas
                    MouseArea {
                        id: inputArea
                        anchors.fill: parent

                        // Dernière position locale utilisée pour interpoler le trait
                        property int lastX: -1
                        property int lastY: -1

                        // Position de départ utilisée par l'outil move
                        property int moveStartX: -1
                        property int moveStartY: -1

                        // Offset initial de la couche active lors du déplacement
                        property int moveStartOffsetX: 0
                        property int moveStartOffsetY: 0


                        function processPixel(px, py) {
                            // cette fct :
                            // Détermine quels pixels sont affectés par l'outil courant
                            // pour une position donnée.
                            // Cette fonction ne modifie rien directement :
                            // elle prépare seulement la liste des pixels à dessiner ou effacer.

                            if (!ref.canEditProject)
                                return []

                            var activeIdx = canvasLogic.getActiveLayerIndex()
                            if (activeIdx < 0)
                                return []

                            if (toolbuttoncontainer.brushSelected) {
                                return unifiedBrush.getAffectedPixels(px, py)
                            } else if (toolbuttoncontainer.eraserSelected) {
                                return unifiedEraser.getAffectedPixels(px, py)
                            }

                            return []
                        }

                        function applyTool(mouse) {

                            // Récupère l'index de la couche active
                            var activeIdx = canvasLogic.getActiveLayerIndex()
                            if (activeIdx < 0)
                                return

                            // Convertit la position souris écran en position logique du projet
                            // en tenant compte du zoom et du décalage de la couche active
                            var x = Math.floor(mouse.x / zoomFactor) - canvasLogic.getLayerOffsetX(activeIdx)
                            var y = Math.floor(mouse.y / zoomFactor) - canvasLogic.getLayerOffsetY(activeIdx)

                            // Ignore si la position sort du projet
                            if (x < 0 || y < 0 || x >= ref.projectWidth || y >= ref.projectHeight)
                                return

                            // Cas 1 : couche objet
                            // On laisse UnifiedBrush gérer le placement de l'objet

                            if (canvasLogic.isObjectLayer(activeIdx)) {

                                var layerId = tool.layerIds[activeIdx]

                                if (toolbuttoncontainer.brushSelected) {
                                    if (tool.selectedSpriteIndices.length === 0)
                                        return

                                    var spacingPx = Math.max(1, Math.round(tool.objectSpacingMeters * ref.projectScale))
                                    var dxObj = x - tool.lastObjectX
                                    var dyObj = y - tool.lastObjectY
                                    var dist2 = dxObj * dxObj + dyObj * dyObj

                                    if (dist2 >= spacingPx * spacingPx) {
                                        var randomSpriteIndex = tool.selectedSpriteIndices[
                                            Math.floor(Math.random() * tool.selectedSpriteIndices.length)
                                        ]
                                        ref.broadcastObjectAdd(layerId, randomSpriteIndex, x, y, 1.0, 0.0)
                                        tool.lastObjectX = x
                                        tool.lastObjectY = y
                                    }
                                } else if (toolbuttoncontainer.eraserSelected) {
                                    var objectIds = unifiedEraser.getAffectedObjectIds(x, y)
                                    if (objectIds.length > 0)
                                        ref.broadcastObjectDelete(layerId, objectIds)
                                }

                                lastX = x
                                lastY = y
                                return
                            }

                            // Cas 2 : couche pixel
                            // On garde la logique batch pour éviter les trous dans le trait
                            if (lastX === -1 || lastY === -1) {
                                lastX = x
                                lastY = y
                            } else if (lastX === x && lastY === y) {
                                return
                            }

                            var dx = x - lastX
                            var dy = y - lastY
                            var steps = Math.max(Math.abs(dx), Math.abs(dy))

                            var allAffected = []
                            var seen = ({})

                            function addUniquePixels(list) {
                                for (var j = 0; j < list.length; j++) {
                                    var p = list[j]
                                    var key = p.x + "," + p.y
                                    if (!seen[key]) {
                                        seen[key] = true
                                        allAffected.push(p)
                                    }
                                }
                            }

                            if (steps === 0) {
                                addUniquePixels(processPixel(x, y))
                            } else {
                                for (var i = 0; i <= steps; i++) {
                                    var ix = lastX + dx * i / steps
                                    var iy = lastY + dy * i / steps

                                    var px = Math.floor(ix)
                                    var py = Math.floor(iy)

                                    if (px < 0 || py < 0 || px >= ref.projectWidth || py >= ref.projectHeight)
                                        continue

                                    addUniquePixels(processPixel(px, py))
                                }
                            }

                            if (allAffected.length > 0) {
                                var layerId = tool.layerIds[activeIdx]

                                if (toolbuttoncontainer.brushSelected) {
                                    ref.drawPixelsBatch(
                                        layerId,
                                        allAffected,
                                        unifiedBrush.get_color(),
                                        unifiedBrush.get_opacity()
                                    )
                                } else if (toolbuttoncontainer.eraserSelected) {
                                    ref.erasePixelsBatch(layerId, allAffected)
                                }
                            }

                            lastX = x
                            lastY = y
                        }

                        onPressed: (mouse) => {
                            //pour enlever le focus du chat si besoin
                            drawingCanvas.forceActiveFocus()

                            // Si l'outil déplacement est actif
                            if (!ref.canEditProject && !tool.selectToolActive)
                                return

                            if (movetool) {

                               // Récupère la couche active
                               var activeIdx = canvasLogic.getActiveLayerIndex()

                               // Mémorise ses offsets initiaux
                               moveStartOffsetX = canvasLogic.getLayerOffsetX(activeIdx)
                               moveStartOffsetY = canvasLogic.getLayerOffsetY(activeIdx)

                                // Mémorise la position de départ
                                moveStartX = Math.floor(mouse.x / zoomFactor)
                                moveStartY = Math.floor(mouse.y / zoomFactor)


                            } else if (tool.selectToolActive) {
                                           var lx = Math.floor(mouse.x / zoomFactor)
                                           var ly = Math.floor(mouse.y / zoomFactor)
                                           selectionTool.onPressed(lx, ly, (mouse.modifiers & Qt.ControlModifier))
                                           tool.pasteOffsetX = lx
                                           tool.pasteOffsetY = ly

                                       }else if (tool.autoFillActive) {
                                           autoFillTool.set_canvas(canvasLogic)
                                           autoFillTool.onPressed(
                                               Math.floor(mouse.x / zoomFactor),
                                               Math.floor(mouse.y / zoomFactor)
                                           )
                                       }
                                       else {
                                           unifiedBrush.resetLastPlaced()
                                           tool.lastObjectX = -999999
                                           tool.lastObjectY = -999999
                                           applyTool(mouse)
                                       }
                        }

                        onPositionChanged: (mouse) => {
                            // Si le bouton n'est pas maintenu, on ne fait rien
                            if (!pressed) return
                            if (tool.selectToolActive) {
                                selectionTool.onMoved(Math.floor(mouse.x / zoomFactor), Math.floor(mouse.y / zoomFactor))
                                return
                            }
                            if (tool.autoFillActive && pressed) {
                                autoFillTool.onMoved(
                                Math.floor(mouse.x / zoomFactor),
                                Math.floor(mouse.y / zoomFactor)
                                )
                                return
                            }

                            // Mode déplacement de couche

                            if (movetool) {
                                var currentX = Math.floor(mouse.x / zoomFactor)
                                var currentY = Math.floor(mouse.y / zoomFactor)
                                var dx = currentX - moveStartX
                                var dy = currentY - moveStartY
                                var activeIdx = canvasLogic.getActiveLayerIndex()

                                // Met à jour les offsets de la couche active
                                canvasLogic.setLayerOffsetX(activeIdx, moveStartOffsetX + dx)
                                canvasLogic.setLayerOffsetY(activeIdx, moveStartOffsetY + dy)

                                // Redessine
                                drawingCanvas.requestPaint()
                            } else {
                                // Sinon continue le dessin / effacement

                                applyTool(mouse)
                            }
                        }


                        onReleased: {
                            if (movetool) {
                                var activeIdx = canvasLogic.getActiveLayerIndex()

                                if (activeIdx >= 0 && activeIdx < tool.layerIds.length) {
                                    var layerId = tool.layerIds[activeIdx]
                                    var offsetX = canvasLogic.getLayerOffsetX(activeIdx)
                                    var offsetY = canvasLogic.getLayerOffsetY(activeIdx)

                                    ref.setLayerOffset(layerId, offsetX, offsetY)
                                }
                            }

                            lastX = -1; lastY = -1
                            moveStartX = -1; moveStartY = -1
                            tool.lastObjectX = -999999
                            tool.lastObjectY = -999999
                            if (tool.selectToolActive)
                                selectionTool.onReleased(Math.floor(mouse.x / zoomFactor), Math.floor(mouse.y / zoomFactor))

                            if (tool.autoFillActive) {
                                autoFillTool.onReleased(
                                    Math.floor(mouse.x / zoomFactor),
                                    Math.floor(mouse.y / zoomFactor)
                                )
                                return
                            }
                        }
                    }

                    onPaint: {
                        // Contexte 2D du canvas
                        var ctx = getContext("2d")

                        // Efface la surface complète
                        ctx.clearRect(0, 0, width, height)


                        // Fond blanc = arrière-plan de la carte
                        ctx.fillStyle = "white"
                        ctx.fillRect(0, 0, width, height)

                        // Affiche toutes les couches de la plus basse (index 0) à la plus haute
                        var count = canvasLogic.layerCount()
                        for (var l = 0; l < count; l++) {

                            // Respecte la visibilité
                            if (!canvasLogic.getLayerVisible(l)) continue

                            // Récupère l'offset de la couche
                            var offsetX = canvasLogic.getLayerOffsetX(l)
                            var offsetY = canvasLogic.getLayerOffsetY(l)

                            // Récupère tous les pixels de la couche
                            if (!canvasLogic.isObjectLayer(l)) {
                                var pixels = canvasLogic.getLayerPixels(l)
                                for (var i = 0; i < pixels.length; i++) {
                                    var p = pixels[i]
                                    if (p.alpha === 0) continue
                                    var px = p.x + offsetX
                                    var py = p.y + offsetY
                                    if (px < 0 || py < 0 || px >= canvasLogic.c_width || py >= canvasLogic.c_height) continue
                                    ctx.globalAlpha = p.alpha / 255.0
                                    ctx.fillStyle   = p.color
                                    ctx.fillRect(px * zoomFactor, py * zoomFactor, zoomFactor, zoomFactor)
                                }
                            } else {
                                var objs = canvasLogic.getLayerObjects(l)
                                for (var k = 0; k < objs.length; k++) {
                                    var obj = objs[k]
                                    var ox = (obj.x + offsetX) * zoomFactor
                                    var oy = (obj.y + offsetY) * zoomFactor
                                    var ow = obj.width  * zoomFactor
                                    var oh = obj.height * zoomFactor

                                    ctx.save()
                                    ctx.globalAlpha = 1.0
                                    ctx.translate(ox, oy)
                                    ctx.rotate(obj.rotation * Math.PI / 180)

                                    // Vrai sprite PNG
                                    var spriteUrl = tool.spriteProviderUrl(obj.spriteIndex)
                                    if (obj.spriteIndex >= 0 && providerReady && drawingCanvas.isImageLoaded(spriteUrl)) {
                                        ctx.drawImage(spriteUrl,
                                                      -ow/2, -oh/2, ow, oh)
                                    } else {
                                        ctx.fillStyle = "#44aaff88"
                                        ctx.fillRect(-ow/2, -oh/2, ow, oh)
                                    }

                                    // Contour si sélectionné
                                    if (obj.selected) {
                                        ctx.strokeStyle = "#00d4ff"
                                        ctx.lineWidth   = 2 / zoomFactor
                                        ctx.setLineDash([4 / zoomFactor, 3 / zoomFactor])
                                        ctx.strokeRect(-ow/2, -oh/2, ow, oh)
                                        ctx.setLineDash([])
                                    }
                                    ctx.restore()
                                }
                            }
                        }

                        // Réinitialise l'opacité globale du contexte
                        ctx.globalAlpha = 1.0
                        if (tool.selectToolActive && selectionTool.isRectSelecting()) {
                            ctx.strokeStyle = "#00d4ff"
                            ctx.lineWidth   = 1
                            ctx.setLineDash([5, 3])
                            ctx.strokeRect(
                                selectionTool.getSelRectX() * zoomFactor,
                                selectionTool.getSelRectY() * zoomFactor,
                                selectionTool.getSelRectW() * zoomFactor,
                                selectionTool.getSelRectH() * zoomFactor
                            )
                            ctx.setLineDash([])
                        }
                        // Dessine le rectangle AutoFill (orange pointillé)
                        if (tool.autoFillActive && (autoFillTool.isDrawingRect || autoFillTool.rectW > 0)) {
                            ctx.strokeStyle = "#ffaa44"
                            ctx.lineWidth   = 1
                            ctx.setLineDash([6, 3])
                            ctx.strokeRect(
                                autoFillTool.rectX * zoomFactor,
                                autoFillTool.rectY * zoomFactor,
                                autoFillTool.rectW * zoomFactor,
                                autoFillTool.rectH * zoomFactor
                            )
                            ctx.setLineDash([])
                        }

                        // Prévisualisation des objets AutoFill générés (avant confirmation)
                        if (tool.autoFillActive || autoFillPopup.visible) {
                            var preview = autoFillTool.getGeneratedObjects()
                            for (var pi = 0; pi < preview.length; pi++) {
                                var po = preview[pi]
                                var pox = po.x * zoomFactor
                                var poy = po.y * zoomFactor
                                var spriteUrl = tool.spriteProviderUrl(po.spriteIndex)
                                var pw = (po.width  > 0 ? po.width  : 20) * po.scale * zoomFactor
                                var ph = (po.height > 0 ? po.height : 20) * po.scale * zoomFactor

                                ctx.save()
                                ctx.globalAlpha = 0.7
                                ctx.translate(pox, poy)
                                ctx.rotate(po.rotation * Math.PI / 180)

                                if (po.spriteIndex >= 0 && providerReady && drawingCanvas.isImageLoaded(spriteUrl)) {
                                    ctx.drawImage(spriteUrl, -pw/2, -ph/2, pw, ph)
                                } else {
                                    // Fallback si sprite pas chargé
                                    ctx.fillStyle = "#44aaff"
                                    ctx.fillRect(-pw/2, -ph/2, pw, ph)
                                }
                                ctx.restore()
                            }
                            ctx.globalAlpha = 1.0
                        }
                    }
                }
            }
        }

        // Panneau latéral contenant les outils
        Rectangle {
            id: toolsPanel
            x: 20
            y: 28
            width: 220
            height: 460
            radius: 14
            color: tool.themePanelDark
            border.color: tool.themeBorder
            z: 50

            Flickable {
                anchors.fill: parent
                anchors.margins: 4
                contentHeight: toolbuttoncontainer.implicitHeight + 20
                clip: true

                Column {
                    id: toolbuttoncontainer
                    width: parent.width - 8
                    anchors.horizontalCenter: parent.horizontalCenter
                    anchors.margins: 12
                    spacing: 14

                // Outil actuellement sélectionné
                property int tool_selected: 0

                // Indique si le brush est sélectionné
                property bool brushSelected: true

                // Indique si la gomme est sélectionnée
                property bool eraserSelected: false

                // Forme actuellement sélectionnée pour brush/gomme
                property string selectedShape: "Circle"

                // Bouton Brush
                Rectangle {
                    width: 90
                    height: 32
                    radius: 6
                    color: toolbuttoncontainer.brushSelected ? tool.themeAccent : tool.themePanelMid
                    border.color: tool.themeAccent

                    Text {
                        anchors.centerIn: parent
                        text: "Brush"
                        color: toolbuttoncontainer.brushSelected ? "white" : tool.themeAccent2
                    }

                    MouseArea {
                        anchors.fill: parent
                        onClicked: {
                            toolbuttoncontainer.tool_selected = 0
                            toolbuttoncontainer.brushSelected = true
                            toolbuttoncontainer.eraserSelected = false
                            tool.selectToolActive = false
                            tool.autoFillActive= false
                        }
                    }
                }

                // Bouton Eraser
                Rectangle {
                    width: 90
                    height: 32
                    radius: 6
                    color: toolbuttoncontainer.eraserSelected ? tool.themeAccent : tool.themePanelMid
                    border.color: tool.themeAccent

                    Text {
                        anchors.centerIn: parent
                        text: "Eraser"
                        color: toolbuttoncontainer.eraserSelected ? "white" : tool.themeAccent2
                    }

                    MouseArea {
                        anchors.fill: parent
                        onClicked: {
                            toolbuttoncontainer.tool_selected = 1
                            toolbuttoncontainer.eraserSelected = true
                            toolbuttoncontainer.brushSelected = false
                            tool.selectToolActive = false
                            tool.autoFillActive                = false
                        }
                    }
                }

                //Bouton select
                Rectangle {
                    width: 90; height: 32; radius: 6
                    color: tool.selectToolActive ? tool.themeAccent : tool.themePanelMid
                    border.color: tool.themeAccent

                    Text { anchors.centerIn: parent;
                        text: "Select";
                        color: tool.selectToolActive ? "white" : tool.themeAccent2
                    }

                    MouseArea {
                        anchors.fill: parent
                        onClicked: {
                            toolbuttoncontainer.tool_selected  = 2
                            tool.selectToolActive              = true
                            toolbuttoncontainer.brushSelected  = false
                            toolbuttoncontainer.eraserSelected = false
                            tool.autoFillActive                = false
                        }
                    }
                }

                // Titre de la section forme
                Text {
                    text: "Shape"
                    color: "white"
                    font.bold: true
                }

                // Choix de la forme du brush / de la gomme
                Row {
                    spacing: 12

                    // Bouton forme cercle
                    Rectangle {
                        width: 36
                        height: 36
                        radius: 8
                        color: toolbuttoncontainer.selectedShape === "Circle" ? Qt.darker(tool.themeAccent, 1.3) : tool.themePanelMid
                        border.color: tool.themeAccent
                        border.width: 1

                        Rectangle {
                            width: 16
                            height: 16
                            radius: 8
                            color: "white"
                            anchors.centerIn: parent
                        }

                        MouseArea {
                            anchors.fill: parent
                            onClicked: {
                                toolbuttoncontainer.selectedShape = "Circle"
                                unifiedBrush.set_shape(ToolEnums.Circle)
                                unifiedEraser.set_shape(ToolEnums.Circle)
                            }
                        }
                    }

                    // Bouton forme carré
                    Rectangle {
                        width: 36
                        height: 36
                        radius: 8
                        color: toolbuttoncontainer.selectedShape === "Square" ? Qt.darker(tool.themeAccent, 1.3) : tool.themePanelMid
                        border.color: tool.themeAccent
                        border.width: 1

                        Rectangle {
                            width: 16
                            height: 16
                            color: "white"
                            anchors.centerIn: parent
                        }

                        MouseArea {
                            anchors.fill: parent
                            onClicked: {
                                toolbuttoncontainer.selectedShape = "Square"
                                unifiedBrush.set_shape(ToolEnums.Square)
                                unifiedEraser.set_shape(ToolEnums.Square)
                            }
                        }
                    }

                    // Bouton forme losange
                    Rectangle {
                        width: 36
                        height: 36
                        radius: 8
                        color: toolbuttoncontainer.selectedShape === "Diamond" ? Qt.darker(tool.themeAccent, 1.3) : tool.themePanelMid
                        border.color: tool.themeAccent
                        border.width: 1

                        Rectangle {
                            width: 14
                            height: 14
                            color: "white"
                            anchors.centerIn: parent
                            rotation: 45
                        }

                        MouseArea {
                            anchors.fill: parent
                            onClicked: {
                                toolbuttoncontainer.selectedShape = "Diamond"
                                unifiedBrush.set_shape(ToolEnums.Diamond)
                                unifiedEraser.set_shape(ToolEnums.Diamond)
                            }
                        }
                    }
                }

                // Affichage de la taille actuelle de l'outil
                Text {
                    text: "Taille: " + (Math.round(sizeSlider.value) / ref.projectScale).toFixed(2) + " m"
                    color: "white"
                }

                // Slider de taille du brush/gomme
                Slider {
                    id: sizeSlider
                    from: 1
                    to: 5
                    value: 1
                    width: 160
                    palette.highlight: tool.themeAccent
                    palette.dark: tool.themeBorder

                    onValueChanged: {
                        var s = Math.round(value)
                        unifiedBrush.set_brush_size(s)
                        unifiedEraser.set_brush_size(s)
                    }
                }

                Text {
                    text: "Espacement: " + tool.objectSpacingMeters.toFixed(1) + " m"
                    color: "white"
                    font.pixelSize: 10
                }

                Slider {
                    id: spacingSlider
                    from: 0;
                    to: 20;
                    value: 0;
                    stepSize: 0.5
                    width: parent.width - 12
                    palette.highlight: tool.themeAccent
                    palette.dark: tool.themeBorder
                    anchors.horizontalCenter: parent.horizontalCenter

                    onValueChanged: {
                        tool.objectSpacingMeters = value
                        unifiedBrush.set_spacing(Math.round(value * ref.projectScale))
                    }
                }

                // Affichage de l'opacité du brush
                Text {
                    text: "Brush opacity: " + Math.round(opacitySlider.value)
                    color: "white"
                    visible: toolbuttoncontainer.brushSelected
                }



                // Slider d'opacité du brush
                Slider {
                    id: opacitySlider
                    from: 0
                    to: 255
                    value: 255
                    width: 160
                    palette.highlight: tool.themeAccent
                    palette.dark: tool.themeBorder
                    enabled: toolbuttoncontainer.brushSelected
                    visible: toolbuttoncontainer.brushSelected

                    onValueChanged: unifiedBrush.set_opacity(Math.round(value))
                }

                // Titre section couleur
                Text {
                    text: "Brush color"
                    color: "white"
                    visible: toolbuttoncontainer.brushSelected
                }

                // Palette de couleurs du brush
                Grid {
                    columns: 6
                    spacing: 6
                    visible: toolbuttoncontainer.brushSelected

                    Repeater {
                        model: [
                            "#000000", "#ffffff", "#e63946", "#2a9d8f", "#457b9d", "#f4a261",
                            "#e76f51", "#9b5de5", "#00bbf9", "#00f5d4", "#ffbe0b", "#fb5607"
                        ]

                        delegate: Rectangle {

                            width: 26
                            height: 26
                            radius: 5
                            color: modelData
                            border.color: "white"

                            MouseArea {
                                anchors.fill: parent
                                onClicked: unifiedBrush.set_color(modelData)
                            }
                        }
                    }
                }
                //Bouton de selection
                Column {
                    spacing: 6
                    visible: tool.selectToolActive

                    Rectangle {
                        width: 182; height: 28; radius: 6; color: Qt.darker(tool.themeAccent, 2.0); border.color: Qt.lighter(tool.themeAccent, 1.4)
                        Text { anchors.centerIn: parent; text: "✕ Delete (Del)"; color: "white"; font.pixelSize: 11 }
                        MouseArea { anchors.fill: parent; onClicked: selectionTool.deleteSelected() }
                    }
                    Row {
                        spacing: 6
                        Rectangle {
                            width: 88; height: 28; radius: 6; color: tool.themePanelMid; border.color: tool.themeAccent
                            Text { anchors.centerIn: parent; text: "⎘ Copy"; color: "white"; font.pixelSize: 11 }
                            MouseArea { anchors.fill: parent; onClicked: selectionTool.copySelected() }
                        }
                        Rectangle {
                            width: 88; height: 28; radius: 6; color: tool.themePanelMid; border.color: tool.themeAccent
                            Text { anchors.centerIn: parent; text: "⎗ Paste"; color: "white"; font.pixelSize: 11 }
                            MouseArea { anchors.fill: parent; onClicked: {
                                selectionTool.pasteSelected(tool.pasteOffsetX + 10, tool.pasteOffsetY + 10)
                                tool.pasteOffsetX += 10
                                tool.pasteOffsetY += 10
                            }}
                        }
                    }
                    Row {
                        spacing: 6
                        Rectangle {
                            width: 88; height: 28; radius: 6; color: tool.themePanelMid; border.color: tool.themeAccent2
                            Text { anchors.centerIn: parent; text: "↺ -15°"; color: "white"; font.pixelSize: 11 }
                            MouseArea { anchors.fill: parent; onClicked:
                                selectionTool.rotateSelected(-15, canvasLogic.c_width, canvasLogic.c_height)
                            }
                        }
                        Rectangle {
                            width: 88; height: 28; radius: 6; color: tool.themePanelMid; border.color: tool.themeAccent2
                            Text { anchors.centerIn: parent; text: "↻ +15°"; color: "white"; font.pixelSize: 11 }
                            MouseArea { anchors.fill: parent; onClicked:
                                selectionTool.rotateSelected(15, canvasLogic.c_width, canvasLogic.c_height)
                            }
                        }
                    }
                    Row {
                        spacing: 6
                        Rectangle {
                            width: 88; height: 28; radius: 6; color: tool.themePanelMid; border.color: tool.themeAccent
                            Text { anchors.centerIn: parent; text: "⊖ Shrink"; color: "white"; font.pixelSize: 11 }
                            MouseArea { anchors.fill: parent; onClicked:
                                selectionTool.resizeSelected(1/1.2, canvasLogic.c_width, canvasLogic.c_height)
                            }
                        }
                        Rectangle {
                            width: 88; height: 28; radius: 6; color: tool.themePanelMid; border.color: tool.themeAccent
                            Text { anchors.centerIn: parent; text: "⊕ Grow"; color: "white"; font.pixelSize: 11 }
                            MouseArea { anchors.fill: parent; onClicked:
                                selectionTool.resizeSelected(1.2, canvasLogic.c_width, canvasLogic.c_height)
                            }
                        }
                    }
                }

                //Bouton Autofill
                Rectangle {
                    width: 90; height: 32; radius: 6
                    visible: canvasLogic.isObjectLayer(activeLayerIndexLocal)
                    color: tool.autoFillActive ? tool.themeAccent : tool.themePanelMid
                    border.color: tool.themeAccent

                    Text {
                        anchors.centerIn: parent
                        text: "AutoFill"
                        color: tool.autoFillActive ? "white" : tool.themeAccent2
                    }

                    MouseArea {
                        anchors.fill: parent
                        onClicked: {
                            toolbuttoncontainer.tool_selected  = 3
                            tool.autoFillActive                = true
                            tool.selectToolActive              = false
                            toolbuttoncontainer.brushSelected  = false
                            toolbuttoncontainer.eraserSelected = false
                        }
                    }
                }
            }

            }
        }

        // Panneau montrant les spirtes disponibles
        Rectangle {
            id: spritePanel
            visible: true
            anchors.horizontalCenter: toolsPanel.horizontalCenter
            anchors.top: toolsPanel.bottom
            anchors.margins: 30
            width: toolsPanel.width
            height: Math.min(260, tool.height - toolsPanel.height - toolsPanel.y - layerBar.height - 60)
            color: tool.themePanelDark
            radius: 14
            border.color: tool.themeBorder

            Component.onCompleted: {

                // Charge d'abord les sprites de base
                canvasLogic.load_image_objects("res/sprites")

                // Connecte le provider au canvas
                imageObjectProvider.set_canvas_instance(canvasLogic)

                // Le provider est maintenant prêt
                providerReady = true

                // Recharge ensuite les sprites importés du projet
                var sprites = ref.openedSprites

                for (var spriteKey in sprites) {
                    var s = sprites[spriteKey]

                    var localIndex = canvasLogic.importSpriteFromBase64AtIndex(
                        parseInt(spriteKey),
                        s.image_base64,
                        s.file_name
                    )

                    if (localIndex >= 0) {
                        drawingCanvas.loadImage(tool.spriteProviderUrl(localIndex))
                    }
                }

                // Recharge toutes les URLs d'images
                tool.preloadSpriteUrls()

                // Refresh de la grille des sprites
                spriteRepeater.model = 0
                spriteRepeater.model = canvasLogic.get_objects_length()
            }

            Column {
                anchors.fill: parent
                anchors.margins: 6
                spacing: 4

                Text {
                    text: "Sprites (" + tool.selectedSpriteIndices.length + " sélectionné(s))"
                    color: "white"
                    font.bold: true
                    font.pixelSize: 11
                    anchors.horizontalCenter: parent.horizontalCenter
                }

                Rectangle {
                    width: parent.width
                    height: 160
                    color: "transparent"
                    clip: true

                    Flickable {
                        anchors.fill: parent
                        contentHeight: spriteGrid.implicitHeight
                        clip: true
                        ScrollBar.vertical: ScrollBar { policy: ScrollBar.AsNeeded }

                        Grid {
                            id: spriteGrid
                            width: parent.width - 8
                            columns: 4
                            spacing: 4

                            Repeater {
                                id: spriteRepeater
                                model: providerReady ? canvasLogic.get_objects_length() : 0

                                Rectangle {
                                    id: spriteCell
                                    property bool isSelected: tool.selectedSpriteIndices.indexOf(index) !== -1
                                    width: (spriteGrid.width / 4) - 4
                                    height: (spriteGrid.width / 4) - 4
                                    border.color: isSelected ? "#00d4ff" : "#3a4055"
                                    border.width: isSelected ? 2 : 1
                                    color: isSelected ? "#1a3a4a" : (spriteHover.containsMouse ? "#5a5a5a" : "#272d3f")
                                    radius: 4

                                    Image {
                                        source: providerReady ? "image://imageObjectProvider/" + index : ""
                                        anchors.centerIn: parent
                                        width: parent.width - 6
                                        height: parent.height - 6
                                        fillMode: Image.PreserveAspectFit
                                        // Important : cache: true pour que ctx.drawImage fonctionne
                                        cache: true
                                    }

                                    MouseArea {
                                        id: spriteHover
                                        anchors.fill: parent
                                        hoverEnabled: true
                                        onClicked: (mouse) => {
                                            var tmp = tool.selectedSpriteIndices.slice()
                                            var idx = tmp.indexOf(index)
                                            if (mouse.modifiers & Qt.ControlModifier) {
                                                // Ctrl+clic : toggle dans la sélection multiple
                                                if (idx !== -1) tmp.splice(idx, 1)
                                                else            tmp.push(index)
                                            } else {
                                                // Clic simple : sélection unique, désélectionne si déjà seul sélectionné
                                                tmp = (idx !== -1 && tmp.length === 1) ? [] : [index]
                                            }
                                            tool.selectedSpriteIndices = tmp
                                            tool.selectedSpriteIndex = tmp.length > 0 ? tmp[tmp.length - 1] : -1
                                            // Synchronise avec ObjectBrush
                                            unifiedBrush.set_selectedSpriteIndices(tmp)
                                        }
                                    }
                                }
                            }
                        }
                    }
                }


                Rectangle {
                    width: parent.width - 12
                    height: 28
                    radius: 6
                    color: importHover.containsMouse ? Qt.lighter(tool.themePanelMid, 1.4) : tool.themePanelMid
                    border.color: tool.themeAccent2
                    anchors.horizontalCenter: parent.horizontalCenter
                    Text {
                        anchors.centerIn: parent
                        text: "+ Importer PNG"
                        color: tool.themeAccent2
                        font.pixelSize: 11
                    }
                    MouseArea {
                        id: importHover
                        anchors.fill: parent
                        hoverEnabled: true
                        onClicked: fileDialog.open()
                    }
                }
            }
        }

        FileDialog {
            id: fileDialog
            title: "Importer un sprite PNG"
            nameFilters: ["Images PNG (*.png)"]
            onAccepted: {
                var path = selectedFile.toString().replace("file://", "")
                ref.broadcastSprite(path)
            }
        }

        MessageDialog {

            id: importErrorDialog
            title: "Import impossible"
            text: ""
        }


    }

    // Gestion de la molette souris pour zoom ou taille d'outil
    WheelHandler {

        target: null
        acceptedDevices: PointerDevice.Mouse | PointerDevice.TouchPad

        onWheel: function(event) {
            // Si Shift est maintenu : la molette change la taille de l'outil
            if (event.modifiers & Qt.ShiftModifier) {
                var step = event.angleDelta.y > 0 ? 1 : -1
                var newSize = unifiedBrush.get_brush_size() + step

                // Empêche de sortir des bornes de taille
                if (newSize < 1)
                    newSize = 1
                if (newSize > 20)
                    newSize = 20

                // Applique la nouvelle taille aux deux outils
                unifiedBrush.set_brush_size(newSize)
                unifiedEraser.set_brush_size(newSize)


                // Met à jour le slider
                sizeSlider.value = newSize

                event.accepted = true
                return
            }

            // Sinon : la molette change le zoom si la souris n'est pas sur le chat
            if(!chatboxmousearea.containsMouse){
                var delta = event.angleDelta.y > 0 ? zoomStep : -zoomStep
                zoomFactor = Math.max(zoomMin, Math.min(zoomMax, zoomFactor + delta))

                // Redessine avec le nouveau zoom
                drawingCanvas.requestPaint()
                event.accepted = true
            }
        }
    }



    // Barre du bas qui contient la gestion des layers
    Rectangle {
        id: layerBar
        anchors.bottom: parent.bottom
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.bottomMargin: 24
        height: 90

        // Largeur adaptative de la barre selon le contenu et la taille de la fenêtre
        width: Math.min(tool.width - toolsPanel.width - 80, 700)

        color: tool.themePanelDark
        radius: 12
        border.color: tool.themeBorder
        z: 999

        Rectangle { //ce rectangle apparait quand on veut ajouter une couche et on clique sur le bouton "+"
            id: layerChoice
            visible: false
            anchors.bottom: layerRow.top
            anchors.margins: 12
            width:100
            height:50
            color: tool.themePanelDark

            Rectangle { //le bouton pour ajouter une couche pixel
                id: addPixelLayerBtn
                anchors.left: parent.left
                anchors.top: parent.top
                anchors.bottom: parent.bottom
                width: parent.width * 1/2 - 2
                height: parent.height * 5/6
                color: addPixelLayerBtnArea.containsMouse ? Qt.lighter(tool.themePanelMid, 1.4) : tool.themePanelMid

                Text {
                    text: "Pixel"
                    anchors.verticalCenter: parent.verticalCenter
                    anchors.horizontalCenter: parent.horizontalCenter
                    color: "white"
                    font.pixelSize: 10
                }

                MouseArea {
                    id: addPixelLayerBtnArea
                    anchors.fill: parent
                    onClicked: {
                        if (creatingLayer)
                            return

                        creatingLayer = true

                        var newLayerName = "Pixel Layer " + (layersCountLocal + 1)
                        var id = ref.createLayer(newLayerName, true)

                        if (id >= 0) {
                            ref.set_layerId(id)
                        }

                        creatingLayer = false
                        layerChoice.visible = false
                    }
                }
            }

            Rectangle { //le bouton pour ajouter une couche objet
                id: addObjectLayerBtn
                anchors.right: parent.right
                anchors.top: parent.top
                anchors.bottom: parent.bottom
                width: parent.width * 1/2 - 2
                height: parent.height * 5/6
                color: addObjectLayerBtnArea.containsMouse ? Qt.lighter(tool.themePanelMid, 1.4) : tool.themePanelMid

                Text {
                    text: "Object"
                    anchors.verticalCenter: parent.verticalCenter
                    anchors.horizontalCenter: parent.horizontalCenter
                    color: "white"
                    font.pixelSize: 10
                }

                MouseArea{
                    id: addObjectLayerBtnArea
                    anchors.fill: parent

                    onClicked: {
                        if (creatingLayer) return
                        creatingLayer = true
                        var newLayerName = "Object Layer " + (layersCountLocal + 1)
                        var id = ref.createLayer(newLayerName, false)
                        if (id >= 0) {
                            ref.set_layerId(id)
                        }
                        creatingLayer = false
                        layerChoice.visible = false
                    }
                }
            }
        }

        Row {
            id: layerRow
            anchors.centerIn: parent
            spacing: 8

            // Bouton ajout de layer
            Rectangle {
                width: 42
                height: 52
                radius: 8
                color: addLayerMouse.containsMouse ? Qt.lighter(tool.themePanelMid, 1.3) : tool.themePanelMid
                border.color: tool.themeAccent
                anchors.verticalCenter: parent.verticalCenter

                Text {
                    anchors.centerIn: parent
                    text: "+"
                    color: tool.themeAccent2
                    font.pixelSize: 24
                    font.bold: true
                }

                MouseArea {
                    id: addLayerMouse
                    anchors.fill: parent
                    hoverEnabled: true
                    onClicked: layerChoice.visible = true //quand on click on veut afficher la boîte de choix entre couche pixel/objet
                }
            }

            // Séparateur vertical
            Rectangle {
                width: 1
                height: 50
                color: tool.themeBorder
                anchors.verticalCenter: parent.verticalCenter
            }

            // Bouton MOVE pour déplacer une couche par drag
            Rectangle {
                width: 50; height: 70; radius: 8
                color: movetool ? Qt.darker(tool.themeAccent, 1.5) : (moveMouse.containsMouse ? Qt.lighter(tool.themePanelMid, 1.3) : tool.themePanelMid)
                border.color: movetool ? tool.themeAccent : tool.themeBorder
                anchors.verticalCenter: parent.verticalCenter

                Text {
                    anchors.centerIn: parent
                    text: "✥"
                    color:tool.themeAccent2
                    font.pixelSize: 24
                    font.bold: true
                }

                MouseArea {
                    id: moveMouse
                    anchors.fill: parent
                    hoverEnabled: true
                    onClicked: {
                        movetool = !movetool
                    }
                }
            }

            // Liste horizontale des couches
            Rectangle { width: 1; height: 70; color: "#3a4055"; anchors.verticalCenter: parent.verticalCenter }

            ListView {
                id: layerListView

                // Largeur et hauteur de la barre des couches
                width: Math.min(layerBar.width - 130, layersCountLocal * 158)
                height: 80

                // Affichage horizontal des cartes de couches
                orientation: ListView.Horizontal
                spacing: 6
                anchors.verticalCenter: parent.verticalCenter

                // Coupe ce qui dépasse visuellement
                clip: true

                // On garde les delegates distincts
                reuseItems: false

                // IMPORTANT :
                // le modèle n'est plus le nombre de couches,
                // mais bien la liste des ids des couches.
                // Comme ça, si l'ordre change, l'affichage suit.
                model: layerIdsRef

                // Autorise le scroll horizontal si besoin
                interactive: true
                boundsBehavior: Flickable.StopAtBounds

                // Scrollbar horizontale si le contenu déborde
                ScrollBar.horizontal: ScrollBar {
                    policy: ScrollBar.AsNeeded
                }

                // Tableau local des ids réseau des couches
                // Il reflète tool.layerIds
                property var layerIdsRef: tool.layerIds

                // Index local de la couche active
                property int activeLayerIndexRef: tool.activeLayerIndexLocal

                // Delegate = une carte visuelle représentant une couche
                delegate: Rectangle {
                    id: layerDelegate

                    width: 150
                    height: 72
                    radius: 8

                    // Index visuel courant dans la ListView
                    property int layerIndex: index

                    // Couche active ou non
                    property bool isActive: layerListView.activeLayerIndexRef === layerIndex

                    // Ces propriétés restent en cache local dans le delegate.
                    // Elles sont mises à jour manuellement lors des changements distants.
                    property bool layerVisible: canvasLogic.getLayerVisible(layerIndex)
                    property bool layerLocked: canvasLogic.getLayerLocked(layerIndex)
                    property string layerName: canvasLogic.getLayerName(layerIndex)

                    // Indique si on est en train de renommer cette couche
                    property bool renaming: false

                    // Style de la carte selon qu'elle est active ou non
                    property bool isObjectType: canvasLogic.isObjectLayer(layerIndex)
                    color: isActive ? (isObjectType ? Qt.darker("#ffaa44", 2.0) : Qt.darker(tool.themeAccent, 2.0))
                                    : (isObjectType ? Qt.darker("#ffaa44", 3.0) : tool.themePanelMid)
                    border.color: isActive ? (isObjectType ? "#ffaa44" : tool.themeAccent)
                                           : (isObjectType ? Qt.lighter("#ffaa44", 0.7) : tool.themeBorder)
                    border.width: isActive ? 2 : 1

                    // Sélection de la couche au clic
                    TapHandler {
                        onTapped: {
                            canvasLogic.setActiveLayer(layerIndex)

                            // Synchronise aussi l'id de couche actif côté réseau
                            if (layerIndex >= 0 && layerIndex < layerListView.layerIdsRef.length)
                                ref.set_layerId(layerListView.layerIdsRef[layerIndex])
                        }
                    }

                    Column {
                        anchors.fill: parent
                        anchors.margins: 6
                        spacing: 6

                        // Ligne du haut : flèche gauche, nom, flèche droite
                        Row {
                            width: parent.width
                            height: 24
                            spacing: 6

                            // Bouton déplacer vers le haut
                            Rectangle {
                                width: 24
                                height: 24
                                radius: 4
                                color: upMouse.containsMouse ? Qt.lighter(tool.themeBorder, 1.4) : tool.themeBorder

                                Text {
                                    anchors.centerIn: parent
                                    text: "◀"
                                    color: tool.themeAccent2
                                    font.pixelSize: 11
                                }

                                MouseArea {
                                    id: upMouse
                                    anchors.fill: parent
                                    hoverEnabled: true

                                    onClicked: {
                                        if (layerIndex <= 0)
                                            return

                                        var movedLayerId = layerListView.layerIdsRef[layerIndex]
                                        ref.moveLayer(movedLayerId, "left")

                                    }
                                }
                            }

                            // Zone du nom de couche
                            Rectangle {
                                id: nameRect
                                width: parent.width - 60
                                height: 24
                                radius: 4
                                color: layerDelegate.renaming ? "#1a1a1a" : "transparent"
                                border.color: layerDelegate.renaming ? "#9DAEE0" : "transparent"

                                TextInput {
                                    id: nameInput
                                    anchors.fill: parent
                                    anchors.margins: 3
                                    text: layerDelegate.layerName
                                    color: "white"
                                    font.pixelSize: 11
                                    font.bold: isActive
                                    readOnly: !layerDelegate.renaming
                                    clip: true
                                    selectByMouse: true

                                    // Valider renommage avec Entrée
                                    Keys.onReturnPressed: {

                                        var newName = text

                                        // Envoie le renommage au backend
                                        var layerId = layerListView.layerIdsRef[layerIndex]
                                        ref.renameLayer(layerId, newName)

                                        layerDelegate.renaming = false
                                        rootItem.forceActiveFocus()
                                    }

                                    // Annuler avec Escape
                                    Keys.onEscapePressed: {
                                        text = layerDelegate.layerName
                                        layerDelegate.renaming = false
                                        rootItem.forceActiveFocus()
                                    }

                                    // Valider quand l'édition se termine
                                    onEditingFinished: {
                                        if (layerDelegate.renaming) {
                                            var newName = text

                                            var layerId = layerListView.layerIdsRef[layerIndex]
                                            ref.renameLayer(layerId, newName)

                                            layerDelegate.renaming = false
                                            rootItem.forceActiveFocus()
                                        }
                                    }
                                }

                                // Double clic sur le nom = mode renommage
                                MouseArea {
                                    anchors.fill: parent
                                    propagateComposedEvents: true

                                    onDoubleClicked: (mouse) => {
                                        layerDelegate.renaming = true
                                        nameInput.forceActiveFocus()
                                        nameInput.selectAll()
                                        mouse.accepted = true
                                    }

                                    // Le clic simple traverse pour permettre la sélection
                                    onClicked: (mouse) => {
                                        mouse.accepted = false
                                    }
                                }
                            }

                            // Bouton déplacer vers le bas
                            Rectangle {
                                width: 24
                                height: 24
                                radius: 4
                                color: downMouse.containsMouse ? "#5a5a5a" : "#3a4055"

                                Text {
                                    anchors.centerIn: parent
                                    text: "▶"
                                    color: "#9DAEE0"
                                    font.pixelSize: 11
                                }

                                MouseArea {
                                    id: downMouse
                                    anchors.fill: parent
                                    hoverEnabled: true

                                    onClicked: {
                                        if (layerIndex >= layerListView.layerIdsRef.length - 1)
                                            return

                                        var movedLayerId = layerListView.layerIdsRef[layerIndex]
                                        ref.moveLayer(movedLayerId, "right")

                                    }
                                }
                            }
                        }

                        // Ligne du bas : visibilité, verrou, suppression
                        Row {
                            anchors.horizontalCenter: parent.horizontalCenter
                            spacing: 4

                            // Bouton visibilité
                            Rectangle {
                                width: 42
                                height: 18
                                radius: 3
                                color: layerVisible ? Qt.darker(tool.themeAccent, 1.3) : Qt.darker("#cc3333", 1.2)

                                Text {
                                    anchors.centerIn: parent
                                    text: layerVisible ? "👁 On" : "👁 Off"
                                    color: "white"
                                    font.pixelSize: 9
                                }

                                MouseArea {
                                    anchors.fill: parent
                                    onClicked: {
                                        var newVal = !canvasLogic.getLayerVisible(layerIndex)

                                        // Envoi réseau
                                        var layerId = layerListView.layerIdsRef[layerIndex]
                                        ref.setLayerVisibility(layerId, newVal)

                                    }
                                }
                            }

                            // Bouton verrouillage
                            Rectangle {
                                width: 42
                                height: 18
                                radius: 3
                                color: layerLocked ? Qt.darker(tool.themeAccent2, 1.5) : tool.themePanelMid

                                Text {
                                    anchors.centerIn: parent
                                    text: layerLocked ? "🔒 On" : "🔓 Off"
                                    color: "white"
                                    font.pixelSize: 9
                                }

                                MouseArea {
                                    anchors.fill: parent
                                    onClicked: {
                                        var currentVal = layerDelegate.layerLocked
                                        var newVal = !currentVal

                                        // Envoi réseau
                                        var layerId = layerListView.layerIdsRef[layerIndex]

                                        ref.setLayerLocked(layerId, newVal)

                                    }
                                }
                            }

                            // Bouton suppression
                            Rectangle {
                                width: 18
                                height: 18
                                radius: 3
                                color: delMouse.containsMouse ? "#cc2222" : "#772222"

                                Text {
                                    anchors.centerIn: parent
                                    text: "✕"
                                    color: "white"
                                    font.pixelSize: 8
                                }

                                MouseArea {
                                    id: delMouse
                                    anchors.fill: parent
                                    hoverEnabled: true

                                    onClicked: {
                                        // On évite de supprimer s'il ne reste qu'une couche
                                        if (canvasLogic.layerCount() > 1
                                                && layerIndex >= 0
                                                && layerIndex < layerListView.layerIdsRef.length) {
                                            var idToDelete = layerListView.layerIdsRef[layerIndex]

                                            // Suppression côté backend via l'id réseau
                                            if (idToDelete !== undefined && idToDelete > 0)
                                                ref.deleteLayer(idToDelete)
                                        }
                                    }
                                }
                            }
                        }

                        Text {
                               text: isObjectType ? "⬡ Objet" : "⬛ Pixel"
                               color: isObjectType ? "#ffaa44" : "#9DAEE0"
                               font.pixelSize: 8
                               anchors.horizontalCenter: parent.horizontalCenter
                           }
                    }
                }
            }
        }
    }

    // Affichage de l'échelle du projet en bas à droite
    Rectangle {
        anchors.bottom: parent.bottom
        anchors.right: parent.right
        anchors.margins: 20
        width: 78
        height: 36
        color: tool.themePanelDark
        border.color: tool.themeBorder
        border.width: 1
        radius: 8
        z: 10

        Text {
            anchors.centerIn: parent
            text: Math.round(ref.projectScale * zoomFactor) + " px/m"
            color: "#9DAEE0"
            font.pointSize: 11
            font.bold: true
        }
    }

    Text { //texte qui montre le compte actuellement connecté
        text: qsTr("Connected as: " + ref.get_local_user_name())
        color: "#9DAEE0"
        font.pointSize: 7
        font.italic: true
        anchors.bottom: minimap.top
        anchors.right: minimap.right
        anchors.margins: 5
    }

    // Mini carte / aperçu global du canvas
    MiniMap {
        id: minimap

        anchors.top: parent.top
        anchors.right: parent.right
        anchors.topMargin: 30
        anchors.rightMargin: 40

        z: 1000

        sourceItem: canvasContainer
        flickable: flickable
        zoomFactor: tool.zoomFactor
        themeAccent: tool.themeAccent
        themePanelDark: tool.themePanelDark
        themeBorder: tool.themeBorder
    }
    ChatBox {
        id: chatbox
        anchors.bottom: parent.bottom
        x: tool.width - chatbox.width - 30
        anchors.bottomMargin: 125

        MouseArea{
            id: chatboxmousearea
            anchors.fill: chatbox
            hoverEnabled: true
            acceptedButtons: Qt.NoButton //permet de ne pas capter des clicks ou autre
            z: 1000
        }
    }

    Component.onCompleted: {
        // Donne le focus à l'item racine
        rootItem.forceActiveFocus()

        // Relie les outils au canvas
        unifiedBrush.set_canvas(canvasLogic)
        unifiedEraser.set_canvas(canvasLogic)
        selectionTool.set_canvas(canvasLogic)
    }
}
