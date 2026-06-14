#ifndef CLIENT_HPP
#define CLIENT_HPP

#include "../../common/Message.hpp"

#include <QObject>
#include <QVariantMap>
#include <QString>

#include <optional>
#include <string>
#include <thread>
#include <atomic>
#include <mutex>
#include <condition_variable>
#include <unordered_map>

class ClientSocket : public QObject {
    Q_OBJECT

public:
    explicit ClientSocket(QObject* parent = nullptr);
    ~ClientSocket();

    Q_INVOKABLE int get_sock_int(void);
    void set_sock_int(int newSock);

    bool connect_to(const std::string& ip, int port);
    bool send_msg(const Message& msg);

    // version synchrone, mais basée sur le thread d'écoute
    std::optional<Message> send_and_wait(const Message& msg, int timeout_ms = 5000);

    void start_listening();
    Q_INVOKABLE void stop_listening();
    Q_INVOKABLE void close_socket();

signals:
    void messageReceived(QString command, QVariantMap data);
    void serverClosed(void);

private:
    int sock;

    std::thread listenerThread;
    std::atomic<bool> listening{false};

    std::mutex pendingMutex;
    std::condition_variable pendingCv;
    std::unordered_map<int, Message> pendingReplies;

    void listen_loop();
    QVariantMap json_to_variant_map(const nlohmann::json& j) const;
    QVariant json_to_variant(const nlohmann::json& j) const;
};

#endif
