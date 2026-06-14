#ifndef LOGBUTTON_HPP
#define LOGBUTTON_HPP
#include <QObject>
#include <string>
#include "network_src/Client.hpp"
#include "network_src/Message.hpp"


class LogButton : public QObject
{
    Q_OBJECT

    Q_PROPERTY(QString uname READ get_uname WRITE set_uname NOTIFY usernameChanged)
    Q_PROPERTY(QString upass READ get_upass WRITE set_upass NOTIFY passwordChanged)
    Q_PROPERTY(bool logged READ get_logged_in WRITE set_logged_in NOTIFY logged_inChanged)
    Q_PROPERTY(bool created READ get_created WRITE set_created NOTIFY createdChanged)
    Q_PROPERTY(ClientSocket* sock READ get_socket WRITE set_socket NOTIFY socketChanged)

private:
    QString p_uname;
    QString p_upass;

    bool logged = false;
    bool created = false;

    ClientSocket* sock = nullptr;

public:
    explicit LogButton(QObject* parent = nullptr);

    QString get_uname() const;
    QString get_upass() const;

    bool get_logged_in();
    bool get_created();

    ClientSocket* get_socket();

    void set_uname(const QString&);
    void set_upass(const QString&);
    void set_logged_in(bool);
    void set_created(bool);
    void set_socket(ClientSocket*);


    // Codes de retour explicites pour do_create_account
    enum class RegisterResult {
        Success        =  0,
        NetworkError   = -1,
        InvalidInput   = -2,
        UsernameTaken  = -3
    };

    Q_INVOKABLE bool connect_to_server();
    Message create_message(std::string command, std::string username, std::string password, int id);
    Q_INVOKABLE bool do_login();
    Q_INVOKABLE int do_create_account();

    // inspiré de l'ai
    std::string discover_server();

signals:
    void usernameChanged();
    void passwordChanged();
    void logged_inChanged();
    void createdChanged();
    void socketChanged();
};
#endif // LOGBUTTON_HPP
