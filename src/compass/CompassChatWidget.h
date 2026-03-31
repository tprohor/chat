#ifndef COMPASSCHATWIDGET_H
#define COMPASSCHATWIDGET_H

#include <QWidget>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QTextEdit>
#include <QPushButton>
#include <QScrollArea>
#include <QListWidget>
#include <QLineEdit>
#include <QFileDialog>
#include <QPropertyAnimation>
#include <QGraphicsOpacityEffect>
#include <QTimer>
#include <QMap>
#include <QStackedWidget>
#include <QClipboard>
#include <QMimeData>
#include <QBuffer>
#include <QTemporaryFile>

#include "CompassApiClient.h"
#include "CompassWebSocket.h"
#include "CompassSession.h"
#include "CompassFileManager.h"
#include "CompassAuthWidget.h"
#include "CompassTypes.h"

namespace Compass {

/// Виджет-пузырь одного сообщения
class MessageBubble : public QFrame
{
    Q_OBJECT
public:
    explicit MessageBubble(const Message &msg, bool isOwn, QWidget *parent = nullptr);
};

/// Область ввода с поддержкой Ctrl+V для вставки изображений из буфера обмена
class ChatInputEdit : public QTextEdit
{
    Q_OBJECT
public:
    explicit ChatInputEdit(QWidget *parent = nullptr);

signals:
    void imageFromClipboard(const QImage &image);
    void enterPressed();

protected:
    void keyPressEvent(QKeyEvent *event) override;
    void insertFromMimeData(const QMimeData *source) override;
    bool canInsertFromMimeData(const QMimeData *source) const override;
};

/// Основной виджет чата техподдержки.
/// Встраивается в любое Qt-приложение. Самостоятельно управляет
/// аутентификацией (логин/регистрация), созданием чата и обменом сообщениями.
class ChatWidget : public QWidget
{
    Q_OBJECT
public:
    /// @param domain       Домен Compass (например "compass.stratasolutions.ru")
    /// @param inviteHash   Хэш пригласительной ссылки (например "uCPHD76v")
    /// @param parent       Родительский виджет
    explicit ChatWidget(const QString &domain,
                        const QString &inviteHash,
                        QWidget *parent = nullptr);
    ~ChatWidget();

    /// Инициализировать виджет: аутентификация, подключение WS, загрузка чата
    void initialize();

    /// Текущий статус
    enum Status {
        Disconnected,
        Connecting,
        Authenticating,
        Connected,
        Error
    };
    Status status() const { return m_status; }

signals:
    void statusChanged(Status status);
    void initialized();
    void errorOccurred(const QString &error);

private slots:
    // Auth widget
    void onAuthCompleted();
    void onAuthError(const QString &message);

    // Post-auth flow: generate token, join company
    void onTokenGenerated(bool success, const QString &authToken, qint64 expiresAt);
    void onInviteLinkAccepted(bool success, const QJsonObject &response);
    void onCompanyListReceived(bool success, const QJsonArray &companies);
    void onCompanySessionTokenReceived(bool success, const QString &sessionToken);
    void onCompanyLoginFinished(bool success, const QString &companyToken);
    void onCompanyDoStartFinished(bool success, const QJsonObject &data);

    // Chat
    void onLeftMenuReceived(bool success, const QVector<Conversation> &conversations);
    void onGroupCreated(bool success, const Conversation &conversation);
    void onMessagesReceived(bool success, const QVector<Message> &messages);
    void onMessageSent(bool success, const Message &message);
    void onMemberBatchingListReceived(bool success, const QVector<MemberInfo> &members);

    // WS events
    void onWsConnected();
    void onWsMessageReceived(const QJsonObject &messageData);
    void onWsLeftMenuUpdated(const QJsonObject &data);
    void onCompanyWsConnectionReceived(bool success, const WsConnectionInfo &info);

    // File
    void onFileReadyToSend(const UploadedFile &file);

    // UI actions
    void onSendClicked();
    void onAttachClicked();
    void onClipboardImage(const QImage &image);

    // Poll for new messages
    void pollMessages();

private:
    void setupUi();
    void setStatus(Status s);
    void addMessageToUi(const Message &msg);
    void showStatusMessage(const QString &text);
    void scrollToBottom();

    void showAuthScreen();
    void showChatScreen();
    void continueWithExistingSession();
    void joinCompanyFlow();
    void connectWebSocket();
    void loadChatHistory();
    void ensureSupportChat();

    // UI — верхний уровень
    QVBoxLayout *m_mainLayout;
    QStackedWidget *m_stackedWidget;

    // Auth screen
    AuthWidget *m_authWidget;

    // Chat screen
    QWidget *m_chatScreen;
    QWidget *m_headerWidget;
    QLabel *m_headerLabel;
    QLabel *m_statusLabel;
    QScrollArea *m_scrollArea;
    QWidget *m_messagesContainer;
    QVBoxLayout *m_messagesLayout;
    QWidget *m_inputWidget;
    ChatInputEdit *m_inputEdit;
    QPushButton *m_sendButton;
    QPushButton *m_attachButton;

    // Components
    ApiClient *m_api;
    WebSocketClient *m_ws;
    Session *m_session;
    FileManager *m_fileManager;

    // State
    QString m_domain;
    QString m_inviteHash;
    QString m_supportConversationKey;
    Status m_status = Disconnected;
    QMap<int, QString> m_memberNames;
    QSet<QString> m_displayedMessageKeys;
    int m_lastBlockId = 0;

    QTimer *m_pollTimer;
};

} // namespace Compass

#endif // COMPASSCHATWIDGET_H
