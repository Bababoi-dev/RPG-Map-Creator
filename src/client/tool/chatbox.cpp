#include "chatbox.h"
#include "../network_src/Message.hpp"
#include "../network_src/Client.hpp"
#include "chat_message_structure.hpp"
#include <qcontainerinfo.h>
#include <chrono>
#include <ctime>
#include <sstream>

//###CLASSE CHATBOX###

//###constructeurs###

ChatBoxHandler::ChatBoxHandler(QObject* _parent):parent(_parent){//par défaut
    /*
     * Il faut construire un objet seen_ids
    */
    this->seen_ids = nullptr;
    QVector<int>* seen_ids = new QVector<int>();
    this->set_seen_ids(seen_ids);
};

ChatBoxHandler::ChatBoxHandler(QVector<int>* _seen_ids, QObject* _parent): seen_ids(_seen_ids), parent(_parent){}; //avec param

//######

//###destructeurs###

ChatBoxHandler::~ChatBoxHandler(){
    if(this->get_seen_ids() != nullptr){delete this->get_seen_ids();};
}

//######

//###getters###

QVector<int>* ChatBoxHandler::get_seen_ids(void){
    return this->seen_ids;
};

QObject* ChatBoxHandler::get_parent(void){
    return this->parent;
};

//######

//###setters###

void ChatBoxHandler::set_seen_ids(QVector<int>* newSeenIDs){
    if(this->seen_ids != nullptr){delete this->seen_ids;}; //effacer le vecteur ancien pour éviter un memory leak
    this->seen_ids = newSeenIDs;
};

void ChatBoxHandler::set_parent(QObject* newParent){
    this->parent = newParent;
};

//######

//###autres fonctions###

//###seen ids###

bool ChatBoxHandler::message_seen_before(int id){
    if(this->get_seen_ids() == nullptr){return false;}; //retourner false si seen_ids n'existe pas
    return this->get_seen_ids()->contains(id);
};

void ChatBoxHandler::add_id_to_seen(int id){
    if(this->get_seen_ids() == nullptr){return;}; //retourner si seen_ids n'existe pas
    this->get_seen_ids()->append(id);
};

int ChatBoxHandler::get_biggest_id(void){
    /*
     * On cherche le plus grand ID dans ceux qui ont été vus
     * Note: nous parcourons la liste au lieu de faire seen_ids[seen_ids.size() - 1] car on recoit aussi des ids du côté serveur au startup
     * qui pourrait faire en sorte que la liste ne soit pas triée
    */
    if(this->get_seen_ids() == nullptr){return 0;}; //retourner 0 dans le cas où seen_ids n'existe pas

    QVector<int> ids = *this->get_seen_ids();

    int biggest_id = 0;
    for(int i = 0; i < ids.size(); i++){
        if(biggest_id < ids[i]){biggest_id = ids[i];}; //remplacer biggest_id dans le cas ou ids[i] est plus grand
    };
    return biggest_id; //retourner l'id plus grand
}

int ChatBoxHandler::get_new_id(void){
    if(this->get_seen_ids() == nullptr){return -1;}; //retourner 0 dans le cas où seen_ids n'existe pas

    if(this->get_seen_ids()->empty()){
        this->add_id_to_seen(0);
        return 0;
    };
    int new_id = this->get_biggest_id() + 1; //nouveau id: ID plus grand + 1
    this->add_id_to_seen(new_id);
    return new_id;
};
//######

//###envoi et reception de nouveaux messages###

int ChatBoxHandler::share_message(ClientSocket* socket, QString chat_message_text, QString chat_message_username, QString chat_message_role, int project_id, int request_id){
    /*
     * On envoye chaque nouveau message chat tapé par l'utilisateur au serveur
     * Note: on envoye PAS des messages reçus par le serveur, seulement des nouveaux messages écrits
     * par l'utilsateur
     *
     * Utilisateur tape un message et l'envoye sur le chat -> objet Message -> JSON -> Server
     *
     * Note: on envoye avec les messages des IDs associés à chaque message unique
     * Un ID ressemble à ca: id: string
     * Par exemple: 3: ChatMessageObject
     *
     * TODO: ajouter également au message envoyé au serveur le nom de l'utilisateur, le temps et son rôle
    */

    int new_id = this->get_new_id();

    if(new_id < 0){return 1;};

    QString chat_message_date = this->qget_current_time();

    //on peut passer cette étape en mettant les paramètres directement dans le JSON mais pour la clarté et la cohérence on utilise cet objet
    ChatMessageObject chat_message = this->create_message(chat_message_username, chat_message_role, chat_message_date, chat_message_text, new_id);

    Message m = Message();
    m.command = "chat.give_message";
    m.data = { //data = {message: { {"string": str}, {"id": id}, {"username": str}, {"role": str}, {"time": str} }}
        {
            "new_chat_message", {
                {"text", chat_message.text.toStdString()},
                {"id", chat_message.id},
                {"username", chat_message.username.toStdString()},
                {"role", chat_message.role.toStdString()},
                {"date", chat_message.date.toStdString()}
            }
        }
    };
    m.data["id_project"] = project_id; //id qui sert côté server
    m.id_requete = request_id;//envoyer le payload

    std::optional<Message> optional_reply = socket->send_and_wait(m);
    if(!optional_reply){return 1;};

    Message reply = *optional_reply;

    if(reply.command == "chat_give_message.error"){return 1;};

    return 0;
}

QVector<ChatMessageObject> ChatBoxHandler::receive_messages(ClientSocket* socket, int project_id, int request_id){
    /*
     * On recoit tous les messages du serveur
     *
     * Chat <- [A,B,C] <- Server
     *
    */
    QVector<ChatMessageObject> err; //vecteur vide qui sert en cas d'erreur

    Message m = Message();
    m.command = "chat.get_all";
    m.data["messages"] = nlohmann::json::array(); //payload vide
    m.data["id_project"] = project_id; //id qui sert côté server
    m.id_requete = request_id;

    std::optional<Message> reply = socket->send_and_wait(m);
    if(!reply){return err;}

    Message extracted_reply = *reply;
    if(extracted_reply.command != "chat.get_all.ok"){return err;} //s'assurer qu'on a le bon message

    if(!extracted_reply.data.contains("messages") || !extracted_reply.data["messages"].is_object()){return err;}

    const auto& json_chat_messages = extracted_reply.data["messages"]; //extraire les messages reçus (l'entierté des messages stockés sur la DB)

    QVector<ChatMessageObject> result;
    for(const auto& [key, chat_message_json]: json_chat_messages.items()){ //on parcourt TOUS les message de la database! Donc une boucle "for" est OK => pas besoin de regarder les IDs reçus
        //chaque message reçu est un objet json du style: { {"string", new_message_text}, {"username", username}, {"role", role}, {"time", time} }
        if(!this->message_seen_before(std::stoi(key))){
            result.append(this->create_message(
                QString::fromStdString(chat_message_json["username"]),
                QString::fromStdString(chat_message_json["role"]),
                QString::fromStdString(chat_message_json["date"]),
                QString::fromStdString(chat_message_json["text"]),
                0
            ));
            this->get_seen_ids()->emplace_back(std::stoi(key)); //mettre la clé dans vus
        }
    }
    return result;
}

//######

ChatMessageObject ChatBoxHandler::create_message(QString username, QString role, QString date, QString text, int id){
    /*
     * Créer un nouveau objet ChatMessageObject.
    */

    ChatMessageObject chat_message;
    chat_message.date = date;
    chat_message.username = username;
    chat_message.role = role;
    chat_message.text = text;
    chat_message.id = id;
    return chat_message;
}

std::string ChatBoxHandler::get_current_time(void){
    //pour avoir le temps maintenant:
    //1: prendre le temps
    auto now = std::chrono::system_clock::now(); //par copie
    std::time_t time_now = std::chrono::system_clock::to_time_t(now);

    //2: le convertir en temps de calendrier local (pas secondes depuis 1970)
    std::tm local_time;
    localtime_r(&time_now, &local_time);

    //3: formatter le résultat
    std::stringstream stream;
    stream << std::put_time(&local_time, "%d/%m/%Y %H:%M:%S"); //dd/mm/YYYY HH:MM:SS

    //4: transformer le résultat en std::string et retourner
    return stream.str();
};

QString ChatBoxHandler::qget_current_time(void){
    //wrapper qui sert pour transformer std::string en QString
    return QString::fromStdString(this->get_current_time());
}

//######


