import QtQuick
import QtQuick.Controls
import RPG_CREATOR 1.0
import QtQuick.Window 2.15



Window {
    id: win
    width: 640
    height: 480 //largeur et hauteur de la fênetre
    visible: true
    title: qsTr("RPG Creator") //nom de la fênetre
    color: "#2a2f3a"

    property var projectListObj
    property var toolMainObj //liens vers les autres fichiers

    SocketHolder{
        id: socketholder
    }

    function close_projects_list(){
        //cette fonction est appélée à partir de la fênetre tool lorsque le serveur plante
        win.projectListObj.close() //puisque l'appel vient de tool, popup est sûrment défini
    }

    Rectangle{
        id: mn
        radius: 25 //bordure ronde
        width: win.width/2
        height: win.height/4
        x: win.width/2 - win.width/4 //On veut la placer au millieu du bord horizontal de la fênetre
        y: win.height/8 //On veut la placer en haut du bord vertical de la fênetre
        color: "#1e2330"
        border.color: "#6E7AC5"  // ajoute cette ligne
        border.width: 1
        Text {
            font.pointSize: (win.height+win.width) / 50 //resize dynamique de la taille du texte
            color: "#9DAEE0"
            anchors.centerIn: mn //centré sur le rectangle
            text: "RPG Creator"
        }
    }

    Column{
        id: mnchoices
        x: win.width/2 - mnchoices.width/2 //centre de la fênetre
        anchors.top: mn.bottom //placé en bas du rectangle
        anchors.topMargin: 35 + win.height/20
        spacing: 30 + win.height/20 //resize dynamique de l'espace vertical entre les boutons
        function passCallForCreation(file, object_to_pass){
            win.toolMainObj = mnchoices.createWindow(file, {ref: object_to_pass});
        }

        function createWindow(file="loginpopup.qml", initialProperties={}){
            /*
            Cette fonction crée une fêntre à partir d'un chemin vers le fichier .qml
            */
            var popupObj = Qt.createComponent(file);

            function create_obj(object){
                /*
                Cette fonction crée l'objet une fois que la composante est prête
                */

                return object.createObject(null, initialProperties);
            }

            function wait_for_load() {
                /*
                Cette fonction attent la reception du signal qui indique que la composante est prête
                */
                if (popupObj.status === Component.Ready) {
                    return create_obj(popupObj);
                }
            }

            if (popupObj.status === Component.Ready){ //si la composante est prête, on peut directement créer l'objet fêntere
                return create_obj(popupObj);
            }
            else if(popupObj.status === Component.Loading) {//si la composante est encore en chargement, on connecte le signal et on attent la fin du chargement
                popupObj.statusChanged.connect(wait_for_load);
            }
        }

        Button{
            id: projects
            text: "Projects"
            flat: false

            background: Rectangle {
                color: parent.hovered ? "#2f3650" : "#272d3f"
                border.color: parent.enabled ? "#6E7AC5" : "#3a4055"
                border.width: 1
                radius: 10
            }
            contentItem: Text {
                text: parent.text
                color: parent.enabled ? "#9DAEE0" : "#3a4055"
                font.pointSize: (win.height + win.width) / 100
                horizontalAlignment: Text.AlignHCenter
                verticalAlignment: Text.AlignVCenter
            }
            enabled: false
            font.pointSize: (win.height+win.width) / 100

            onClicked: {
                win.projectListObj = mnchoices.createWindow("project_list.qml", {
                    sharedSocketHolder: socketholder,
                    menuRef: mnchoices,
                    currentUsername: displayusername.text
                });
            }
        }

        Button{
            id: login
            property bool opened_login_win: false; //cette variable sert à créer une unique fênetre de login
            text: "Log In Or Create Account"
            enabled: true
            flat: false

            background: Rectangle {
                color: parent.hovered ? "#2f3650" : "#272d3f"
                border.color: parent.enabled ? "#6E7AC5" : "#3a4055"
                border.width: 1
                radius: 10
            }
            contentItem: Text {
                text: parent.text
                color: parent.enabled ? "#9DAEE0" : "#3a4055"
                font.pointSize: (win.height + win.width) / 100
                horizontalAlignment: Text.AlignHCenter
                verticalAlignment: Text.AlignVCenter
            }
            font.pointSize: (win.height+win.width) / 100

            function loginAborted(){
                login.opened_login_win = false;
            }

            onClicked: {
                if (!login.opened_login_win) {
                    login.opened_login_win = true;
                    mnchoices.createWindow("loginpopup.qml", {
                        sharedSocketHolder: socketholder,
                        loginButtonRef: login,
                        projectsButtonRef: projects,
                        usernameTextRef: displayusername,
                        logoutButtonRef: logout
                    });
                }
            }
        }

        Text{
            id: display_account
            text: qsTr("Logged in as: ")
            visible: false
            font.pointSize: (win.height+win.width) / 100
            color: "#9DAEE0"
            Text{
                id: displayusername
                visible: false
                color: "#6E7AC5"
                font.pointSize: (win.height+win.width) / 100
                anchors.left: parent.right
                anchors.margins: 20
            }
        }
    }

    Button{
        id: logout
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        anchors.margins: 20
        text: qsTr("Logout")
        enabled: false

        background: Rectangle {
            color: parent.hovered ? "#2f3650" : "#272d3f"
            border.color: parent.enabled ? "#6E7AC5" : "#3a4055"
            border.width: 1
            radius: 10
        }
        contentItem: Text {
            text: parent.text
            color: parent.enabled ? "#9DAEE0" : "#3a4055"
            font.pointSize: (win.height + win.width) / 100
            horizontalAlignment: Text.AlignHCenter
            verticalAlignment: Text.AlignVCenter
        }
        font.pointSize: (win.height+win.width) / 100

        onClicked: { //bouton est actif => compte connecté
            displayusername.visible = false
            display_account.visible = false
            projects.enabled = false
            login.enabled = true
            logout.enabled = false
            socketholder.get_holder_socket().stop_listening()
            socketholder.get_holder_socket().close_socket()
        }
    }
}




