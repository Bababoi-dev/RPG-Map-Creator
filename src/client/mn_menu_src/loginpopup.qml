/*
  loginpopup
*/

import QtQuick
import QtQuick.Controls
import RPG_CREATOR 1.0

ApplicationWindow {
    id: popup
    height: 250
    width: 700
    color: "#2a2f3a"
    title: qsTr("Login")
    signal loginAborted
    visible: true

    property var sharedSocketHolder
    property var loginButtonRef
    property var projectsButtonRef
    property var usernameTextRef
    property var logoutButtonRef
    property bool connected: false

    LogButton {
        id: commobj
        uname: usernameinput.text
        upass: userpasswordinput.text
        sock: sharedSocketHolder ? sharedSocketHolder.sock : null
    }

    Component.onCompleted: {
        connected = commobj.connect_to_server()
    }

    Column{
        //cette colonne s'affiche si la connection au serveur a échouée
        id: fail_row
        y: popup.height/8
        spacing: 20
        visible: false

        Text {
            id: connection_fail_text
            text: qsTr("Connection to server failed. Please click the button below to try to connect again.")
            color: "#C882A0"
        }

        Button {
            text: qsTr("Retry connection")
            onClicked: {
                connection_fail_text.visible = false //temporairement cacher le text pour un indice visuel que le bouton a été cliqué
                connected = commobj.connect_to_server()
                if(connected){
                    fail_row.visible = false
                    login_row.visible = true
                }
                connection_fail_text.visible = true //la connection a encore échouée: rendre de nouveau visible le texte
            }

            background: Rectangle {
                color: parent.hovered ? "#2f3650" : "#272d3f"
                border.color: "#6E7AC5"
                border.width: 1
                radius: 8
            }
            contentItem: Text {
                text: parent.text
                color: "#9DAEE0"
                font.pixelSize: 13
                horizontalAlignment: Text.AlignHCenter
                verticalAlignment: Text.AlignVCenter
            }
        }
    }

    Column {
        //cette colonne s'affiche si la connection au serveur s'est établie
        id: login_row
        y: popup.height / 8
        spacing: 20
        visible: true

        Component.onCompleted: {
            if(!connected){ //connection échouée: on montre à l'utilisateur et on demande une reconnexion
                login_row.visible = false
                fail_row.visible = true
            }
        }

        Text {
            text: qsTr("Please enter your login credentials:")
            color: "#C882A0"
        }

        Row {
            spacing: 20

            Text {
                text: "Username:"
                color: "#9DAEE0"
            }

            TextField {
                id: usernameinput
                width: 250
                placeholderText: "Name"
                background: Rectangle {
                    color: "#272d3f"
                    border.color: "#6E7AC5"
                    border.width: 1
                    radius: 8
                }
                color: "#c8cce8"
                placeholderTextColor: "#3a4055"
            }
        }

        Row {
            spacing: 20

            Text {
                text: "Password:"
                color: "#9DAEE0"
            }

            TextField {
                id: userpasswordinput
                width: 250
                placeholderText: "Password"
                echoMode: TextInput.Normal
                background: Rectangle {
                    color: "#272d3f"
                    border.color: "#6E7AC5"
                    border.width: 1
                    radius: 8
                }
                color: "#c8cce8"
                placeholderTextColor: "#3a4055"
            }
        }

        Button {
            id: logbutton
            text: "Log In"

            onClicked: {
                var ok = commobj.do_login()

                if (!ok) {
                    loginfail.visible = true
                    loginsuccess.visible = false
                } else {
                    loginfail.visible = false
                    loginsuccess.visible = true
                    logbutton.enabled = false
                    createbutton.enabled = false

                    if (projectsButtonRef)
                        projectsButtonRef.enabled = true

                    if (usernameTextRef) {
                        usernameTextRef.text = commobj.uname
                        usernameTextRef.visible = true
                        if (usernameTextRef.parent)
                            usernameTextRef.parent.visible = true
                    }

                    if(logoutButtonRef){logoutButtonRef.enabled = true}

                    if (loginButtonRef) {
                        loginButtonRef.enabled = false
                        loginButtonRef.opened_login_win = false
                    }
                }
            }

            background: Rectangle {
                color: parent.hovered ? "#2f3650" : "#272d3f"
                border.color: "#6E7AC5"
                border.width: 1
                radius: 8
            }
            contentItem: Text {
                text: parent.text
                color: "#9DAEE0"
                font.pixelSize: 13
                horizontalAlignment: Text.AlignHCenter
                verticalAlignment: Text.AlignVCenter
            }

            Text {
                id: loginfail
                text: "Incorrect user name or password!"
                visible: false
                color: "#C882A0"
                anchors.left: parent.right
                anchors.margins: 20
            }

            Text {
                id: loginsuccess
                text: "Login Success! You may close this window."
                visible: false
                color: "#9DAEE0"
                anchors.left: parent.right
                anchors.margins: 20
            }
        }

        Button {
            id: createbutton
            text: "Create Account"

            onClicked: {
                var ok = commobj.do_create_account() //possibilités:
                                                     //-3: username existe déjà,
                                                     //-2: username/pass trop long ou trop court,
                                                     //-1: connexion échouée,
                                                     //0: réussi

                switch(ok){
                case 0:{ //réussi
                    creationfail_not_unique.visible = false
                    creationfail_length.visible = false
                    creationsuccess.visible = true
                    break
                }
                case -1:{break} //A IMPLÉMENTER: échec de la connexion

                case -2:{ //username ou pass trop long ou court
                    creationfail_length.visible = true
                    creationfail_not_unique.visible = false
                    creationsuccess.visible = false
                    break
                }

                case -3:{ //username existe déjà
                    creationfail_not_unique.visible = true
                    creationfail_length.visible = false
                    creationsuccess.visible = false
                    break
                }
                }
            }

            background: Rectangle {
                color: parent.hovered ? "#2f3650" : "#272d3f"
                border.color: "#6E7AC5"
                border.width: 1
                radius: 8
            }
            contentItem: Text {
                text: parent.text
                color: "#9DAEE0"
                font.pixelSize: 13
                horizontalAlignment: Text.AlignHCenter
                verticalAlignment: Text.AlignVCenter
            }

            Text {
                id: creationsuccess
                text: "Account created, please log in"
                visible: false
                color: "#9DAEE0"
                anchors.left: parent.right
                anchors.margins: 20
            }

            Text {
                id: creationfail_not_unique
                text: "Account creation failed, username already exists"
                visible: false
                color: "#C882A0"
                anchors.left: parent.right
                anchors.margins: 20
            }

            Text {
                id: creationfail_length
                text: "Account creation failed, username is too long or short or password is too short"
                visible: false
                color: "#C882A0"
                anchors.left: parent.right
                anchors.margins: 20
            }
        }
    }

    onClosing: function(close) {
        if (loginButtonRef) {
            loginButtonRef.opened_login_win = false
        }
    }
}
