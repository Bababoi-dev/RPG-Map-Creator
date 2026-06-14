// ===============================
// SocketHolder
// ===============================
#include "socketholder.hpp"

SocketHolder::SocketHolder(QObject* parent)
    : QObject(parent), sock(new ClientSocket(this)) {
    // Vérifie que l'allocation a réussi (défensif, new ne retourne pas nullptr en C++ standard mais lève std::bad_alloc)
    if (!sock) {
        qCritical() << "SocketHolder: échec d'allocation de ClientSocket";
        }
    }

ClientSocket* SocketHolder::get_holder_socket() {
    return sock;
}

void SocketHolder::set_holder_socket(ClientSocket* newSocket) {
    if (!newSocket) {
        qWarning() << "SocketHolder::set_holder_socket: tentative d'affectation d'un socket nul ignorée";
        return;
    }
    sock = newSocket;
    emit holder_socketChanged();
}
