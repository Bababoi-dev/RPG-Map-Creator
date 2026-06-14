// Import des modules Qt nécessaires
import QtQuick 2.15               // Module de base pour les éléments Qt Quick
import QtQuick.Controls 2.15      // Fournit les composants UI standard (Button, Dialog, etc.)
import QtQuick.Layouts 1.15       // Fournit les layouts comme RowLayout et ColumnLayout
import RPG_CREATOR 1.0 // Lien entre le QML el C++
import QtQuick.Dialogs

// Définition de la fenêtre principale de l'application
ApplicationWindow {
    id: projectListId             // L'identifiant de la fenêtre
    visible: true                 // La fenêtre est visible au lancement
    width: 800                    // Largeur initiale
    height: 500                   // Hauteur initiale
    title: "Project Manager"      // Titre affiché dans la barre de fenêtre
    color: "#1a2a1a"

    property int selectedIndex: -1 // Indice du projet sélectionné dans la liste (-1 si aucun projet n'est sélectionné)
    property alias backendObj: backend //pour accèder à backend dans tool_main
    property string currentShareCode: "---"
    property var sharedSocketHolder: null
    property var menuRef: null
    property string currentUsername: ""
    property int managedProjectId: -1
    property string manageStatusText: ""
    property bool isOwnerOfSelected: selectedIndex !== -1 && backend.projectRoles[selectedIndex] === "owner"

    Component.onCompleted: {
        backend.askForProjects();
    }

    ButtonFunction {
        id: backend
        sock: sharedSocketHolder ? sharedSocketHolder.sock : null
        local_user_name: currentUsername
    }

    Image {
        anchors.fill: parent
        source: "qrc:/res/images/lobby_wallpaper_1920x1080.png"
        fillMode: Image.PreserveAspectCrop
    }

    //  Layout principal horizontal : sépare la liste de projets et les boutons
    RowLayout {
        anchors.fill: parent       // Remplit toute la fenêtre
        anchors.margins: 30        // Marges autour du layout
        spacing: 40                // Espace entre les enfants (liste et boutons)

        //  Colonne pour la liste des projets
        Rectangle {
            Layout.preferredWidth: parent.width * 0.5   // Prend la moitié de la largeur du parent
            Layout.fillHeight: true                     // Remplit toute la hauteur disponible
            color: Qt.rgba(0.12, 0.23, 0.12, 0.82)
            border.color: "#4A7A3A"
            border.width: 1
            radius: 10                                  // Coins arrondis

            // Layout vertical interne pour le titre et la liste
            ColumnLayout {
                anchors.fill: parent
                anchors.margins: 15
                spacing: 15

                // Titre de la liste
                Text {
                    text: "Projects : "
                    font.bold: true
                    font.pointSize: 16
                    color: "#D4E8C8"
                }

                // Liste de projets
                ListView {
                    id: projectListView
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    model: backend.projectVector  // Modèle de données provenant de C++ (un vecteur de projets)

                    // Définition de l'apparence de chaque élément
                    delegate: Button {
                        text: modelData         // Nom du projet
                        width: parent.width
                        height: 45

                        // Définition du fond du bouton selon si l'élément est sélectionné
                        background: Rectangle {
                            color: ListView.isCurrentItem ? "#3a5e3a" : "#263d26"
                            border.color: ListView.isCurrentItem ? "#8AB86A" : "#4A7A3A"
                            border.width: 1
                            radius: 5
                        }
                        contentItem: Text {
                            text: parent.text
                            color: "#D4E8C8"
                            anchors.centerIn: parent
                        }

                        // Action lors du clic : sélectionne l'élément dans la liste
                        onClicked: {
                            projectListView.currentIndex = index  // Marque l'élément comme courant
                            selectedIndex = index                 // Sauvegarde l'indice dans la propriété globale
                        }
                    }
                }
            }
        }

        //  Colonne pour les boutons d'action
        ColumnLayout {
            spacing: 20

            // Ligne Create + Import
            RowLayout {
                spacing: 10

                Button {
                    text: "Create"
                    Layout.preferredWidth: 75

                    background: Rectangle {
                        color: parent.hovered ? "#3a5e3a" : "#263d26"
                        border.color: "#8AB86A"
                        border.width: 1
                        radius: 8
                    }
                    contentItem: Text {
                        text: parent.text
                        color: "#D4E8C8"
                        anchors.centerIn: parent
                    }

                    onClicked: createDialog.open()
                }

                Button {
                    text: "Import"
                    Layout.preferredWidth: 75

                    background: Rectangle {
                        color: parent.hovered ? "#3a5e3a" : "#263d26"
                        border.color: "#8AB86A"
                        border.width: 1
                        radius: 8
                    }
                    contentItem: Text {
                        text: parent.text
                        color: "#D4E8C8"
                        anchors.centerIn: parent
                    }

                    onClicked: importFileDialog.open()
                }
            }

            // Ligne Open + Delete
            RowLayout {
                spacing: 10

                Button {
                    text: "Open"
                    enabled: selectedIndex !== -1
                    Layout.preferredWidth: 75

                    background: Rectangle {
                        color: parent.enabled ? (parent.hovered ? "#3a5e3a" : "#263d26") : "#1a2a1a"
                        border.color: parent.enabled ? "#8AB86A" : "#4A7A3A"
                        border.width: 1
                        radius: 8
                    }
                    contentItem: Text {
                        text: parent.text
                        color: parent.enabled ? "#D4E8C8" : "#4A7A3A"
                        anchors.centerIn: parent
                    }

                    onClicked: {
                        var projectId = backend.projectIds[selectedIndex]
                        if (backend.openProject(projectId)) {
                            if (menuRef) {
                                menuRef.passCallForCreation("../tool/tool_main.qml", backendObj)
                            }
                            projectListId.close()
                        }
                    }
                }

                Button {
                    text: "Delete"
                    enabled: isOwnerOfSelected
                    Layout.preferredWidth: 75

                    background: Rectangle {
                        color: parent.enabled ? (parent.hovered ? "#3a5e3a" : "#263d26") : "#1a2a1a"
                        border.color: parent.enabled ? "#8AB86A" : "#4A7A3A"
                        border.width: 1
                        radius: 8
                    }
                    contentItem: Text {
                        text: parent.text
                        color: parent.enabled ? "#D4E8C8" : "#4A7A3A"
                        anchors.centerIn: parent
                    }

                    onClicked: {
                        backend.deleteProject(backend.projectIds[selectedIndex])
                        projectListView.currentIndex = -1
                        selectedIndex = -1
                    }
                }
            }

            // Ligne Share + Manage
            RowLayout {
                spacing: 10

                Button {
                    text: "Share"
                    enabled: isOwnerOfSelected
                    Layout.preferredWidth: 75

                    background: Rectangle {
                        color: parent.enabled ? (parent.hovered ? "#3a5e3a" : "#263d26") : "#1a2a1a"
                        border.color: parent.enabled ? "#8AB86A" : "#4A7A3A"
                        border.width: 1
                        radius: 8
                    }
                    contentItem: Text {
                        text: parent.text
                        color: parent.enabled ? "#D4E8C8" : "#4A7A3A"
                        anchors.centerIn: parent
                    }

                    onClicked: {
                        currentShareCode = backend.shareProject(backend.projectIds[selectedIndex])
                        shareDialog.open()
                    }
                }

                Button {
                    text: "Manage"
                    enabled: isOwnerOfSelected
                    Layout.preferredWidth: 75

                    background: Rectangle {
                        color: parent.enabled ? (parent.hovered ? "#3a5e3a" : "#263d26") : "#1a2a1a"
                        border.color: parent.enabled ? "#8AB86A" : "#4A7A3A"
                        border.width: 1
                        radius: 8
                    }
                    contentItem: Text {
                        text: parent.text
                        color: parent.enabled ? "#D4E8C8" : "#4A7A3A"
                        anchors.centerIn: parent
                    }

                    onClicked: {
                        managedProjectId = backend.projectIds[selectedIndex]
                        backend.manageProject(managedProjectId)
                        manageStatusText = backend.projectUsers.length === 0 ? "No members available or access denied." : ""
                        manageDialog.open()
                    }
                }
            }

            // Ligne Rename + Duplicate
            RowLayout {
                spacing: 10

                Button {
                    text: "Rename"
                    enabled: isOwnerOfSelected
                    Layout.preferredWidth: 75

                    background: Rectangle {
                        color: parent.enabled ? (parent.hovered ? "#3a5e3a" : "#263d26") : "#1a2a1a"
                        border.color: parent.enabled ? "#8AB86A" : "#4A7A3A"
                        border.width: 1
                        radius: 8
                    }
                    contentItem: Text {
                        text: parent.text
                        color: parent.enabled ? "#D4E8C8" : "#4A7A3A"
                        anchors.centerIn: parent
                    }

                    onClicked: renameDialog.open()
                }

                Button {
                    text: "Duplicate"
                    enabled: selectedIndex !== -1
                    Layout.preferredWidth: 75

                    background: Rectangle {
                        color: parent.enabled ? (parent.hovered ? "#3a5e3a" : "#263d26") : "#1a2a1a"
                        border.color: parent.enabled ? "#8AB86A" : "#4A7A3A"
                        border.width: 1
                        radius: 8
                    }
                    contentItem: Text {
                        text: parent.text
                        color: parent.enabled ? "#D4E8C8" : "#4A7A3A"
                        anchors.centerIn: parent
                    }

                    onClicked: duplicateDialog.open()
                }
            }

            // Ligne Export + Quit
            RowLayout {
                spacing: 10

                Button {
                    text: "Export"
                    enabled: selectedIndex !== -1
                    Layout.preferredWidth: 75

                    background: Rectangle {
                        color: parent.enabled ? (parent.hovered ? "#3a5e3a" : "#263d26") : "#1a2a1a"
                        border.color: parent.enabled ? "#8AB86A" : "#4A7A3A"
                        border.width: 1
                        radius: 8
                    }
                    contentItem: Text {
                        text: parent.text
                        color: parent.enabled ? "#D4E8C8" : "#4A7A3A"
                        anchors.centerIn: parent
                    }

                    onClicked: exportDialog.open()
                }

                Button {
                    text: "Quit"
                    enabled: selectedIndex !== -1 && !isOwnerOfSelected
                    Layout.preferredWidth: 75

                    background: Rectangle {
                        color: parent.enabled ? (parent.hovered ? "#3a5e3a" : "#263d26") : "#1a2a1a"
                        border.color: parent.enabled ? "#8AB86A" : "#4A7A3A"
                        border.width: 1
                        radius: 8
                    }
                    contentItem: Text {
                        text: parent.text
                        color: parent.enabled ? "#D4E8C8" : "#4A7A3A"
                        anchors.centerIn: parent
                    }

                    onClicked: {
                        backend.quitProject(backend.projectIds[selectedIndex])
                        projectListView.currentIndex = -1
                        backend.askForProjects()
                    }
                }
            }

            // Section "Enter code"
            ColumnLayout {
                spacing: 5

                Text {
                    text: "Enter code :"
                    font.pointSize: 9
                    color: "#D4E8C8"
                }

                RowLayout {
                    spacing: 5

                    TextField {
                        id: codeField
                        background: Rectangle {
                            color: "#263d26"
                            border.color: "#8AB86A"
                            border.width: 1
                            radius: 6
                        }
                        color: "#D4E8C8"
                        placeholderTextColor: "#4A7A3A"
                        placeholderText: "abc-..."
                        Layout.preferredWidth: 85
                        Layout.preferredHeight: 30
                    }

                    Button {
                        text: "OK"
                        Layout.preferredWidth: 30
                        Layout.preferredHeight: 30

                        background: Rectangle {
                            color: parent.hovered ? "#3a5e3a" : "#263d26"
                            border.color: "#8AB86A"
                            border.width: 1
                            radius: 8
                        }
                        contentItem: Text {
                            text: parent.text
                            color: "#D4E8C8"
                            anchors.centerIn: parent
                        }

                        onClicked: {
                            if (codeField.text.length > 0) {
                                backend.joinProject(codeField.text)
                                codeField.text = ""
                                backend.askForProjects()
                            }
                        }
                    }
                }
            }
        }
    }

    // Fenêtre de dialogue pour créer un nouveau projet
    Dialog {
        id: createDialog
        background: Rectangle {
            color: "#1e3a1e"
            border.color: "#4A7A3A"
            border.width: 1
            radius: 12
        }
        modal: true
        width: 350
        title: "Create New Project"

        ColumnLayout {
            anchors.fill: parent
            spacing: 10
            anchors.margins: 15

            // Nom du projet
            Label { text: "Project Name"; color: "#D4E8C8" }
            TextField {
                id: nameField
                placeholderText: "Enter project name"
                background: Rectangle {
                    color: "#263d26"
                    border.color: "#8AB86A"
                    border.width: 1
                    radius: 6
                }
                color: "#D4E8C8"
                placeholderTextColor: "#4A7A3A"
            }

            // Propriétaire du projet
            Label { text: "Titulaire"; color: "#D4E8C8" }
            Text {
                text: currentUsername
                color: "#8AB86A"
                font.bold: true
            }

            // Largeur du projet
            Label { text: "Width"; color: "#D4E8C8" }
            SpinBox {
                id: widthSpin
                from: 100
                to: 2000
                value: 800
                palette.button: "#263d26"
                palette.buttonText: "#D4E8C8"
                palette.base: "#1e3a1e"
                palette.text: "#D4E8C8"
                palette.highlight: "#8AB86A"
            }

            // Hauteur du projet
            Label { text: "Height"; color: "#D4E8C8" }
            SpinBox {
                id: heightSpin
                from: 100
                to: 2000
                value: 600
                palette.button: "#263d26"
                palette.buttonText: "#D4E8C8"
                palette.base: "#1e3a1e"
                palette.text: "#D4E8C8"
                palette.highlight: "#8AB86A"
            }

            Label { text: "Scale"; color: "#D4E8C8" }
            SpinBox {
                id: scaleSpin
                from: 1
                to: 1000
                value: 10
                palette.button: "#263d26"
                palette.buttonText: "#D4E8C8"
                palette.base: "#1e3a1e"
                palette.text: "#D4E8C8"
                palette.highlight: "#8AB86A"
            }

            // Bouton de confirmation
            Button {
                text: "Confirm"
                background: Rectangle {
                    color: parent.hovered ? "#3a5e3a" : "#263d26"
                    border.color: "#8AB86A"
                    border.width: 1
                    radius: 8
                }
                contentItem: Text {
                    text: parent.text
                    color: "#D4E8C8"
                    anchors.centerIn: parent
                }

                onClicked: {
                    backend.createProject(
                        nameField.text,
                        currentUsername,   // owner
                        widthSpin.value,
                        heightSpin.value,
                        scaleSpin.value)

                    createDialog.close()
                    if (menuRef) {
                        menuRef.passCallForCreation("../tool/tool_main.qml", backendObj)
                    }
                }
            }
        }
    }

    // Dialog Rename
    Dialog {
        id: renameDialog
        background: Rectangle {
            color: "#1e3a1e"
            border.color: "#4A7A3A"
            border.width: 1
            radius: 12
        }
        modal: true
        width: 300
        title: "Rename Project"

        ColumnLayout {
            anchors.fill: parent
            anchors.margins: 15
            spacing: 10

            Label { text: "New name"; color: "#D4E8C8" }
            TextField {
                id: renameField
                placeholderText: "Enter new name"
                Layout.fillWidth: true
                background: Rectangle {
                    color: "#263d26"
                    border.color: "#8AB86A"
                    border.width: 1
                    radius: 6
                }
                color: "#D4E8C8"
                placeholderTextColor: "#4A7A3A"
            }

            Button {
                text: "Confirm"
                background: Rectangle {
                    color: parent.hovered ? "#3a5e3a" : "#263d26"
                    border.color: "#8AB86A"
                    border.width: 1
                    radius: 8
                }
                contentItem: Text {
                    text: parent.text
                    color: "#D4E8C8"
                    anchors.centerIn: parent
                }
                onClicked: {
                    if (renameField.text.length > 0) {
                        backend.renameProject(backend.projectIds[selectedIndex], renameField.text)
                        renameField.text = ""
                    }
                    renameDialog.close()
                }
            }
        }
    }

    // Dialog Duplicate
    Dialog {
        id: duplicateDialog
        background: Rectangle {
            color: "#1e3a1e"
            border.color: "#4A7A3A"
            border.width: 1
            radius: 12
        }
        modal: true
        width: 300
        title: "Duplicate Project"

        ColumnLayout {
            anchors.fill: parent
            anchors.margins: 15
            spacing: 10

            Label { text: "New name"; color: "#D4E8C8" }
            TextField {
                id: duplicateField
                placeholderText: "Enter project name"
                Layout.fillWidth: true
                background: Rectangle {
                    color: "#263d26"
                    border.color: "#8AB86A"
                    border.width: 1
                    radius: 6
                }
                color: "#D4E8C8"
                placeholderTextColor: "#4A7A3A"
            }

            Button {
                text: "Confirm"
                background: Rectangle {
                    color: parent.hovered ? "#3a5e3a" : "#263d26"
                    border.color: "#8AB86A"
                    border.width: 1
                    radius: 8
                }
                contentItem: Text {
                    text: parent.text
                    color: "#D4E8C8"
                    anchors.centerIn: parent
                }
                onClicked: {
                    if (duplicateField.text.length > 0) {
                        backend.duplicateProject(backend.projectIds[selectedIndex], duplicateField.text)
                        duplicateField.text = ""
                        duplicateDialog.close()
                    }
                }
            }
        }
    }

    // Dialog Share
    Dialog {
        id: shareDialog
        background: Rectangle {
            color: "#1e3a1e"
            border.color: "#4A7A3A"
            border.width: 1
            radius: 12
        }
        modal: true
        width: 300
        title: "Share Project"

        ColumnLayout {
            anchors.fill: parent
            anchors.margins: 15
            spacing: 10

            Label { text: "Share code :"; color: "#D4E8C8" }
            Text {
                text: currentShareCode
                color: "#8AB86A"
                font.bold: true
                font.pointSize: 14
            }

            Button {
                text: "Close"
                background: Rectangle {
                    color: parent.hovered ? "#3a5e3a" : "#263d26"
                    border.color: "#8AB86A"
                    border.width: 1
                    radius: 8
                }
                contentItem: Text {
                    text: parent.text
                    color: "#D4E8C8"
                    anchors.centerIn: parent
                }
                onClicked: shareDialog.close()
            }
        }
    }

    // Dialog Manage
    Dialog {
        id: manageDialog
        background: Rectangle {
            color: "#1e3a1e"
            border.color: "#4A7A3A"
            border.width: 1
            radius: 12
        }
        modal: true
        width: 450
        title: "Manage Project"

        ColumnLayout {
            anchors.fill: parent
            anchors.margins: 15
            spacing: 10

            Label { text: "Members & permissions"; color: "#D4E8C8" }

            Label {
                visible: manageStatusText.length > 0
                text: manageStatusText
                color: "#C882A0"
                wrapMode: Text.WordWrap
                Layout.fillWidth: true
            }

            ListView {
                id: manageListView
                Layout.fillWidth: true
                Layout.preferredHeight: 220
                clip: true
                spacing: 8
                model: backend.projectUsers

                delegate: Rectangle {
                    required property var modelData

                    width: manageListView.width
                    height: 52
                    radius: 6
                    color: "#263d26"
                    border.color: "#4A7A3A"
                    border.width: 1

                    RowLayout {
                        anchors.fill: parent
                        anchors.margins: 10
                        spacing: 10

                        Text {
                            Layout.fillWidth: true
                            text: (modelData.username ? modelData.username : modelData.id_user)
                                  + (modelData.role === "owner" ? " (owner)" : "")
                            color: "#D4E8C8"
                            elide: Text.ElideRight
                        }

                        ComboBox {
                            Layout.preferredWidth: 110
                            model: ["owner", "editor", "spectator"]
                            enabled: modelData.role !== "owner"
                            currentIndex: ["owner", "editor", "spectator"].indexOf(modelData.role)

                            onActivated: {
                                var newRole = model[index]
                                if (newRole === modelData.role) return

                                backend.set_role(managedProjectId, modelData.id_user, newRole)

                                if (newRole === "owner") {
                                    manageStatusText = "Ownership transferred to "
                                                     + (modelData.username ? modelData.username : modelData.id_user)
                                                     + ". You are no longer allowed to manage this project."
                                    manageDialog.close()
                                } else {
                                    backend.manageProject(managedProjectId)
                                    manageStatusText = ""
                                }
                            }
                        }

                        Button {
                            visible: modelData.role !== "owner"
                            Layout.preferredWidth: 28
                            Layout.preferredHeight: 28
                            text: "✕"
                            background: Rectangle {
                                color: parent.hovered ? "#5a2030" : "#3a1a22"
                                border.color: "#C882A0"
                                border.width: 1
                                radius: 6
                            }
                            contentItem: Text {
                                text: parent.text
                                color: "#C882A0"
                                anchors.centerIn: parent
                                font.pointSize: 9
                            }
                            onClicked: {
                                backend.set_role(managedProjectId, modelData.id_user, "none")
                                backend.manageProject(managedProjectId)
                                manageStatusText = ""
                            }
                        }
                    }
                }
            }

            Button {
                text: "Close"
                background: Rectangle {
                    color: parent.hovered ? "#3a5e3a" : "#263d26"
                    border.color: "#8AB86A"
                    border.width: 1
                    radius: 8
                }
                contentItem: Text {
                    text: parent.text
                    color: "#D4E8C8"
                    anchors.centerIn: parent
                }
                onClicked: {
                    manageStatusText = ""
                    manageDialog.close()
                }
            }
        }
    }

    // Dialog Export
    Dialog {
        id: exportDialog
        title: "Export as..."
        modal: true
        width: 260

        background: Rectangle {
            color: "#1e3a1e"
            border.color: "#4A7A3A"
            border.width: 1
            radius: 12
        }

        ColumnLayout {
            anchors.fill: parent
            anchors.margins: 15
            spacing: 10

            RadioButton {
                id: exportJsonRadio
                text: "Project (.rpgc)"
                checked: true
                contentItem: Text {
                    text: parent.text
                    color: "#D4E8C8"
                    leftPadding: parent.indicator.width + 6
                    verticalAlignment: Text.AlignVCenter
                }
            }

            RadioButton {
                id: exportImageRadio
                text: "Image (.png)"
                contentItem: Text {
                    text: parent.text
                    color: "#D4E8C8"
                    leftPadding: parent.indicator.width + 6
                    verticalAlignment: Text.AlignVCenter
                }
            }

            RowLayout {
                spacing: 10
                Layout.topMargin: 5

                Button {
                    text: "Cancel"
                    background: Rectangle {
                        color: parent.hovered ? "#3a5e3a" : "#263d26"
                        border.color: "#8AB86A"
                        border.width: 1
                        radius: 8
                    }
                    contentItem: Text {
                        text: parent.text
                        color: "#D4E8C8"
                        anchors.centerIn: parent
                    }
                    onClicked: exportDialog.close()
                }

                Button {
                    text: "Confirm"
                    background: Rectangle {
                        color: parent.hovered ? "#3a5e3a" : "#263d26"
                        border.color: "#8AB86A"
                        border.width: 1
                        radius: 8
                    }
                    contentItem: Text {
                        text: parent.text
                        color: "#D4E8C8"
                        anchors.centerIn: parent
                    }
                    onClicked: {
                        exportDialog.close()
                        exportSaveDialog.open()
                    }
                }
            }
        }
    }

    // FileDialog Export (save)
    FileDialog {
        id: exportSaveDialog
        title: exportImageRadio.checked ? "Export as Image" : "Export as Project"
        fileMode: FileDialog.SaveFile
        nameFilters: exportImageRadio.checked ? ["PNG files (*.png)"] : ["RPG Creator files (*.rpgc)"]

        onAccepted: {
            var path = selectedFile.toString().replace("file://", "")
            if (exportImageRadio.checked) {
                backend.exportProjectAsImage(backend.projectIds[selectedIndex], path)
            } else {
                backend.exportProject(backend.projectIds[selectedIndex], path)
            }
        }
    }

    // FileDialog Import
    FileDialog {
        id: importFileDialog
        title: "Import Project"
        nameFilters: ["RPG Creator files (*.rpgc)", "JSON files (*.json)"]
        fileMode: FileDialog.OpenFile

        onAccepted: {
            var path = selectedFile.toString().replace("file://", "")
            backend.importProject(path)
        }
    }

    Text{ //texte d'affichage du compte connecté
        text: qsTr("Connected as: " + currentUsername)
        color: "#9DAEE0"
        anchors.bottom: parent.bottom
        anchors.right: parent.right
        anchors.margins: 20
    }
}
