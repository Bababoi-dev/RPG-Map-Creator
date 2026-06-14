# RPG Creator - Guide d'installation et d'utilisation

RPG Creator est une application client/serveur de creation de cartes 2D de type RPG.  
Le projet contient :

- un serveur C++ qui gere les comptes, les projets, les roles, les couches, les pixels, les objets et le chat ;
- un client graphique Qt/QML pour dessiner et collaborer sur les cartes.

Ce README explique comment installer les dependances, compiler le projet et lancer l'application depuis zero.

## Auteurs

- Ilyas Madane - 000584648
- Hasna Houssa - 000561199
- Marwa Gharbi - 000603700
- Sebastian-Andrei Cioroianu - 000611894
- Semizerero Tumaini - 000587548

## 1. Installer les outils de compilation

Sur Ubuntu/Debian :

```bash
sudo apt update
sudo apt install build-essential g++ make cmake
```

Ces paquets installent notamment :

- `g++`, le compilateur C++ ;
- `make`, utilise pour compiler le serveur ;
- `cmake`, utilise pour compiler le client Qt.

Le projet utilise C++17. Aucune installation separee de `nlohmann::json` n'est necessaire : la bibliotheque est deja fournie dans `lib/json.hpp`.

## 2. Installer les modules Qt necessaires

Le client graphique utilise Qt 6 avec QML. Les modules necessaires sont listes ci-dessous.

### Modules Qt requis par CMake

Le fichier `src/client/CMakeLists.txt` demande exactement :

```cmake
find_package(Qt6 REQUIRED COMPONENTS Quick QuickDialogs2 Multimedia)
```

Les bibliotheques liees sont :

- `Qt6::Quick`
- `Qt6::QuickDialogs2`
- `Qt6::Multimedia`

### Modules QML utilises

Les fichiers QML importent :

- `QtQuick`
- `QtQuick.Controls`
- `QtQuick.Layouts`
- `QtQuick.Dialogs`
- `QtQuick.Window`
- `QtMultimedia`

### Paquets a installer via apt

```bash
sudo apt update
sudo apt install \
  qt6-base-dev \
  qt6-declarative-dev \
  qt6-multimedia-dev \
  qml6-module-qtquick \
  qml6-module-qtquick-controls \
  qml6-module-qtquick-templates \
  qml6-module-qtquick-layouts \
  qml6-module-qtquick-dialogs \
  qml6-module-qtquick-window \
  qml6-module-qtmultimedia \
  qt6-qmltooling-plugins
```

Verifiez ensuite que Qt est bien disponible :

```bash
qmake6 --version
```

### Compatibilite

Le fichier `src/client/CMakeLists.txt` est configure pour accepter Qt 6.4 :

```cmake
qt_standard_project_setup(REQUIRES 6.4)
```

La liste exacte des modules necessaires est :

```text
qtbase
qtdeclarative
qtmultimedia
```

Il n'est pas necessaire de compiler les autres sous-modules Qt comme `qtwebengine`, `qt3d`, `qtquick3d`, `qtpositioning`, etc.

### Option alternative - Qt Online Installer

Si les modules ne sont pas disponibles via le gestionnaire de paquets, utilisez l'installeur officiel de Qt en selectionnant seulement les composants utiles :

- Qt 6.4 ou plus ;
- `Desktop gcc 64-bit` ;
- `Qt Multimedia`.

Qt Quick, Qt Quick Controls, Qt Quick Layouts et Qt Quick Dialogs sont fournis avec les modules declaratifs de Qt.

Exemple de chemin apres installation locale :

```bash
~/Qt/6.9.3/gcc_64
```

### Si vous compilez Qt depuis les sources

Il ne faut pas compiler tout Qt. Les seuls sous-modules utiles sont :

- `qtbase`
- `qtdeclarative`
- `qtmultimedia`

## 3. Recuperer le projet

Placez-vous dans le dossier du projet :

```bash
cd group-1
```

La racine du projet doit contenir notamment :

```text
Makefile
README.md
src/
res/
lib/
build/
```

### Fichiers importants du projet

```text
group-1/
|-- Makefile                         # Commandes principales : make server, make client
|-- README.md                        # Tutoriel d'installation et d'utilisation
|-- AUTHORS.md                       # Liste des auteurs du projet
|
|-- lib/
|   `-- json.hpp                     # Bibliotheque JSON header-only utilisee par le projet
|
|-- res/
|   |-- images/
|   |   `-- lobby_wallpaper_1920x1080.png   # Image de fond du lobby
|   |-- sounds/                      # Sons utilises dans l'interface
|   `-- sprites/
|       |-- sprites.json             # Catalogue des sprites disponibles
|       `-- *.png                    # Images des sprites placables dans l'editeur
|
|-- src/
|   |-- common/
|   |   |-- Message.hpp
|   |   `-- Message.cpp              # Format commun des messages reseau
|   |
|   |-- client/
|   |   |-- CMakeLists.txt           # Configuration CMake du client Qt
|   |   |-- main.cpp                 # Point d'entree du client graphique
|   |   |-- network_src/             # Connexion reseau cote client
|   |   |-- mn_menu_src/             # Connexion, lobby et gestion des projets
|   |   `-- tool/                    # Editeur : canvas, layers, outils, chat et sprites
|   |
|   `-- server/
|       |-- network/                 # Serveur, threads clients et gestion des commandes
|       `-- storage/                 # Gestion utilisateurs, projets, canvas et chat
|
|-- build/
|   `-- Makefile                     # Makefile utilise pour compiler le serveur
|
|-- build_qt/                        # Dossier genere par CMake pour le client Qt
`-- doc/                             # Diagrammes et documents de conception
```

Les fichiers indispensables a garder sont donc surtout `src/`, `res/`,
`lib/json.hpp`, le `Makefile`, `build/Makefile` et
`src/client/CMakeLists.txt`. Le dossier `build_qt/`, les fichiers `.o` et les
executables generes peuvent etre supprimes puis recrees avec les commandes de
compilation.

## 4. Compiler le serveur

Depuis la racine du projet :

```bash
make server
```

Cela genere l'executable :

```bash
build/server
```

Si vous voulez nettoyer puis recompiler le serveur :

```bash
make -C build clean
make server
```

## 5. Compiler le client graphique

### Cas 1 - Qt installe via apt

Si Qt est installe par les paquets systeme, lancez simplement :

```bash
make client
```

Executable genere :

```bash
build_qt/RPG_CREATOR_app
```

### Cas 2 - Qt installe via Qt Online Installer

Si Qt est installe dans un dossier personnalise, precisez le chemin :

```bash
make client QT_PREFIX=/chemin/vers/Qt/6.x/gcc_64
```

Exemple :

```bash
make client QT_PREFIX=$HOME/Qt/6.9.3/gcc_64
```

Executable genere :

```bash
build_qt/RPG_CREATOR_app
```

## 6. Lancer le jeu

Il faut lancer le serveur puis le client.

Terminal 1 :

```bash
./build/server
```

Terminal 2 :

```bash
./build_qt/RPG_CREATOR_app
```

Ensuite, dans l'application :

1. Cliquez sur `Log In Or Create Account`.
2. Creez un compte ou connectez-vous.
3. Ouvrez `Projects`.
4. Creez un projet ou rejoignez un projet avec un code.
5. Ouvrez le projet pour acceder a l'editeur.

## 7. Utilisation rapide

Dans le gestionnaire de projets :

- `Create` cree un nouveau projet.
- `Open` ouvre le projet selectionne.
- `Delete` supprime un projet dont vous etes proprietaire.
- `Share` donne un code pour partager le projet.
- `Manage` gere les roles des utilisateurs.
- `Rename` renomme un projet.
- `Duplicate` copie un projet.
- `Export` exporte le projet en `.rpgc` ou en `.png`.
- `Import` importe un fichier `.rpgc`.
- `Quit` permet de quitter un projet partage.

Dans l'editeur :

- utilisez les outils `Brush`, `Eraser` et `Select` ;
- ajoutez des couches pixel ou objet ;
- importez des sprites PNG ;
- utilisez le chat du projet ;
- exportez la carte en image PNG depuis le gestionnaire de projets.

## 8. Depannage

### CMake ne trouve pas Qt

Erreur possible :

```text
Could not find a package configuration file provided by Qt6
```

Solution : donnez le chemin de Qt avec `QT_PREFIX`.

```bash
make client QT_PREFIX=$HOME/Qt/6.9.3/gcc_64
```

Ou en CMake direct :

```bash
cmake -S src/client -B build_qt -DCMAKE_PREFIX_PATH=$HOME/Qt/6.9.3/gcc_64
cmake --build build_qt
```

### Module Qt manquant

Erreur possible :

```text
Could NOT find Qt6QuickDialogs2
Could NOT find Qt6Multimedia
```

Installez les paquets Qt manquants :

```bash
sudo apt install qt6-declarative-dev qt6-multimedia-dev
```

Si un import QML manque au lancement, installez aussi :

```bash
sudo apt install \
  qml6-module-qtquick \
  qml6-module-qtquick-controls \
  qml6-module-qtquick-templates \
  qml6-module-qtquick-layouts \
  qml6-module-qtquick-dialogs \
  qml6-module-qtquick-window \
  qml6-module-qtmultimedia
```

### Version Qt trop ancienne ou modules incomplets

Le projet accepte Qt 6.4. Si CMake refuse la compilation, le probleme vient normalement soit d'une version Qt plus ancienne que 6.4, soit d'un module Qt manquant.

```cmake
qt_standard_project_setup(REQUIRES 6.4)
```

Pour cette plateforme, il faut surtout verifier que les modules suivants sont presents :

```text
qtbase
qtdeclarative
qtmultimedia
```

### Le client se lance mais ne se connecte pas

Verifiez que le serveur tourne dans un autre terminal :

```bash
./build/server
```

Puis relancez le client :

```bash
./build_qt/RPG_CREATOR_app
```

## 9. Nettoyer les fichiers generes

Nettoyer le serveur :

```bash
make -C build clean
```

Supprimer le dossier de compilation Qt :

```bash
rm -rf build_qt
```

## 10. Fonctionnalites principales

- Creation et gestion de projets.
- Roles `owner`, `editor`, `spectator`.
- Partage de projet par code.
- Edition collaborative de pixels.
- Couches pixel et couches objet.
- Placement de sprites.
- Import de sprites PNG.
- Chat de projet.
- Export `.rpgc`.
- Export image `.png`.
