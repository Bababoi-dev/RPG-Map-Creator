#ifndef CHATBOX_H
#define CHATBOX_H
#include <QObject>
#include <QVector>
#include <QString>
#include "../network_src/Client.hpp" //utilisé pour avoir le ClientSocket
#include "chat_message_structure.hpp" //utilisé pour créer et envoyer/recevoir des messages du chat

class ChatBoxHandler: public QObject{
    /*
     * Cette classe contient tout ce qui fait le chat fonctionner
    */
    Q_OBJECT;
    Q_PROPERTY(QObject* parent READ get_parent WRITE set_parent NOTIFY parentChanged);
    Q_PROPERTY(QVector<int>* seen_ids READ get_seen_ids WRITE set_seen_ids NOTIFY seen_idsChanged);

private:
    QVector<int>* seen_ids; //stocke les ids des messages déjà vus et sert aussi a donner l'id à chaque nouveau message
    QObject* parent;

public:
    //constructeurs
    Q_INVOKABLE explicit ChatBoxHandler(QObject* parent = nullptr); //par défaut
    Q_INVOKABLE ChatBoxHandler(QVector<int>*, QObject* parent = nullptr);

    //destructeurs
    Q_INVOKABLE ~ChatBoxHandler(void);

    //getters
    Q_INVOKABLE QObject* get_parent(void);
    Q_INVOKABLE QVector<int>* get_seen_ids(void);

    //setters
    Q_INVOKABLE void set_parent(QObject*);
    Q_INVOKABLE void set_seen_ids(QVector<int>*);

    //autres fonctions

    //seen ids
    Q_INVOKABLE bool message_seen_before(int); //va chercher dans le vecteur seen_ids pour voir si le message a déjà été vu en utilisant son id
    Q_INVOKABLE void add_id_to_seen(int); //ajoute un id à la liste des ids vus
    Q_INVOKABLE int get_new_id(void); //retourne un nouveau ID unique pour un message
    Q_INVOKABLE int get_biggest_id(void); //retourne l'ID le plus grand dans les IDs vus

    //envoi et reception de messages
    Q_INVOKABLE int share_message(ClientSocket*,QString,QString,QString,int,int); //envoyer le message tapé par l'utilisateur dans le chat au serveur
    Q_INVOKABLE QVector<ChatMessageObject> receive_messages(ClientSocket*,int,int); //reçoit le(s) message(s) envoyé(s) par le serveur

    Q_INVOKABLE ChatMessageObject create_message(QString,QString,QString,QString,int); //utilisé pour créer des messages du chat à l'aide de la structure
    Q_INVOKABLE QString qget_current_time(void);
    std::string get_current_time(void);

signals:
    //fonctions qui signalent un changement à Qt
    QVector<QString> got_new_messages(void); //à utiliser pour mettre à jour le chat et faire apparaître des nouveaux messages
                                            //peut être utilisé comme un wrapper
    void parentChanged(void);
    void seen_idsChanged(void);
};

#endif // CHATBOX_H
