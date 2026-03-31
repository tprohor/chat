#include "CompassApiClient.h"
#include <QFile>
#include <QFileInfo>
#include <QMimeDatabase>

namespace Compass {

ApiClient::ApiClient(const QString &domain, QObject *parent)
    : QObject(parent)
    , m_nam(new QNetworkAccessManager(this))
    , m_domain(domain)
{
    // Генерируем device_id один раз
    m_tokens.deviceId = QUuid::createUuid().toString(QUuid::WithoutBraces);
}

QString ApiClient::pivotUrl() const
{
    return QStringLiteral("https://%1").arg(m_domain);
}

QString ApiClient::companyUrl(int companyId) const
{
    return QStringLiteral("https://%1/d1/%2").arg(m_domain).arg(companyId);
}

QMap<QString, QString> ApiClient::commonHeaders(const QString &authToken) const
{
    QMap<QString, QString> headers;
    headers["Authorization"] = authToken.isEmpty() ? "None" : authToken;
    headers["Authorization-Control"] = "no-clear,suppress-401";
    headers["X-Bm-Device-Id"] = m_tokens.deviceId;
    headers["User-Agent"] = "Compass (5.15.5) Qt SupportWidget";
    headers["Content-Type"] = "application/x-www-form-urlencoded; charset=UTF-8";
    headers["Accept"] = "application/json";
    return headers;
}

QNetworkReply *ApiClient::postRequest(const QString &url, const QUrlQuery &params,
                                       const QString &authToken, bool isCompanyApi)
{
    Q_UNUSED(isCompanyApi)
    QNetworkRequest request = QNetworkRequest(QUrl(url));
    auto headers = commonHeaders(authToken);
    for (auto it = headers.constBegin(); it != headers.constEnd(); ++it) {
        request.setRawHeader(it.key().toUtf8(), it.value().toUtf8());
    }

    QByteArray postData = params.query(QUrl::FullyEncoded).toUtf8();
    return m_nam->post(request, postData);
}

QNetworkReply *ApiClient::postMultipart(const QString &url, QHttpMultiPart *multiPart,
                                          const QString &authToken)
{
    QNetworkRequest request = QNetworkRequest(QUrl(url));
    request.setRawHeader("Authorization", authToken.toUtf8());
    request.setRawHeader("Authorization-Control", "no-clear,suppress-401");
    request.setRawHeader("X-Bm-Device-Id", m_tokens.deviceId.toUtf8());
    request.setRawHeader("User-Agent", "Compass (5.15.5) Qt SupportWidget");
    request.setRawHeader("Accept", "application/json");

    return m_nam->post(request, multiPart);
}

void ApiClient::processActions(const QJsonArray &actions)
{
    for (const auto &actionVal : actions) {
        QJsonObject action = actionVal.toObject();
        QString type = action["type"].toString();

        if (type == "authorization") {
            QJsonObject data = action["data"].toObject();
            if (data["action"].toString() == "set") {
                QJsonObject inner = data["data"].toObject();
                QString unique = inner["unique"].toString();
                QString token = inner["token"].toString();

                if (unique == "pivot_authorization_token") {
                    m_tokens.pivotToken = token;
                } else if (unique.endsWith("_company_authorization_token")) {
                    m_tokens.companyToken = token;
                }
                emit tokenUpdated(unique, token);
            }
        } else if (type == "profile") {
            QJsonObject data = action["data"].toObject();
            m_tokens.userId = data["user_id"].toInt();
            if (data.contains("user")) {
                m_tokens.fullName = data["user"].toObject()["full_name"].toString();
            }
        }
    }
}

void ApiClient::handleNetworkError(QNetworkReply *reply, const QString &method)
{
    if (reply->error() != QNetworkReply::NoError) {
        emit errorOccurred(method, reply->error(), reply->errorString());
    }
}

// ── Аутентификация (onpremiseweb) ──

void ApiClient::startAuth()
{
    QString url = pivotUrl() + "/pivot/api/onpremiseweb/global/start/";
    QUrlQuery params;

    QNetworkReply *reply = postRequest(url, params, "None");
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        reply->deleteLater();
        if (reply->error() != QNetworkReply::NoError) {
            emit startAuthFinished(false, QJsonObject());
            return;
        }
        QJsonDocument doc = QJsonDocument::fromJson(reply->readAll());
        QJsonObject root = doc.object();

        bool ok = (root["status"].toString() == "ok");
        QJsonObject response = root["response"].toObject();
        emit startAuthFinished(ok, response);
    });
}

void ApiClient::beginMailAuth(const QString &mail, const QString &joinLink)
{
    // Инициация аутентификации по почте — возвращает auth_key и stage=entering_password
    QString url = pivotUrl() + "/pivot/api/onpremiseweb/auth/mail/begin/";
    QUrlQuery params;
    params.addQueryItem("mail", mail);
    if (!joinLink.isEmpty()) {
        params.addQueryItem("join_link", joinLink);
    }

    QNetworkReply *reply = postRequest(url, params, "None");
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        reply->deleteLater();
        QJsonDocument doc = QJsonDocument::fromJson(reply->readAll());
        QJsonObject root = doc.object();

        bool ok = (root["status"].toString() == "ok");
        QJsonObject response = root["response"].toObject();
        QJsonObject authInfo = response["auth_info"].toObject();
        QString authKey = authInfo["auth_key"].toString();
        emit mailAuthBegun(ok, authKey, authInfo);
    });
}

void ApiClient::confirmFullAuthPassword(const QString &authKey, const QString &password)
{
    // Подтверждение паролем — переводит stage в entering_code
    QString url = pivotUrl() + "/pivot/api/onpremiseweb/auth/mail/confirmFullAuthPassword/";
    QUrlQuery params;
    params.addQueryItem("auth_key", authKey);
    params.addQueryItem("password", password);

    QNetworkReply *reply = postRequest(url, params, "None");
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        reply->deleteLater();
        QJsonDocument doc = QJsonDocument::fromJson(reply->readAll());
        QJsonObject root = doc.object();

        bool ok = (root["status"].toString() == "ok");
        QJsonObject response = root["response"].toObject();
        QJsonObject authInfo = response["auth_info"].toObject();
        QString newAuthKey = authInfo["auth_key"].toString();
        emit fullAuthPasswordConfirmed(ok, newAuthKey, authInfo);
    });
}

void ApiClient::confirmFullAuthCode(const QString &authKey, const QString &code,
                                     const QString &joinLinkUniq)
{
    // Подтверждение кодом из почты — возвращает authentication_token
    QString url = pivotUrl() + "/pivot/api/onpremiseweb/auth/mail/confirmFullAuthCode/";
    QUrlQuery params;
    params.addQueryItem("auth_key", authKey);
    params.addQueryItem("code", code);
    if (!joinLinkUniq.isEmpty()) {
        params.addQueryItem("join_link_uniq", joinLinkUniq);
    }

    QNetworkReply *reply = postRequest(url, params, "None");
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        reply->deleteLater();
        QJsonDocument doc = QJsonDocument::fromJson(reply->readAll());
        QJsonObject root = doc.object();

        bool ok = (root["status"].toString() == "ok");
        QJsonObject response = root["response"].toObject();
        QString authToken = response["authentication_token"].toString();
        bool needFillProfile = response["need_fill_profile"].toInt() == 1;
        emit fullAuthCodeConfirmed(ok, authToken, needFillProfile, response);
    });
}

void ApiClient::generateToken(int loginType)
{
    // Генерация токена для аутентификации в приложение
    QString url = pivotUrl() + "/pivot/api/onpremiseweb/auth/generateToken/";
    QUrlQuery params;
    if (loginType > 0) {
        params.addQueryItem("login_type", QString::number(loginType));
    }

    QNetworkReply *reply = postRequest(url, params, m_tokens.pivotToken);
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        reply->deleteLater();
        QJsonDocument doc = QJsonDocument::fromJson(reply->readAll());
        QJsonObject root = doc.object();

        bool ok = (root["status"].toString() == "ok");
        QJsonObject response = root["response"].toObject();
        QString authToken = response["authentication_token"].toString();
        qint64 expiresAt = response["expires_at"].toVariant().toLongLong();
        emit tokenGenerated(ok, authToken, expiresAt);
    });
}

void ApiClient::setProfile(const QString &name)
{
    // Заполнение профиля нового пользователя (имя)
    QString url = pivotUrl() + "/pivot/api/v1/auth/setProfile";
    QUrlQuery params;
    params.addQueryItem("name", name);

    QNetworkReply *reply = postRequest(url, params, m_tokens.pivotToken);
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        reply->deleteLater();
        QJsonDocument doc = QJsonDocument::fromJson(reply->readAll());
        QJsonObject root = doc.object();

        if (root.contains("actions")) {
            processActions(root["actions"].toArray());
        }

        bool ok = (root["status"].toString() == "ok");
        emit profileSet(ok);
    });
}

void ApiClient::acceptInviteLink(const QString &joinLinkHash)
{
    // Используем API для принятия приглашения по ссылке.
    // Эндпоинт: POST /pivot/api/v2/joinlink/accept
    QString url = pivotUrl() + "/pivot/api/v2/joinlink/accept";
    QUrlQuery params;
    params.addQueryItem("join_link", QStringLiteral("https://%1/join/%2/").arg(m_domain, joinLinkHash));

    QNetworkReply *reply = postRequest(url, params, m_tokens.pivotToken);
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        reply->deleteLater();
        QJsonDocument doc = QJsonDocument::fromJson(reply->readAll());
        QJsonObject root = doc.object();

        if (root.contains("actions")) {
            processActions(root["actions"].toArray());
        }

        bool ok = (root["status"].toString() == "ok");
        emit inviteLinkAccepted(ok, root.contains("response") ? root["response"].toObject() : QJsonObject());
    });
}

void ApiClient::getCompanyList()
{
    QString url = pivotUrl() + "/pivot/api/v1/company/getList";
    QUrlQuery params;
    params.addQueryItem("only_active", "1");

    QNetworkReply *reply = postRequest(url, params, m_tokens.pivotToken);
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        reply->deleteLater();
        QJsonDocument doc = QJsonDocument::fromJson(reply->readAll());
        QJsonObject root = doc.object();

        if (root.contains("actions")) {
            processActions(root["actions"].toArray());
        }

        bool ok = (root["status"].toString() == "ok");
        QJsonArray list = root["response"].toObject()["company_list"].toArray();
        emit companyListReceived(ok, list);
    });
}

void ApiClient::getUserCompanySessionToken(int companyId)
{
    QString url = pivotUrl() + "/pivot/api/v1/pivot/security/getUserCompanySessionToken";
    QUrlQuery params;
    params.addQueryItem("company_id", QString::number(companyId));

    QNetworkReply *reply = postRequest(url, params, m_tokens.pivotToken);
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        reply->deleteLater();
        QJsonDocument doc = QJsonDocument::fromJson(reply->readAll());
        QJsonObject root = doc.object();

        bool ok = (root["status"].toString() == "ok");
        QString token = root["response"].toObject()["user_company_session_token"].toString();
        emit companySessionTokenReceived(ok, token);
    });
}

void ApiClient::loginToCompany(int companyId, int userId, const QString &sessionToken)
{
    QString url = companyUrl(companyId) + "/api/v1/auth/tryLogin";
    QUrlQuery params;
    params.addQueryItem("user_id", QString::number(userId));
    params.addQueryItem("user_company_session_token", sessionToken);

    QNetworkReply *reply = postRequest(url, params, m_tokens.pivotToken);
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        reply->deleteLater();
        QJsonDocument doc = QJsonDocument::fromJson(reply->readAll());
        QJsonObject root = doc.object();

        if (root.contains("actions")) {
            processActions(root["actions"].toArray());
        }

        bool ok = (root["status"].toString() == "ok");
        emit companyLoginFinished(ok, m_tokens.companyToken);
    });
}

void ApiClient::companyDoStart(int companyId)
{
    QString url = companyUrl(companyId) + "/api/v1/global/doStart";
    QUrlQuery params;

    QNetworkRequest request = QNetworkRequest(QUrl(url));
    auto headers = commonHeaders(m_tokens.companyToken);
    for (auto it = headers.constBegin(); it != headers.constEnd(); ++it) {
        request.setRawHeader(it.key().toUtf8(), it.value().toUtf8());
    }
    request.setRawHeader("X-Compass-Method-Version", "2");

    QByteArray postData = params.query(QUrl::FullyEncoded).toUtf8();
    QNetworkReply *reply = m_nam->post(request, postData);

    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        reply->deleteLater();
        QJsonDocument doc = QJsonDocument::fromJson(reply->readAll());
        QJsonObject root = doc.object();

        if (root.contains("actions")) {
            processActions(root["actions"].toArray());
        }

        bool ok = (root["status"].toString() == "ok");
        emit companyDoStartFinished(ok, root.contains("response") ? root["response"].toObject() : QJsonObject());
    });
}

void ApiClient::pivotDoStart()
{
    QString url = pivotUrl() + "/pivot/api/v1/global/doStart";
    QUrlQuery params;
    params.addQueryItem("lang", "ru");
    params.addQueryItem("app_version", "5.15.5");
    params.addQueryItem("platform", "electron");

    QNetworkReply *reply = postRequest(url, params, m_tokens.pivotToken);
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        reply->deleteLater();
        QJsonDocument doc = QJsonDocument::fromJson(reply->readAll());
        QJsonObject root = doc.object();

        bool ok = (root["status"].toString() == "ok");
        emit pivotDoStartFinished(ok, root.contains("response") ? root["response"].toObject() : QJsonObject());
    });
}

// ── Чаты ──

void ApiClient::getLeftMenu(int companyId)
{
    QString url = companyUrl(companyId) + "/api/v1/conversations/getLeftMenu";
    QUrlQuery params;
    params.addQueryItem("limit", "200");

    QNetworkReply *reply = postRequest(url, params, m_tokens.companyToken);
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        reply->deleteLater();
        QJsonDocument doc = QJsonDocument::fromJson(reply->readAll());
        QJsonObject root = doc.object();
        bool ok = (root["status"].toString() == "ok");

        QVector<Conversation> conversations;
        QJsonArray list = root["response"].toObject()["left_menu_list"].toArray();
        for (const auto &item : list) {
            QJsonObject obj = item.toObject();
            Conversation conv;
            conv.conversationKey = obj["conversation_key"].toString();
            conv.type = obj["type"].toString();
            conv.unreadCount = obj["unread_count"].toInt();
            conv.isUnread = obj["is_unread"].toInt() != 0;
            conv.updatedAt = obj["updated_at"].toVariant().toLongLong();

            QJsonObject data = obj["data"].toObject();
            conv.name = data["name"].toString();
            conv.membersCount = data["members_count"].toInt();

            QJsonArray usersArr = obj["users"].toArray();
            for (const auto &u : usersArr) {
                conv.users.append(u.toInt());
            }

            conversations.append(conv);
        }

        emit leftMenuReceived(ok, conversations);
    });
}

void ApiClient::getConversations(int companyId, const QStringList &conversationKeys)
{
    QString url = companyUrl(companyId) + "/api/v2/conversations/get";
    QUrlQuery params;
    for (const QString &key : conversationKeys) {
        params.addQueryItem("conversation_key_list[]", key);
    }

    QNetworkReply *reply = postRequest(url, params, m_tokens.companyToken);
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        reply->deleteLater();
        QJsonDocument doc = QJsonDocument::fromJson(reply->readAll());
        QJsonObject root = doc.object();
        bool ok = (root["status"].toString() == "ok");

        QVector<Conversation> conversations;
        QJsonArray list = root["response"].toObject()["conversation_meta_list"].toArray();
        for (const auto &item : list) {
            QJsonObject obj = item.toObject();
            Conversation conv;
            conv.conversationKey = obj["conversation_key"].toString();
            conv.type = obj["type"].toString();

            QJsonObject data = obj["data"].toObject();
            conv.name = data["name"].toString();
            conv.membersCount = data["members_count"].toInt();

            QJsonArray usersArr = obj["users"].toArray();
            for (const auto &u : usersArr) {
                conv.users.append(u.toInt());
            }

            conversations.append(conv);
        }

        emit conversationsReceived(ok, conversations);
    });
}

void ApiClient::createGroup(int companyId, const QString &name, const QString &description)
{
    QString url = companyUrl(companyId) + "/api/v2/conversations/groups/add";
    QUrlQuery params;
    params.addQueryItem("name", name);
    if (!description.isEmpty()) {
        params.addQueryItem("description", description);
    }

    QNetworkReply *reply = postRequest(url, params, m_tokens.companyToken);
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        reply->deleteLater();
        QJsonDocument doc = QJsonDocument::fromJson(reply->readAll());
        QJsonObject root = doc.object();
        bool ok = (root["status"].toString() == "ok");

        Conversation conv;
        if (ok) {
            QJsonObject obj = root["response"].toObject()["conversation"].toObject();
            conv.conversationKey = obj["conversation_key"].toString();
            conv.type = obj["type"].toString();

            QJsonObject data = obj["data"].toObject();
            conv.name = data["name"].toString();
            conv.membersCount = data["members_count"].toInt();

            QJsonArray usersArr = obj["users"].toArray();
            for (const auto &u : usersArr) {
                conv.users.append(u.toInt());
            }
        }

        emit groupCreated(ok, conv);
    });
}

void ApiClient::getMemberList(int companyId)
{
    QString url = companyUrl(companyId) + "/api/v2/member/getList";
    QUrlQuery params;
    params.addQueryItem("limit", "200");

    QNetworkReply *reply = postRequest(url, params, m_tokens.companyToken);
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        reply->deleteLater();
        QJsonDocument doc = QJsonDocument::fromJson(reply->readAll());
        QJsonObject root = doc.object();
        bool ok = (root["status"].toString() == "ok");

        QVector<int> memberIds;
        QString signature;

        QJsonArray list = root["response"].toObject()["member_list"].toArray();
        for (const auto &item : list) {
            memberIds.append(item.toInt());
        }

        if (root.contains("actions")) {
            QJsonArray actions = root["actions"].toArray();
            for (const auto &a : actions) {
                QJsonObject obj = a.toObject();
                if (obj["type"].toString() == "users") {
                    signature = obj["data"].toObject()["signature"].toString();
                }
            }
        }

        emit memberListReceived(ok, memberIds, signature);
    });
}

void ApiClient::getMemberBatchingList(int companyId, const QVector<int> &userIds)
{
    QString url = companyUrl(companyId) + "/api/v1/company/member/getBatchingList";
    QUrlQuery params;

    // Формируем batch_user_list как JSON
    QJsonArray userArray;
    for (int id : userIds) {
        userArray.append(id);
    }
    QJsonArray batchArray;
    QJsonObject batchObj;
    batchObj["user_list"] = userArray;
    batchArray.append(batchObj);

    params.addQueryItem("batch_user_list", QJsonDocument(batchArray).toJson(QJsonDocument::Compact));

    QNetworkReply *reply = postRequest(url, params, m_tokens.companyToken);
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        reply->deleteLater();
        QJsonDocument doc = QJsonDocument::fromJson(reply->readAll());
        QJsonObject root = doc.object();
        bool ok = (root["status"].toString() == "ok");

        QVector<MemberInfo> members;
        QJsonArray list = root["response"].toObject()["member_list"].toArray();
        for (const auto &item : list) {
            QJsonObject obj = item.toObject();
            MemberInfo info;
            info.userId = obj["user_id"].toInt();
            info.fullName = obj["full_name"].toString();
            info.roleName = obj["role_name"].toString();
            info.avatarColor = obj["avatar_color"].toString();
            info.description = obj["description"].toString();
            if (obj.contains("badge")) {
                info.badgeContent = obj["badge"].toObject()["content"].toString();
            }
            members.append(info);
        }

        emit memberBatchingListReceived(ok, members);
    });
}

void ApiClient::getAllowedUsersForInvite(int companyId, const QVector<int> &userIds)
{
    QString url = companyUrl(companyId) + "/api/v1/invites/getAllowedUsersForInvite";
    QUrlQuery params;
    for (int id : userIds) {
        params.addQueryItem("user_list[]", QString::number(id));
    }

    QNetworkReply *reply = postRequest(url, params, m_tokens.companyToken);
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        reply->deleteLater();
        QJsonDocument doc = QJsonDocument::fromJson(reply->readAll());
        QJsonObject root = doc.object();
        bool ok = (root["status"].toString() == "ok");

        QVector<int> allowed;
        QString signature = root["response"].toObject()["signature"].toString();
        QJsonArray list = root["response"].toObject()["allowed_user_list"].toArray();
        for (const auto &item : list) {
            allowed.append(item.toInt());
        }

        emit allowedUsersReceived(ok, allowed, signature);
    });
}

void ApiClient::addUsersToGroup(int companyId, const QString &conversationKey,
                                 const QString &signature, const QVector<int> &userIds)
{
    QString url = companyUrl(companyId) + "/api/v2/conversations/invites/addBatching";
    QUrlQuery params;
    params.addQueryItem("conversation_key", conversationKey);
    params.addQueryItem("signature", signature);
    for (int id : userIds) {
        params.addQueryItem("batch_user_list[]", QString::number(id));
    }

    QNetworkReply *reply = postRequest(url, params, m_tokens.companyToken);
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        reply->deleteLater();
        QJsonDocument doc = QJsonDocument::fromJson(reply->readAll());
        QJsonObject root = doc.object();
        bool ok = (root["status"].toString() == "ok");
        emit usersAddedToGroup(ok);
    });
}

// ── Сообщения ──

void ApiClient::sendMessage(int companyId, const QString &conversationKey,
                             const QString &text, const QString &fileKey,
                             const QString &fileName)
{
    QString url = companyUrl(companyId) + "/api/v1/conversations/addMessage";
    QUrlQuery params;
    params.addQueryItem("conversation_key", conversationKey);

    QString clientMsgId = QUuid::createUuid().toString(QUuid::WithoutBraces);
    params.addQueryItem("client_message_list[0][client_message_id]", clientMsgId);
    params.addQueryItem("client_message_list[0][text]", text);
    params.addQueryItem("client_message_list[0][order]", "0");

    if (!fileKey.isEmpty()) {
        params.addQueryItem("client_message_list[0][file_key]", fileKey);
        if (!fileName.isEmpty()) {
            params.addQueryItem("client_message_list[0][file_name]", fileName);
        }
    }

    QNetworkRequest request = QNetworkRequest(QUrl(url));
    auto headers = commonHeaders(m_tokens.companyToken);
    for (auto it = headers.constBegin(); it != headers.constEnd(); ++it) {
        request.setRawHeader(it.key().toUtf8(), it.value().toUtf8());
    }
    request.setRawHeader("Long-Message-Support", "1");
    request.setRawHeader("X-Compass-Method-Version", "2");
    request.setRawHeader("IS-DUPLICATE-CLIENT-MESSAGE-ID-ERROR", "1");

    QByteArray postData = params.query(QUrl::FullyEncoded).toUtf8();
    QNetworkReply *reply = m_nam->post(request, postData);

    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        reply->deleteLater();
        QJsonDocument doc = QJsonDocument::fromJson(reply->readAll());
        QJsonObject root = doc.object();
        bool ok = (root["status"].toString() == "ok");

        Message msg;
        if (ok) {
            QJsonArray list = root["response"].toObject()["message_list"].toArray();
            if (!list.isEmpty()) {
                QJsonObject obj = list.first().toObject();
                msg.messageKey = obj["message_key"].toString();
                msg.conversationKey = obj["conversation_key"].toString();
                msg.clientMessageId = obj["client_message_id"].toString();
                msg.text = obj["text"].toString();
                msg.type = obj["type"].toString();
                msg.senderId = obj["sender_id"].toInt();
                msg.createdAt = obj["created_at"].toVariant().toLongLong();
                msg.blockId = obj["block_id"].toInt();
                msg.messageIndex = obj["message_index"].toInt();
            }
        }

        emit messageSent(ok, msg);
    });
}

void ApiClient::getMessages(int companyId, const QString &conversationKey,
                             const QVector<int> &blockIds)
{
    QString url = companyUrl(companyId) + "/api/v2/conversations/feed/getMessages";
    QUrlQuery params;
    params.addQueryItem("conversation_key", conversationKey);

    if (blockIds.isEmpty()) {
        params.addQueryItem("block_id_list[]", "0");
        params.addQueryItem("block_id_list[]", "1");
    } else {
        for (int id : blockIds) {
            params.addQueryItem("block_id_list[]", QString::number(id));
        }
    }

    QNetworkReply *reply = postRequest(url, params, m_tokens.companyToken);
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        reply->deleteLater();
        QJsonDocument doc = QJsonDocument::fromJson(reply->readAll());
        QJsonObject root = doc.object();
        bool ok = (root["status"].toString() == "ok");

        QVector<Message> messages;
        QJsonArray list = root["response"].toObject()["message_list"].toArray();
        for (const auto &item : list) {
            QJsonObject obj = item.toObject();
            Message msg;
            msg.messageKey = obj["message_key"].toString();
            msg.conversationKey = obj["conversation_key"].toString();
            msg.clientMessageId = obj["client_message_id"].toString();
            msg.text = obj["text"].toString();
            msg.type = obj["type"].toString();
            msg.senderId = obj["sender_id"].toInt();
            msg.createdAt = obj["created_at"].toVariant().toLongLong();
            msg.blockId = obj["block_id"].toInt();
            msg.messageIndex = obj["message_index"].toInt();
            msg.isEdited = obj["is_edited"].toInt() != 0;

            // Проверяем наличие файла в data
            QJsonObject data = obj["data"].toObject();
            if (data.contains("file_key")) {
                msg.fileKey = data["file_key"].toString();
                msg.fileName = data["file_name"].toString();
                msg.fileUrl = data["url"].toString();
                msg.fileType = data["file_type"].toString();
            }

            messages.append(msg);
        }

        // Сортируем по message_index
        std::sort(messages.begin(), messages.end(),
                  [](const Message &a, const Message &b) {
                      return a.messageIndex < b.messageIndex;
                  });

        emit messagesReceived(ok, messages);
    });
}

void ApiClient::markAsRead(int companyId, const QString &messageKey)
{
    QString url = companyUrl(companyId) + "/api/v1/conversations/doRead";
    QUrlQuery params;
    params.addQueryItem("message_key", messageKey);

    QNetworkReply *reply = postRequest(url, params, m_tokens.companyToken);
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        reply->deleteLater();
        QJsonDocument doc = QJsonDocument::fromJson(reply->readAll());
        QJsonObject root = doc.object();
        bool ok = (root["status"].toString() == "ok");
        emit dialogMarkedAsRead(ok);
    });
}

// ── Файлы ──

void ApiClient::getFileUploadInfo(int companyId, int fileSource)
{
    QString url = companyUrl(companyId) + "/api/v1/files/getInfoForUpload";
    QUrlQuery params;
    params.addQueryItem("file_source", QString::number(fileSource));

    QNetworkRequest request = QNetworkRequest(QUrl(url));
    auto headers = commonHeaders(m_tokens.companyToken);
    for (auto it = headers.constBegin(); it != headers.constEnd(); ++it) {
        request.setRawHeader(it.key().toUtf8(), it.value().toUtf8());
    }
    request.setRawHeader("X-Compass-Method-Version", "2");

    QByteArray postData = params.query(QUrl::FullyEncoded).toUtf8();
    QNetworkReply *reply = m_nam->post(request, postData);

    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        reply->deleteLater();
        QJsonDocument doc = QJsonDocument::fromJson(reply->readAll());
        QJsonObject root = doc.object();
        bool ok = (root["status"].toString() == "ok");

        FileUploadInfo info;
        if (ok) {
            info.nodeUrl = root["response"].toObject()["url"].toString();
            info.uploadToken = root["response"].toObject()["token"].toString();
        }

        emit fileUploadInfoReceived(ok, info);
    });
}

void ApiClient::uploadFile(const QString &nodeUrl, const QString &uploadToken,
                            const QString &filePath, const QString &originalFileName)
{
    QFile *file = new QFile(filePath);
    if (!file->open(QIODevice::ReadOnly)) {
        delete file;
        emit fileUploaded(false, UploadedFile());
        return;
    }

    QHttpMultiPart *multiPart = new QHttpMultiPart(QHttpMultiPart::FormDataType);

    // token part
    QHttpPart tokenPart;
    tokenPart.setHeader(QNetworkRequest::ContentDispositionHeader,
                        QVariant("form-data; name=\"token\""));
    tokenPart.setBody(uploadToken.toUtf8());
    multiPart->append(tokenPart);

    // original_file_name part
    QHttpPart namePart;
    namePart.setHeader(QNetworkRequest::ContentDispositionHeader,
                       QVariant("form-data; name=\"original_file_name\""));
    namePart.setBody(originalFileName.toUtf8());
    multiPart->append(namePart);

    // file part
    QHttpPart filePart;
    QMimeDatabase mimeDb;
    QString mimeType = mimeDb.mimeTypeForFile(filePath).name();
    filePart.setHeader(QNetworkRequest::ContentTypeHeader, QVariant(mimeType));
    filePart.setHeader(QNetworkRequest::ContentDispositionHeader,
                       QVariant(QString("form-data; name=\"file\"; filename=\"%1\"").arg(originalFileName)));
    filePart.setBodyDevice(file);
    file->setParent(multiPart); // will be deleted with multiPart
    multiPart->append(filePart);

    QString uploadUrl = nodeUrl + "api/v1/files/tryUpload";
    QNetworkReply *reply = postMultipart(uploadUrl, multiPart, m_tokens.companyToken);
    multiPart->setParent(reply); // will be deleted with reply

    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        reply->deleteLater();
        QJsonDocument doc = QJsonDocument::fromJson(reply->readAll());
        QJsonObject root = doc.object();
        bool ok = (root["status"].toString() == "ok");

        UploadedFile uploaded;
        if (ok) {
            QJsonObject fileObj = root["response"].toObject()["file"].toObject();
            uploaded.fileKey = fileObj["file_key"].toString();
            uploaded.fileName = fileObj["file_name"].toString();
            uploaded.fileExtension = fileObj["file_extension"].toString();
            uploaded.fileUrl = fileObj["url"].toString();
            uploaded.fileType = fileObj["type"].toString();
            uploaded.sizeKb = fileObj["size_kb"].toInt();
        }

        emit fileUploaded(ok, uploaded);
    });
}

void ApiClient::uploadFileData(const QString &nodeUrl, const QString &uploadToken,
                                const QByteArray &data, const QString &fileName,
                                const QString &mimeType)
{
    QHttpMultiPart *multiPart = new QHttpMultiPart(QHttpMultiPart::FormDataType);

    // token part
    QHttpPart tokenPart;
    tokenPart.setHeader(QNetworkRequest::ContentDispositionHeader,
                        QVariant("form-data; name=\"token\""));
    tokenPart.setBody(uploadToken.toUtf8());
    multiPart->append(tokenPart);

    // original_file_name part
    QHttpPart namePart;
    namePart.setHeader(QNetworkRequest::ContentDispositionHeader,
                       QVariant("form-data; name=\"original_file_name\""));
    namePart.setBody(fileName.toUtf8());
    multiPart->append(namePart);

    // file part (from raw data)
    QHttpPart filePart;
    filePart.setHeader(QNetworkRequest::ContentTypeHeader, QVariant(mimeType));
    filePart.setHeader(QNetworkRequest::ContentDispositionHeader,
                       QVariant(QString("form-data; name=\"file\"; filename=\"%1\"").arg(fileName)));
    filePart.setBody(data);
    multiPart->append(filePart);

    QString uploadUrl = nodeUrl + "api/v1/files/tryUpload";
    QNetworkReply *reply = postMultipart(uploadUrl, multiPart, m_tokens.companyToken);
    multiPart->setParent(reply);

    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        reply->deleteLater();
        QJsonDocument doc = QJsonDocument::fromJson(reply->readAll());
        QJsonObject root = doc.object();
        bool ok = (root["status"].toString() == "ok");

        UploadedFile uploaded;
        if (ok) {
            QJsonObject fileObj = root["response"].toObject()["file"].toObject();
            uploaded.fileKey = fileObj["file_key"].toString();
            uploaded.fileName = fileObj["file_name"].toString();
            uploaded.fileExtension = fileObj["file_extension"].toString();
            uploaded.fileUrl = fileObj["url"].toString();
            uploaded.fileType = fileObj["type"].toString();
            uploaded.sizeKb = fileObj["size_kb"].toInt();
        }

        emit fileUploaded(ok, uploaded);
    });
}

void ApiClient::getFileBatching(int companyId, const QStringList &fileKeys)
{
    QString url = companyUrl(companyId) + "/api/v1/files/getBatching";
    QUrlQuery params;
    for (const QString &key : fileKeys) {
        params.addQueryItem("file_key_list[]", key);
    }

    QNetworkReply *reply = postRequest(url, params, m_tokens.companyToken);
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        reply->deleteLater();
        QJsonDocument doc = QJsonDocument::fromJson(reply->readAll());
        QJsonObject root = doc.object();
        bool ok = (root["status"].toString() == "ok");

        QVector<UploadedFile> files;
        QJsonArray list = root["response"].toObject()["file_list"].toArray();
        for (const auto &item : list) {
            QJsonObject obj = item.toObject();
            UploadedFile f;
            f.fileKey = obj["file_key"].toString();
            f.fileName = obj["file_name"].toString();
            f.fileExtension = obj["file_extension"].toString();
            f.fileUrl = obj["url"].toString();
            f.fileType = obj["type"].toString();
            f.sizeKb = obj["size_kb"].toInt();
            files.append(f);
        }

        emit fileBatchingReceived(ok, files);
    });
}

void ApiClient::getConversationFiles(int companyId, const QString &conversationKey)
{
    QString url = companyUrl(companyId) + "/api/v2/conversations/files/get";
    QUrlQuery params;
    params.addQueryItem("conversation_key", conversationKey);
    params.addQueryItem("count", "60");

    QNetworkReply *reply = postRequest(url, params, m_tokens.companyToken);
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        reply->deleteLater();
        QJsonDocument doc = QJsonDocument::fromJson(reply->readAll());
        QJsonObject root = doc.object();
        bool ok = (root["status"].toString() == "ok");

        QVector<QJsonObject> files;
        QJsonArray list = root["response"].toObject()["file_list"].toArray();
        for (const auto &item : list) {
            files.append(item.toObject());
        }

        emit conversationFilesReceived(ok, files);
    });
}

// ── WS ──

void ApiClient::getPivotWsConnection()
{
    QString url = pivotUrl() + "/pivot/api/v1/talking/getConnection";
    QUrlQuery params;

    QNetworkReply *reply = postRequest(url, params, m_tokens.pivotToken);
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        reply->deleteLater();
        QJsonDocument doc = QJsonDocument::fromJson(reply->readAll());
        QJsonObject root = doc.object();
        bool ok = (root["status"].toString() == "ok");

        WsConnectionInfo info;
        if (ok) {
            info.token = root["response"].toObject()["token"].toString();
            info.url = root["response"].toObject()["url"].toString();
        }

        emit pivotWsConnectionReceived(ok, info);
    });
}

void ApiClient::getCompanyWsConnection(int companyId)
{
    QString url = companyUrl(companyId) + "/api/v1/talking/getConnection";
    QUrlQuery params;

    QNetworkReply *reply = postRequest(url, params, m_tokens.companyToken);
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        reply->deleteLater();
        QJsonDocument doc = QJsonDocument::fromJson(reply->readAll());
        QJsonObject root = doc.object();
        bool ok = (root["status"].toString() == "ok");

        WsConnectionInfo info;
        if (ok) {
            info.token = root["response"].toObject()["token"].toString();
            info.url = root["response"].toObject()["url"].toString();
        }

        emit companyWsConnectionReceived(ok, info);
    });
}

} // namespace Compass
