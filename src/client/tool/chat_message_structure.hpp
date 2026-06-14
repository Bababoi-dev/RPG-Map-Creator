#ifndef CHAT_MESSAGE_STRUCTURE_HPP
#define CHAT_MESSAGE_STRUCTURE_HPP
#include <QObject>

struct ChatMessageObject{
    Q_GADGET //pour pouvoir utiliser une struct dans QML
    Q_PROPERTY(int id MEMBER id)
    Q_PROPERTY(QString username MEMBER username)
    Q_PROPERTY(QString text MEMBER text)
    Q_PROPERTY(QString date MEMBER date)
    Q_PROPERTY(QString role MEMBER role)
public:
    int id;
    QString username; //le nom de l'utilisateur qui envoye le message
    QString text; //le texte du message
    QString date; //le temps d'envoi du message
    QString role; //le role de l'utilisateur qui a envoyé un message
};


Q_DECLARE_METATYPE(ChatMessageObject)

#endif // CHAT_MESSAGE_STRUCTURE_HPP
