#ifndef COMPASSWEBSOCKET_H
#define COMPASSWEBSOCKET_H

#include <QObject>
#include <QWebSocket>
#include <QTimer>
#include <QJsonDocument>
#include <QJsonObject>
#include <QUuid>
#include <QCryptographicHash>
#include "CompassTypes.h"

namespace Compass {

/// WebSocket-клиент для Compass.
/// Поддерживает подключение к pivot и company WS,
/// ping/pong, method_config, ack и обработку событий.
class WebSocketClient : public QObject
{
    Q_OBJECT
public:
    explicit WebSocketClient(QObject *parent = nullptr);
    ~WebSocketClient();

    /// Подключиться к company WS
    void connectToCompany(const WsConnectionInfo &info, int userId, int companyId,
                          const QString &companyToken);

    /// Отключиться
    void disconnect();

    /// Подключён ли
    bool isConnected() const;

signals:
    void connected();
    void disconnected();
    void connectionError(const QString &error);

    /// Получено новое сообщение в диалоге
    void messageReceived(const QJsonObject &messageData);

    /// Обновление левого меню
    void leftMenuUpdated(const QJsonObject &leftMenuData);

    /// Новый участник присоединился к пространству
    void userJoinedCompany(int userId);

    /// Пользователь присоединился к группе
    void userJoinedGroup(const QString &conversationKey, int userId);

    /// Диалог создан
    void conversationAdded(const QString &conversationKey);

    /// Диалог поднят вверх
    void conversationLiftedUp(const QString &conversationKey, qint64 updatedAt);

    /// Диалог прочитан
    void conversationRead(const QJsonObject &data);

    /// Приглашение в группу принято
    void inviteStatusChanged(const QJsonObject &data);

private slots:
    void onConnected();
    void onDisconnected();
    void onTextMessageReceived(const QString &message);
    void onError(QAbstractSocket::SocketError error);
    void sendPing();

private:
    void sendClientConnect();
    void sendMethodConfig();
    void sendAck(const QString &wsUniqueId);
    void handleWsMessage(const QJsonObject &msg);

    QString methodConfigJson() const;
    QString methodConfigHash() const;

    QWebSocket *m_ws;
    QTimer *m_pingTimer;

    WsConnectionInfo m_wsInfo;
    int m_userId = 0;
    int m_companyId = 0;
    QString m_companyToken;
    bool m_isConnected = false;
};

} // namespace Compass

#endif // COMPASSWEBSOCKET_H
