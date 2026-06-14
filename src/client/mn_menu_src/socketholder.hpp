#ifndef SOCKETHOLDER_HPP
#define SOCKETHOLDER_HPP
#include <QObject>
#include <network_src/Client.hpp>

class SocketHolder : public QObject
{
    Q_OBJECT
    Q_PROPERTY(ClientSocket* sock READ get_holder_socket WRITE set_holder_socket NOTIFY holder_socketChanged)

private:
    ClientSocket* sock;

public:
    explicit SocketHolder(QObject* parent = nullptr);

    Q_INVOKABLE ClientSocket* get_holder_socket();
    Q_INVOKABLE void set_holder_socket(ClientSocket*);

signals:
    void holder_socketChanged();
};
#endif // SOCKETHOLDER_HPP
