#ifndef COMPASSTYPES_H
#define COMPASSTYPES_H

#include <QString>
#include <QDateTime>
#include <QJsonObject>
#include <QJsonArray>
#include <QVector>

namespace Compass {

struct AuthTokens {
    QString pivotToken;
    QString companyToken;
    int companyId = 0;
    int userId = 0;
    QString deviceId;
    QString fullName;
    QString email;
    QString authKey;        // Ключ текущей сессии аутентификации (для подтверждения кода)
};

struct Message {
    QString messageKey;
    QString conversationKey;
    QString clientMessageId;
    QString text;
    QString type;         // "text", "file", "system", etc.
    int senderId = 0;
    QString senderName;
    qint64 createdAt = 0;
    int blockId = 0;
    int messageIndex = 0;
    bool isEdited = false;

    // File-related
    QString fileKey;
    QString fileName;
    QString fileUrl;
    QString fileType;     // "image", "video", "file", "document", etc.
    int fileSizeKb = 0;
};

struct Conversation {
    QString conversationKey;
    QString name;
    QString type;         // "group", "single", "notes", "general"
    int membersCount = 0;
    int unreadCount = 0;
    bool isUnread = false;
    qint64 updatedAt = 0;
    QVector<int> users;
};

struct MemberInfo {
    int userId = 0;
    QString fullName;
    QString roleName;
    QString avatarColor;
    QString description;
    QString badgeContent;
};

struct WsConnectionInfo {
    QString token;
    QString url;
};

struct FileUploadInfo {
    QString nodeUrl;
    QString uploadToken;
};

struct UploadedFile {
    QString fileKey;
    QString fileName;
    QString fileExtension;
    QString fileUrl;
    QString fileType;
    int sizeKb = 0;
};

} // namespace Compass

#endif // COMPASSTYPES_H
