#include "CompassWebSocket.h"
#include <QJsonDocument>

namespace Compass {

WebSocketClient::WebSocketClient(QObject *parent)
    : QObject(parent)
    , m_ws(new QWebSocket(QString(), QWebSocketProtocol::VersionLatest, this))
    , m_pingTimer(new QTimer(this))
{
    connect(m_ws, &QWebSocket::connected, this, &WebSocketClient::onConnected);
    connect(m_ws, &QWebSocket::disconnected, this, &WebSocketClient::onDisconnected);
    connect(m_ws, &QWebSocket::textMessageReceived, this, &WebSocketClient::onTextMessageReceived);
    connect(m_ws, QOverload<QAbstractSocket::SocketError>::of(&QWebSocket::error),
            this, &WebSocketClient::onError);
    connect(m_pingTimer, &QTimer::timeout, this, &WebSocketClient::sendPing);

    m_pingTimer->setInterval(2500); // каждые 2.5 секунды
}

WebSocketClient::~WebSocketClient()
{
    disconnect();
}

void WebSocketClient::connectToCompany(const WsConnectionInfo &info, int userId,
                                        int companyId, const QString &companyToken)
{
    m_wsInfo = info;
    m_userId = userId;
    m_companyId = companyId;
    m_companyToken = companyToken;

    QUrl wsUrl(info.url);
    QNetworkRequest request(wsUrl);
    m_ws->open(request);
}

void WebSocketClient::disconnect()
{
    m_pingTimer->stop();
    m_isConnected = false;
    if (m_ws->state() != QAbstractSocket::UnconnectedState) {
        m_ws->close();
    }
}

bool WebSocketClient::isConnected() const
{
    return m_isConnected;
}

void WebSocketClient::onConnected()
{
    sendClientConnect();
}

void WebSocketClient::onDisconnected()
{
    m_pingTimer->stop();
    m_isConnected = false;
    emit disconnected();
}

void WebSocketClient::onError(QAbstractSocket::SocketError error)
{
    Q_UNUSED(error)
    emit connectionError(m_ws->errorString());
}

void WebSocketClient::onTextMessageReceived(const QString &message)
{
    QJsonDocument doc = QJsonDocument::fromJson(message.toUtf8());
    if (!doc.isObject()) return;

    QJsonObject msg = doc.object();
    handleWsMessage(msg);
}

void WebSocketClient::handleWsMessage(const QJsonObject &msg)
{
    QString method = msg["ws_method"].toString();
    QString uniqueId = msg["ws_unique_id"].toString();

    if (method == "talking.connected") {
        m_isConnected = true;
        // Отправляем ack
        if (!uniqueId.isEmpty()) {
            sendAck(uniqueId);
        }
        m_pingTimer->start();
        emit connected();

    } else if (method == "talking.request_method_config") {
        sendMethodConfig();

    } else if (method == "talking.pong") {
        // Отправляем ack на pong
        if (!uniqueId.isEmpty()) {
            sendAck(uniqueId);
        }

    } else if (method == "action.conversation_message_list_received"
               || method == "action.conversation_message_received") {
        // Новое сообщение / список сообщений
        if (!uniqueId.isEmpty()) {
            sendAck(uniqueId);
        }
        emit messageReceived(msg["ws_data"].toObject());

    } else if (method == "event.conversation_left_menu_updated") {
        if (!uniqueId.isEmpty()) {
            sendAck(uniqueId);
        }
        emit leftMenuUpdated(msg["ws_data"].toObject());

    } else if (method == "event.user_company.user_join_company") {
        if (!uniqueId.isEmpty()) {
            sendAck(uniqueId);
        }
        int userId = msg["ws_data"].toObject()["user_id"].toInt();
        emit userJoinedCompany(userId);

    } else if (method == "event.conversation_group_user_joined") {
        if (!uniqueId.isEmpty()) {
            sendAck(uniqueId);
        }
        QJsonObject data = msg["ws_data"].toObject();
        emit userJoinedGroup(data["conversation_key"].toString(), data["user_id"].toInt());

    } else if (method == "event.conversation_added") {
        if (!uniqueId.isEmpty()) {
            sendAck(uniqueId);
        }
        emit conversationAdded(msg["ws_data"].toObject()["conversation_key"].toString());

    } else if (method == "event.conversation_lifted_up") {
        if (!uniqueId.isEmpty()) {
            sendAck(uniqueId);
        }
        QJsonObject data = msg["ws_data"].toObject();
        emit conversationLiftedUp(data["conversation_key"].toString(),
                                  data["updated_at"].toVariant().toLongLong());

    } else if (method == "event.conversation_read") {
        if (!uniqueId.isEmpty()) {
            sendAck(uniqueId);
        }
        emit conversationRead(msg["ws_data"].toObject());

    } else if (method == "event.conversation_invite_status_changed") {
        if (!uniqueId.isEmpty()) {
            sendAck(uniqueId);
        }
        emit inviteStatusChanged(msg["ws_data"].toObject());

    } else {
        // Неизвестный метод — просто подтверждаем
        if (!uniqueId.isEmpty()) {
            sendAck(uniqueId);
        }
    }
}

void WebSocketClient::sendClientConnect()
{
    QJsonObject msg;
    msg["version"] = 1;
    msg["ws_method"] = "client.connect";

    QJsonObject wsData;
    wsData["token"] = m_wsInfo.token;
    wsData["user_id"] = m_userId;
    wsData["platform"] = "electron";
    wsData["device"] = "qt_widget";
    wsData["app_version"] = "5.15.5";
    wsData["method_config_hash"] = methodConfigHash();

    msg["ws_data"] = wsData;

    QJsonDocument doc(msg);
    m_ws->sendTextMessage(doc.toJson(QJsonDocument::Compact));
}

QString WebSocketClient::methodConfigJson() const
{
    return QStringLiteral(
        "{\"action.conversation_message_received\":1,"
        "\"action.conversation_message_list_received\":1,"
        "\"event.conversation_added\":1,"
        "\"event.conversation_group_user_joined\":1,"
        "\"event.conversation_invite_status_changed\":1,"
        "\"event.conversation_left_menu_updated\":1,"
        "\"event.conversation_lifted_up\":1,"
        "\"event.conversation_read\":1,"
        "\"talking.connected\":1,"
        "\"talking.pong\":1,"
        "\"event.user_company.user_join_company\":1,"
        "\"event.member.menu.new_notification\":1}"
    );
}

QString WebSocketClient::methodConfigHash() const
{
    QByteArray hash = QCryptographicHash::hash(
        methodConfigJson().toUtf8(), QCryptographicHash::Sha1);
    return hash.toHex();
}

void WebSocketClient::sendMethodConfig()
{
    QJsonObject msg;
    msg["version"] = 1;
    msg["ws_method"] = "client.send_method_config";

    QJsonObject wsData;
    // method_config передаётся как строка (JSON внутри JSON)
    wsData["method_config"] = methodConfigJson();
    wsData["method_config_hash"] = methodConfigHash();

    msg["ws_data"] = wsData;

    QJsonDocument doc(msg);
    m_ws->sendTextMessage(doc.toJson(QJsonDocument::Compact));
}

void WebSocketClient::sendAck(const QString &wsUniqueId)
{
    QJsonObject msg;
    msg["ws_method"] = "client.ack";

    QJsonObject wsData;
    wsData["ws_unique_id"] = wsUniqueId;
    msg["ws_data"] = wsData;

    QJsonDocument doc(msg);
    m_ws->sendTextMessage(doc.toJson(QJsonDocument::Compact));
}

void WebSocketClient::sendPing()
{
    QJsonObject msg;
    msg["ws_method"] = "client.ping";

    QJsonObject wsData;
    wsData["uid"] = QUuid::createUuid().toString(QUuid::WithoutBraces);
    msg["ws_data"] = wsData;

    msg["ws_unique_id"] = QUuid::createUuid().toString(QUuid::WithoutBraces);

    QJsonDocument doc(msg);
    m_ws->sendTextMessage(doc.toJson(QJsonDocument::Compact));
}

} // namespace Compass
