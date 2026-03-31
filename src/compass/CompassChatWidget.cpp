#include "CompassChatWidget.h"
#include <QScrollBar>
#include <QDateTime>
#include <QApplication>
#include <QStyle>
#include <QPainter>
#include <QDesktopServices>
#include <QUrl>
#include <QKeyEvent>
#include <QImage>
#include <QImageWriter>
#include <QTemporaryFile>

namespace Compass {

// ══════════════════════════════════════════════════════
// ChatInputEdit — поле ввода с поддержкой Ctrl+V для изображений
// ══════════════════════════════════════════════════════

ChatInputEdit::ChatInputEdit(QWidget *parent)
    : QTextEdit(parent)
{
    setAcceptRichText(false);
}

void ChatInputEdit::keyPressEvent(QKeyEvent *event)
{
    // Enter — отправить, Shift+Enter — новая строка
    if (event->key() == Qt::Key_Return || event->key() == Qt::Key_Enter) {
        if (event->modifiers() & Qt::ShiftModifier) {
            QTextEdit::keyPressEvent(event);
        } else {
            emit enterPressed();
        }
        return;
    }
    QTextEdit::keyPressEvent(event);
}

bool ChatInputEdit::canInsertFromMimeData(const QMimeData *source) const
{
    if (source->hasImage()) return true;
    return QTextEdit::canInsertFromMimeData(source);
}

void ChatInputEdit::insertFromMimeData(const QMimeData *source)
{
    if (source->hasImage()) {
        QImage image = qvariant_cast<QImage>(source->imageData());
        if (!image.isNull()) {
            emit imageFromClipboard(image);
            return;
        }
    }
    QTextEdit::insertFromMimeData(source);
}

// ══════════════════════════════════════════════════════
// MessageBubble — пузырь сообщения
// ══════════════════════════════════════════════════════

MessageBubble::MessageBubble(const Message &msg, bool isOwn, QWidget *parent)
    : QFrame(parent)
{
    setFrameShape(QFrame::NoFrame);

    // Стили пузыря
    if (msg.type == "system") {
        setStyleSheet(
            "MessageBubble {"
            "  background-color: #E8E8E8;"
            "  border-radius: 8px;"
            "  padding: 6px 12px;"
            "  margin: 2px 40px;"
            "}"
        );
    } else if (isOwn) {
        setStyleSheet(
            "MessageBubble {"
            "  background-color: #DCF8C6;"
            "  border-radius: 12px;"
            "  padding: 8px 12px;"
            "  margin: 2px 8px 2px 60px;"
            "}"
        );
    } else {
        setStyleSheet(
            "MessageBubble {"
            "  background-color: #FFFFFF;"
            "  border: 1px solid #E0E0E0;"
            "  border-radius: 12px;"
            "  padding: 8px 12px;"
            "  margin: 2px 60px 2px 8px;"
            "}"
        );
    }

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(2);

    // Системное сообщение
    if (msg.type == "system") {
        auto *textLabel = new QLabel(msg.text, this);
        textLabel->setWordWrap(true);
        textLabel->setStyleSheet("color: #888888; font-size: 11px; font-style: italic;");
        textLabel->setAlignment(Qt::AlignCenter);
        layout->addWidget(textLabel);
        return;
    }

    // Имя отправителя (только для входящих)
    if (!isOwn) {
        auto *nameLabel = new QLabel(msg.senderName.isEmpty()
                                     ? QStringLiteral("User #%1").arg(msg.senderId)
                                     : msg.senderName, this);
        nameLabel->setStyleSheet("color: #1976D2; font-size: 11px; font-weight: bold;");
        layout->addWidget(nameLabel);
    }

    // Если есть файл — показываем ссылку/превью
    if (!msg.fileKey.isEmpty() || !msg.fileUrl.isEmpty()) {
        QString fileDisplay = msg.fileName.isEmpty() ? "Файл" : msg.fileName;
        auto *fileLabel = new QLabel(this);

        if (msg.fileType == "image" && !msg.fileUrl.isEmpty()) {
            fileLabel->setText(QStringLiteral("<a href=\"%1\">%2 %3</a>")
                               .arg(msg.fileUrl, QString::fromUtf8("\xF0\x9F\x93\x8E"), fileDisplay));
        } else {
            fileLabel->setText(QStringLiteral("%1 <a href=\"%2\">%3</a>")
                               .arg(QString::fromUtf8("\xF0\x9F\x93\x8E"),
                                    msg.fileUrl.isEmpty() ? "#" : msg.fileUrl, fileDisplay));
        }

        fileLabel->setOpenExternalLinks(true);
        fileLabel->setStyleSheet("font-size: 12px;");
        layout->addWidget(fileLabel);
    }

    // Текст сообщения
    if (!msg.text.isEmpty()) {
        auto *textLabel = new QLabel(msg.text, this);
        textLabel->setWordWrap(true);
        textLabel->setTextInteractionFlags(Qt::TextSelectableByMouse | Qt::LinksAccessibleByMouse);
        textLabel->setStyleSheet("font-size: 13px; color: #333333;");
        layout->addWidget(textLabel);
    }

    // Время
    QDateTime dt = QDateTime::fromSecsSinceEpoch(msg.createdAt);
    auto *timeLabel = new QLabel(dt.toString("HH:mm"), this);
    timeLabel->setStyleSheet("color: #AAAAAA; font-size: 10px;");
    timeLabel->setAlignment(isOwn ? Qt::AlignRight : Qt::AlignLeft);
    layout->addWidget(timeLabel);

    setLayout(layout);
}

// ══════════════════════════════════════════════════════
// ChatWidget — основной виджет
// ══════════════════════════════════════════════════════

ChatWidget::ChatWidget(const QString &domain, const QString &inviteHash, QWidget *parent)
    : QWidget(parent)
    , m_domain(domain)
    , m_inviteHash(inviteHash)
    , m_api(new ApiClient(domain, this))
    , m_ws(new WebSocketClient(this))
    , m_session(new Session(QString(), this))
    , m_fileManager(new FileManager(m_api, this))
    , m_pollTimer(new QTimer(this))
{
    setupUi();

    // API signals — post-auth flow
    connect(m_api, &ApiClient::tokenGenerated,
            this, &ChatWidget::onTokenGenerated);
    connect(m_api, &ApiClient::inviteLinkAccepted,
            this, &ChatWidget::onInviteLinkAccepted);
    connect(m_api, &ApiClient::companyListReceived,
            this, &ChatWidget::onCompanyListReceived);
    connect(m_api, &ApiClient::companySessionTokenReceived,
            this, &ChatWidget::onCompanySessionTokenReceived);
    connect(m_api, &ApiClient::companyLoginFinished,
            this, &ChatWidget::onCompanyLoginFinished);
    connect(m_api, &ApiClient::companyDoStartFinished,
            this, &ChatWidget::onCompanyDoStartFinished);
    connect(m_api, &ApiClient::leftMenuReceived,
            this, &ChatWidget::onLeftMenuReceived);
    connect(m_api, &ApiClient::groupCreated,
            this, &ChatWidget::onGroupCreated);
    connect(m_api, &ApiClient::messagesReceived,
            this, &ChatWidget::onMessagesReceived);
    connect(m_api, &ApiClient::messageSent,
            this, &ChatWidget::onMessageSent);
    connect(m_api, &ApiClient::memberBatchingListReceived,
            this, &ChatWidget::onMemberBatchingListReceived);
    connect(m_api, &ApiClient::companyWsConnectionReceived,
            this, &ChatWidget::onCompanyWsConnectionReceived);

    // WS signals
    connect(m_ws, &WebSocketClient::connected,
            this, &ChatWidget::onWsConnected);
    connect(m_ws, &WebSocketClient::messageReceived,
            this, &ChatWidget::onWsMessageReceived);
    connect(m_ws, &WebSocketClient::leftMenuUpdated,
            this, &ChatWidget::onWsLeftMenuUpdated);

    // File signals
    connect(m_fileManager, &FileManager::fileReadyToSend,
            this, &ChatWidget::onFileReadyToSend);
    connect(m_fileManager, &FileManager::uploadError, this, [this](const QString &err) {
        showStatusMessage("Ошибка загрузки файла: " + err);
    });

    // Auth widget signals
    connect(m_authWidget, &AuthWidget::authCompleted,
            this, &ChatWidget::onAuthCompleted);
    connect(m_authWidget, &AuthWidget::authError,
            this, &ChatWidget::onAuthError);
    connect(m_authWidget, &AuthWidget::statusMessage,
            this, [this](const QString &msg) {
        m_statusLabel->setText(msg);
    });

    // Poll timer (резервный механизм, если WS не работает)
    connect(m_pollTimer, &QTimer::timeout, this, &ChatWidget::pollMessages);
    m_pollTimer->setInterval(5000);
}

ChatWidget::~ChatWidget()
{
    m_ws->disconnect();
}

void ChatWidget::setupUi()
{
    setMinimumSize(350, 500);
    setStyleSheet("ChatWidget { background-color: #F5F5F5; }");

    m_mainLayout = new QVBoxLayout(this);
    m_mainLayout->setContentsMargins(0, 0, 0, 0);
    m_mainLayout->setSpacing(0);

    // ── Шапка (общая для auth и chat) ──
    m_headerWidget = new QWidget(this);
    m_headerWidget->setFixedHeight(56);
    m_headerWidget->setStyleSheet(
        "background-color: #1976D2;"
        "border-bottom: 1px solid #1565C0;"
    );

    auto *headerLayout = new QVBoxLayout(m_headerWidget);
    headerLayout->setContentsMargins(16, 8, 16, 8);
    headerLayout->setSpacing(2);

    m_headerLabel = new QLabel("Техническая поддержка", m_headerWidget);
    m_headerLabel->setStyleSheet("color: white; font-size: 16px; font-weight: bold;");

    m_statusLabel = new QLabel("Подключение...", m_headerWidget);
    m_statusLabel->setStyleSheet("color: #BBDEFB; font-size: 11px;");

    headerLayout->addWidget(m_headerLabel);
    headerLayout->addWidget(m_statusLabel);
    m_mainLayout->addWidget(m_headerWidget);

    // ── Stacked Widget: auth / chat ──
    m_stackedWidget = new QStackedWidget(this);

    // Auth widget (index 0)
    m_authWidget = new AuthWidget(m_api, m_session, m_inviteHash, this);
    m_stackedWidget->addWidget(m_authWidget);

    // Chat screen (index 1)
    m_chatScreen = new QWidget(this);
    auto *chatLayout = new QVBoxLayout(m_chatScreen);
    chatLayout->setContentsMargins(0, 0, 0, 0);
    chatLayout->setSpacing(0);

    // ── Область сообщений ──
    m_scrollArea = new QScrollArea(m_chatScreen);
    m_scrollArea->setWidgetResizable(true);
    m_scrollArea->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_scrollArea->setStyleSheet(
        "QScrollArea { border: none; background-color: #F5F5F5; }"
        "QScrollBar:vertical {"
        "  width: 6px;"
        "  background: transparent;"
        "}"
        "QScrollBar::handle:vertical {"
        "  background: #CCCCCC;"
        "  border-radius: 3px;"
        "  min-height: 20px;"
        "}"
        "QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical {"
        "  height: 0px;"
        "}"
    );

    m_messagesContainer = new QWidget(m_scrollArea);
    m_messagesLayout = new QVBoxLayout(m_messagesContainer);
    m_messagesLayout->setContentsMargins(4, 8, 4, 8);
    m_messagesLayout->setSpacing(4);
    m_messagesLayout->addStretch();
    m_messagesContainer->setLayout(m_messagesLayout);
    m_scrollArea->setWidget(m_messagesContainer);

    chatLayout->addWidget(m_scrollArea, 1);

    // ── Область ввода ──
    m_inputWidget = new QWidget(m_chatScreen);
    m_inputWidget->setStyleSheet(
        "background-color: #FFFFFF;"
        "border-top: 1px solid #E0E0E0;"
    );

    auto *inputLayout = new QHBoxLayout(m_inputWidget);
    inputLayout->setContentsMargins(8, 8, 8, 8);
    inputLayout->setSpacing(8);

    m_attachButton = new QPushButton(QString::fromUtf8("\xF0\x9F\x93\x8E"), m_inputWidget);
    m_attachButton->setFixedSize(36, 36);
    m_attachButton->setStyleSheet(
        "QPushButton {"
        "  background-color: #F5F5F5;"
        "  border: 1px solid #E0E0E0;"
        "  border-radius: 18px;"
        "  font-size: 16px;"
        "}"
        "QPushButton:hover { background-color: #EEEEEE; }"
    );
    m_attachButton->setToolTip("Прикрепить файл");
    connect(m_attachButton, &QPushButton::clicked, this, &ChatWidget::onAttachClicked);

    m_inputEdit = new ChatInputEdit(m_inputWidget);
    m_inputEdit->setPlaceholderText("Напишите сообщение...");
    m_inputEdit->setMaximumHeight(80);
    m_inputEdit->setStyleSheet(
        "QTextEdit {"
        "  border: 1px solid #E0E0E0;"
        "  border-radius: 12px;"
        "  padding: 6px 10px;"
        "  font-size: 13px;"
        "  background-color: #FAFAFA;"
        "}"
        "QTextEdit:focus { border-color: #1976D2; }"
    );
    connect(m_inputEdit, &ChatInputEdit::enterPressed, this, &ChatWidget::onSendClicked);
    connect(m_inputEdit, &ChatInputEdit::imageFromClipboard, this, &ChatWidget::onClipboardImage);

    m_sendButton = new QPushButton(QString::fromUtf8("\xE2\x9E\xA4"), m_inputWidget);
    m_sendButton->setFixedSize(36, 36);
    m_sendButton->setStyleSheet(
        "QPushButton {"
        "  background-color: #1976D2;"
        "  color: white;"
        "  border: none;"
        "  border-radius: 18px;"
        "  font-size: 16px;"
        "}"
        "QPushButton:hover { background-color: #1565C0; }"
        "QPushButton:disabled { background-color: #BDBDBD; }"
    );
    m_sendButton->setToolTip("Отправить");
    connect(m_sendButton, &QPushButton::clicked, this, &ChatWidget::onSendClicked);

    inputLayout->addWidget(m_attachButton);
    inputLayout->addWidget(m_inputEdit, 1);
    inputLayout->addWidget(m_sendButton);

    chatLayout->addWidget(m_inputWidget);

    m_stackedWidget->addWidget(m_chatScreen);

    m_mainLayout->addWidget(m_stackedWidget, 1);

    // Изначально ввод отключен
    m_inputEdit->setEnabled(false);
    m_sendButton->setEnabled(false);
    m_attachButton->setEnabled(false);
}

void ChatWidget::setStatus(Status s)
{
    m_status = s;
    switch (s) {
    case Disconnected:
        m_statusLabel->setText("Отключено");
        m_statusLabel->setStyleSheet("color: #EF9A9A; font-size: 11px;");
        break;
    case Connecting:
        m_statusLabel->setText("Подключение...");
        m_statusLabel->setStyleSheet("color: #FFF9C4; font-size: 11px;");
        break;
    case Authenticating:
        m_statusLabel->setText("Авторизация...");
        m_statusLabel->setStyleSheet("color: #FFF9C4; font-size: 11px;");
        break;
    case Connected:
        m_statusLabel->setText("Онлайн");
        m_statusLabel->setStyleSheet("color: #A5D6A7; font-size: 11px;");
        break;
    case Error:
        m_statusLabel->setText("Ошибка подключения");
        m_statusLabel->setStyleSheet("color: #EF9A9A; font-size: 11px;");
        break;
    }
    emit statusChanged(s);
}

void ChatWidget::showStatusMessage(const QString &text)
{
    Message sysMsg;
    sysMsg.type = "system";
    sysMsg.text = text;
    sysMsg.createdAt = QDateTime::currentSecsSinceEpoch();
    addMessageToUi(sysMsg);
}

void ChatWidget::addMessageToUi(const Message &msg)
{
    // Не добавляем дубликаты
    if (!msg.messageKey.isEmpty() && m_displayedMessageKeys.contains(msg.messageKey)) {
        return;
    }
    if (!msg.messageKey.isEmpty()) {
        m_displayedMessageKeys.insert(msg.messageKey);
    }

    bool isOwn = (msg.senderId == m_api->tokens().userId);

    // Подставляем имя отправителя
    Message enrichedMsg = msg;
    if (!isOwn && msg.senderId > 0 && m_memberNames.contains(msg.senderId)) {
        enrichedMsg.senderName = m_memberNames[msg.senderId];
    }

    auto *bubble = new MessageBubble(enrichedMsg, isOwn, m_messagesContainer);

    // Вставляем перед stretcher (последний элемент)
    int insertIndex = m_messagesLayout->count() - 1;
    if (insertIndex < 0) insertIndex = 0;
    m_messagesLayout->insertWidget(insertIndex, bubble,
                                    0, isOwn ? Qt::AlignRight : Qt::AlignLeft);

    QTimer::singleShot(50, this, &ChatWidget::scrollToBottom);
}

void ChatWidget::scrollToBottom()
{
    QScrollBar *bar = m_scrollArea->verticalScrollBar();
    bar->setValue(bar->maximum());
}

void ChatWidget::showAuthScreen()
{
    m_stackedWidget->setCurrentIndex(0);
}

void ChatWidget::showChatScreen()
{
    m_stackedWidget->setCurrentIndex(1);
}

void ChatWidget::initialize()
{
    setStatus(Connecting);

    // Проверяем сохранённую сессию
    if (m_session->hasSavedSession()) {
        continueWithExistingSession();
    } else {
        // Показываем экран аутентификации
        showAuthScreen();
        m_authWidget->start();
    }
}

// ── Аутентификация ──

void ChatWidget::onAuthCompleted()
{
    setStatus(Authenticating);
    // Auth widget завершил работу — генерируем токен для приложения
    m_api->generateToken();
}

void ChatWidget::onTokenGenerated(bool success, const QString &authToken, qint64 expiresAt)
{
    Q_UNUSED(expiresAt)
    if (!success || authToken.isEmpty()) {
        setStatus(Error);
        showStatusMessage("Ошибка генерации токена");
        emit errorOccurred("Ошибка генерации токена авторизации");
        return;
    }

    // Сохраняем токен как pivot-токен для дальнейших запросов
    AuthTokens tokens = m_api->tokens();
    tokens.pivotToken = authToken;
    m_api->setTokens(tokens);

    // Переходим к вступлению в пространство
    joinCompanyFlow();
}

void ChatWidget::onAuthError(const QString &message)
{
    setStatus(Error);
    emit errorOccurred(message);
}

void ChatWidget::joinCompanyFlow()
{
    // Принимаем приглашение по ссылке (для вступления в пространство)
    m_api->acceptInviteLink(m_inviteHash);
}

void ChatWidget::onInviteLinkAccepted(bool success, const QJsonObject &response)
{
    Q_UNUSED(response)
    // Независимо от результата (уже в пространстве / принято) получаем список компаний
    m_api->getCompanyList();
}

void ChatWidget::onCompanyListReceived(bool success, const QJsonArray &companies)
{
    if (!success || companies.isEmpty()) {
        setStatus(Error);
        showStatusMessage("Не удалось получить список пространств");
        emit errorOccurred("Ошибка получения списка компаний");
        return;
    }

    // Берём первую компанию (пространство техподдержки)
    QJsonObject company = companies.first().toObject();
    int companyId = company["company_id"].toInt();
    AuthTokens tokens = m_api->tokens();
    tokens.companyId = companyId;
    m_api->setTokens(tokens);

    m_api->getUserCompanySessionToken(companyId);
}

void ChatWidget::onCompanySessionTokenReceived(bool success, const QString &sessionToken)
{
    if (!success || sessionToken.isEmpty()) {
        setStatus(Error);
        showStatusMessage("Ошибка авторизации в пространстве");
        emit errorOccurred("Ошибка получения session token");
        return;
    }

    m_api->loginToCompany(m_api->tokens().companyId,
                          m_api->tokens().userId,
                          sessionToken);
}

void ChatWidget::onCompanyLoginFinished(bool success, const QString &companyToken)
{
    if (!success || companyToken.isEmpty()) {
        setStatus(Error);
        showStatusMessage("Не удалось войти в пространство");
        emit errorOccurred("Ошибка входа в пространство");
        return;
    }

    m_api->companyDoStart(m_api->tokens().companyId);
}

void ChatWidget::onCompanyDoStartFinished(bool success, const QJsonObject &data)
{
    Q_UNUSED(data)
    if (!success) {
        // Если восстановление сессии не удалось — показываем auth screen
        if (m_stackedWidget->currentIndex() != 0) {
            m_session->clear();
            showAuthScreen();
            m_authWidget->start();
        } else {
            setStatus(Error);
            showStatusMessage("Ошибка получения данных пространства");
        }
        return;
    }

    // Сохраняем сессию
    m_session->saveTokens(m_api->tokens());

    // Показываем экран чата
    showChatScreen();

    // Подключаем WebSocket
    connectWebSocket();

    // Ищем или создаём чат техподдержки
    ensureSupportChat();
}

void ChatWidget::continueWithExistingSession()
{
    setStatus(Authenticating);
    m_statusLabel->setText("Восстановление сессии...");

    AuthTokens tokens = m_session->loadTokens();
    m_api->setTokens(tokens);
    m_supportConversationKey = m_session->loadSupportConversationKey();

    // Показываем chat screen сразу (если сессия валидна, пользователь увидит чат)
    showChatScreen();

    // Пробуем получить данные пространства (проверка валидности сессии)
    m_api->companyDoStart(tokens.companyId);
}

void ChatWidget::connectWebSocket()
{
    m_api->getCompanyWsConnection(m_api->tokens().companyId);
}

void ChatWidget::onCompanyWsConnectionReceived(bool success, const WsConnectionInfo &info)
{
    if (!success) {
        // WS недоступен — используем polling
        m_pollTimer->start();
        return;
    }

    m_ws->connectToCompany(info, m_api->tokens().userId,
                            m_api->tokens().companyId,
                            m_api->tokens().companyToken);
}

void ChatWidget::onWsConnected()
{
    // WS работает — polling не нужен
    m_pollTimer->stop();
}

void ChatWidget::ensureSupportChat()
{
    // Проверяем, есть ли уже сохранённый ключ чата
    if (!m_supportConversationKey.isEmpty()) {
        loadChatHistory();
        setStatus(Connected);
        m_inputEdit->setEnabled(true);
        m_sendButton->setEnabled(true);
        m_attachButton->setEnabled(true);
        emit initialized();
        return;
    }

    // Получаем список чатов, чтобы найти существующий чат поддержки
    m_api->getLeftMenu(m_api->tokens().companyId);
}

void ChatWidget::onLeftMenuReceived(bool success, const QVector<Conversation> &conversations)
{
    if (!success) {
        setStatus(Error);
        showStatusMessage("Ошибка загрузки чатов");
        return;
    }

    QString userName = m_api->tokens().fullName;
    if (userName.isEmpty()) {
        userName = m_session->loadUserName();
    }

    // Ищем существующий чат поддержки
    for (const auto &conv : conversations) {
        if (conv.type == "group" && !conv.name.isEmpty()) {
            // Ищем по имени пользователя или по паттерну "Поддержка:"
            if (conv.name.contains(userName, Qt::CaseInsensitive)
                || conv.name.startsWith("Поддержка:", Qt::CaseInsensitive)
                || conv.name.startsWith("Поддержка #", Qt::CaseInsensitive)) {
                m_supportConversationKey = conv.conversationKey;
                break;
            }
        }
    }

    if (!m_supportConversationKey.isEmpty()) {
        m_session->saveSupportConversationKey(m_supportConversationKey);
        loadChatHistory();
        setStatus(Connected);
        m_inputEdit->setEnabled(true);
        m_sendButton->setEnabled(true);
        m_attachButton->setEnabled(true);
        emit initialized();
        return;
    }

    // Чат не найден — создаём новый
    QString groupName = userName.isEmpty()
                        ? QStringLiteral("Поддержка #%1").arg(m_api->tokens().userId)
                        : QStringLiteral("Поддержка: %1").arg(userName);

    if (groupName.length() > 40) {
        groupName = groupName.left(40);
    }

    m_api->createGroup(m_api->tokens().companyId, groupName,
                       QStringLiteral("Чат техподдержки для пользователя %1").arg(userName));
}

void ChatWidget::onGroupCreated(bool success, const Conversation &conversation)
{
    if (!success || conversation.conversationKey.isEmpty()) {
        setStatus(Error);
        showStatusMessage("Не удалось создать чат поддержки");
        emit errorOccurred("Ошибка создания группы");
        return;
    }

    m_supportConversationKey = conversation.conversationKey;
    m_session->saveSupportConversationKey(m_supportConversationKey);

    showStatusMessage("Чат техподдержки создан. Ожидайте ответа специалиста.");

    setStatus(Connected);
    m_inputEdit->setEnabled(true);
    m_sendButton->setEnabled(true);
    m_attachButton->setEnabled(true);
    emit initialized();
}

void ChatWidget::loadChatHistory()
{
    if (m_supportConversationKey.isEmpty()) return;

    m_api->getMessages(m_api->tokens().companyId, m_supportConversationKey);

    // Также загружаем информацию об участниках для отображения имён
    m_api->getMemberList(m_api->tokens().companyId);
}

void ChatWidget::onMessagesReceived(bool success, const QVector<Message> &messages)
{
    if (!success) return;

    for (const auto &msg : messages) {
        addMessageToUi(msg);
        if (msg.blockId > m_lastBlockId) {
            m_lastBlockId = msg.blockId;
        }
    }

    // Помечаем диалог прочитанным
    if (!messages.isEmpty()) {
        m_api->markAsRead(m_api->tokens().companyId, messages.last().messageKey);
    }
}

void ChatWidget::onMemberBatchingListReceived(bool success, const QVector<MemberInfo> &members)
{
    if (!success) return;

    for (const auto &m : members) {
        m_memberNames[m.userId] = m.fullName;
    }
}

// Обработка WS событий

void ChatWidget::onWsMessageReceived(const QJsonObject &messageData)
{
    QJsonArray messageList = messageData["message_list"].toArray();
    if (messageList.isEmpty()) {
        if (messageData.contains("message_key")) {
            Message msg;
            msg.messageKey = messageData["message_key"].toString();
            msg.conversationKey = messageData["conversation_key"].toString();
            msg.text = messageData["text"].toString();
            msg.type = messageData["type"].toString();
            msg.senderId = messageData["sender_id"].toInt();
            msg.createdAt = messageData["created_at"].toVariant().toLongLong();
            msg.blockId = messageData["block_id"].toInt();
            msg.messageIndex = messageData["message_index"].toInt();
            msg.clientMessageId = messageData["client_message_id"].toString();

            if (msg.conversationKey == m_supportConversationKey
                || m_supportConversationKey.isEmpty()) {
                addMessageToUi(msg);
                if (!msg.messageKey.isEmpty()) {
                    m_api->markAsRead(m_api->tokens().companyId, msg.messageKey);
                }
            }
            return;
        }
    }

    for (const auto &item : messageList) {
        QJsonObject obj = item.toObject();
        Message msg;
        msg.messageKey = obj["message_key"].toString();
        msg.conversationKey = obj["conversation_key"].toString();
        msg.text = obj["text"].toString();
        msg.type = obj["type"].toString();
        msg.senderId = obj["sender_id"].toInt();
        msg.createdAt = obj["created_at"].toVariant().toLongLong();
        msg.blockId = obj["block_id"].toInt();
        msg.messageIndex = obj["message_index"].toInt();
        msg.clientMessageId = obj["client_message_id"].toString();

        if (msg.conversationKey == m_supportConversationKey
            || m_supportConversationKey.isEmpty()) {
            addMessageToUi(msg);
        }
    }
}

void ChatWidget::onWsLeftMenuUpdated(const QJsonObject &data)
{
    QJsonObject leftMenu = data["left_menu"].toObject();
    QString convKey = leftMenu["conversation_key"].toString();

    if (convKey == m_supportConversationKey) {
        int unread = leftMenu["unread_count"].toInt();
        if (unread > 0) {
            pollMessages();
        }
    }
}

// ── UI Actions ──

void ChatWidget::onSendClicked()
{
    QString text = m_inputEdit->toPlainText().trimmed();
    if (text.isEmpty() || m_supportConversationKey.isEmpty()) return;

    m_inputEdit->clear();
    m_sendButton->setEnabled(false);

    m_api->sendMessage(m_api->tokens().companyId, m_supportConversationKey, text);
}

void ChatWidget::onMessageSent(bool success, const Message &message)
{
    m_sendButton->setEnabled(true);

    if (!success) {
        showStatusMessage("Ошибка отправки сообщения");
        return;
    }

    addMessageToUi(message);
}

void ChatWidget::onAttachClicked()
{
    QString filePath = QFileDialog::getOpenFileName(
        this, "Выберите файл", QString(),
        "Все файлы (*.*);;Изображения (*.png *.jpg *.jpeg *.gif *.bmp)"
        ";;Документы (*.pdf *.doc *.docx *.xls *.xlsx *.txt)"
        ";;Архивы (*.zip *.rar *.7z)");

    if (filePath.isEmpty()) return;

    showStatusMessage("Загрузка файла...");
    m_fileManager->uploadFileToChat(m_api->tokens().companyId, filePath);
}

void ChatWidget::onClipboardImage(const QImage &image)
{
    if (image.isNull() || m_supportConversationKey.isEmpty()) return;

    // Сохраняем изображение во временный файл
    QString tempPath = QDir::tempPath() + QStringLiteral("/compass_clipboard_%1.png")
                       .arg(QDateTime::currentMSecsSinceEpoch());
    if (image.save(tempPath, "PNG")) {
        showStatusMessage("Отправка изображения из буфера обмена...");
        m_fileManager->uploadFileToChat(m_api->tokens().companyId, tempPath, 3); // 3 = image
    }
}

void ChatWidget::onFileReadyToSend(const UploadedFile &file)
{
    // Отправляем файл как сообщение
    QString text = m_inputEdit->toPlainText().trimmed();
    m_inputEdit->clear();

    m_api->sendMessage(m_api->tokens().companyId, m_supportConversationKey,
                       text, file.fileKey, file.fileName);
}

void ChatWidget::pollMessages()
{
    if (m_supportConversationKey.isEmpty()) return;

    QVector<int> blocks;
    if (m_lastBlockId > 0) {
        blocks.append(m_lastBlockId);
    } else {
        blocks.append(0);
        blocks.append(1);
    }

    m_api->getMessages(m_api->tokens().companyId, m_supportConversationKey, blocks);
}

} // namespace Compass
