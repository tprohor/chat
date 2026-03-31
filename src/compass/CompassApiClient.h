#ifndef COMPASSAPICLIENT_H
#define COMPASSAPICLIENT_H

#include <QObject>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QUrlQuery>
#include <QUuid>
#include <QHttpMultiPart>
#include "CompassTypes.h"

namespace Compass {

/// HTTP-клиент для Compass API.
/// Реализует весь цикл аутентификации (pivot + company), работу с чатами,
/// сообщениями и файлами согласно документации API.
class ApiClient : public QObject
{
    Q_OBJECT
public:
    explicit ApiClient(const QString &domain, QObject *parent = nullptr);

    /// Домен сервера Compass
    QString domain() const { return m_domain; }

    /// Текущие токены аутентификации
    const AuthTokens &tokens() const { return m_tokens; }
    void setTokens(const AuthTokens &tokens) { m_tokens = tokens; }

    // ── Аутентификация (onpremiseweb) ──

    /// 1. Начальный запрос — проверить статус авторизации
    void startAuth();

    /// 2. Инициация аутентификации по почте (возвращает auth_key, stage=entering_password)
    void beginMailAuth(const QString &mail, const QString &joinLink = QString());

    /// 3. Подтверждение паролем (stage: entering_password → entering_code)
    void confirmFullAuthPassword(const QString &authKey, const QString &password);

    /// 4. Подтверждение кодом из почты (возвращает authentication_token)
    void confirmFullAuthCode(const QString &authKey, const QString &code,
                             const QString &joinLinkUniq = QString());

    /// 5. Генерация токена для аутентификации в приложение
    void generateToken(int loginType = 0);

    /// 6. Установить профиль (имя) при регистрации
    void setProfile(const QString &name);

    /// Принять приглашение по ссылке (для гостя)
    void acceptInviteLink(const QString &joinLinkHash);

    /// Получить список пространств
    void getCompanyList();

    /// Получить токен для входа в пространство
    void getUserCompanySessionToken(int companyId);

    /// Авторизация в пространстве
    void loginToCompany(int companyId, int userId, const QString &sessionToken);

    /// Получить информацию о пользователе в пространстве
    void companyDoStart(int companyId);

    /// Получить информацию о приложении (pivot doStart)
    void pivotDoStart();

    // ── Чаты ──

    /// Получить список чатов (левое меню)
    void getLeftMenu(int companyId);

    /// Получить информацию о чатах по ключам
    void getConversations(int companyId, const QStringList &conversationKeys);

    /// Создать группу
    void createGroup(int companyId, const QString &name, const QString &description = QString());

    /// Получить участников пространства
    void getMemberList(int companyId);

    /// Получить информацию о пользователях
    void getMemberBatchingList(int companyId, const QVector<int> &userIds);

    /// Проверить доступность для приглашения
    void getAllowedUsersForInvite(int companyId, const QVector<int> &userIds);

    /// Добавить пользователей в группу
    void addUsersToGroup(int companyId, const QString &conversationKey,
                         const QString &signature, const QVector<int> &userIds);

    // ── Сообщения ──

    /// Отправить текстовое сообщение
    void sendMessage(int companyId, const QString &conversationKey, const QString &text,
                     const QString &fileKey = QString(), const QString &fileName = QString());

    /// Получить сообщения из диалога
    void getMessages(int companyId, const QString &conversationKey,
                     const QVector<int> &blockIds = QVector<int>());

    /// Пометить диалог прочитанным
    void markAsRead(int companyId, const QString &messageKey);

    // ── Файлы ──

    /// Получить URL ноды для загрузки файла
    void getFileUploadInfo(int companyId, int fileSource);

    /// Загрузить файл на ноду
    void uploadFile(const QString &nodeUrl, const QString &uploadToken,
                    const QString &filePath, const QString &originalFileName);

    /// Загрузить данные (из буфера обмена) на ноду
    void uploadFileData(const QString &nodeUrl, const QString &uploadToken,
                        const QByteArray &data, const QString &fileName,
                        const QString &mimeType);

    /// Получить информацию о файлах
    void getFileBatching(int companyId, const QStringList &fileKeys);

    /// Получить список файлов из диалога
    void getConversationFiles(int companyId, const QString &conversationKey);

    // ── WS ──

    /// Получить данные для WS подключения (pivot)
    void getPivotWsConnection();

    /// Получить данные для WS подключения (company)
    void getCompanyWsConnection(int companyId);

signals:
    // Аутентификация (onpremiseweb)
    void startAuthFinished(bool success, const QJsonObject &response);
    void mailAuthBegun(bool success, const QString &authKey, const QJsonObject &authInfo);
    void fullAuthPasswordConfirmed(bool success, const QString &authKey, const QJsonObject &authInfo);
    void fullAuthCodeConfirmed(bool success, const QString &authToken,
                               bool needFillProfile, const QJsonObject &response);
    void tokenGenerated(bool success, const QString &authToken, qint64 expiresAt);
    void profileSet(bool success);
    void inviteLinkAccepted(bool success, const QJsonObject &response);
    void companyListReceived(bool success, const QJsonArray &companies);
    void companySessionTokenReceived(bool success, const QString &sessionToken);
    void companyLoginFinished(bool success, const QString &companyToken);
    void companyDoStartFinished(bool success, const QJsonObject &data);
    void pivotDoStartFinished(bool success, const QJsonObject &data);

    // Чаты
    void leftMenuReceived(bool success, const QVector<Conversation> &conversations);
    void conversationsReceived(bool success, const QVector<Conversation> &conversations);
    void groupCreated(bool success, const Conversation &conversation);
    void memberListReceived(bool success, const QVector<int> &memberIds, const QString &signature);
    void memberBatchingListReceived(bool success, const QVector<MemberInfo> &members);
    void allowedUsersReceived(bool success, const QVector<int> &allowedUsers, const QString &signature);
    void usersAddedToGroup(bool success);

    // Сообщения
    void messageSent(bool success, const Message &message);
    void messagesReceived(bool success, const QVector<Message> &messages);
    void dialogMarkedAsRead(bool success);

    // Файлы
    void fileUploadInfoReceived(bool success, const FileUploadInfo &info);
    void fileUploaded(bool success, const UploadedFile &file);
    void fileBatchingReceived(bool success, const QVector<UploadedFile> &files);
    void conversationFilesReceived(bool success, const QVector<QJsonObject> &files);

    // WS
    void pivotWsConnectionReceived(bool success, const WsConnectionInfo &info);
    void companyWsConnectionReceived(bool success, const WsConnectionInfo &info);

    // Общие
    void tokenUpdated(const QString &unique, const QString &newToken);
    void errorOccurred(const QString &method, int errorCode, const QString &errorText);

private:
    QNetworkReply *postRequest(const QString &url, const QUrlQuery &params,
                               const QString &authToken, bool isCompanyApi = false);
    QNetworkReply *postMultipart(const QString &url, QHttpMultiPart *multiPart,
                                  const QString &authToken);

    void processActions(const QJsonArray &actions);
    void handleNetworkError(QNetworkReply *reply, const QString &method);

    QMap<QString, QString> commonHeaders(const QString &authToken) const;

    QString pivotUrl() const;
    QString companyUrl(int companyId) const;

    QNetworkAccessManager *m_nam;
    QString m_domain;
    AuthTokens m_tokens;
};

} // namespace Compass

#endif // COMPASSAPICLIENT_H
