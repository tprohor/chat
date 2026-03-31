#include "CompassAuthWidget.h"
#include <QRegExp>

namespace Compass {

AuthWidget::AuthWidget(ApiClient *api, Session *session,
                       const QString &inviteHash, QWidget *parent)
    : QWidget(parent)
    , m_api(api)
    , m_session(session)
    , m_inviteHash(inviteHash)
{
    setupUi();

    // API сигналы
    connect(m_api, &ApiClient::startAuthFinished,
            this, &AuthWidget::onStartAuthFinished);
    connect(m_api, &ApiClient::mailAuthBegun,
            this, &AuthWidget::onMailAuthBegun);
    connect(m_api, &ApiClient::fullAuthPasswordConfirmed,
            this, &AuthWidget::onFullAuthPasswordConfirmed);
    connect(m_api, &ApiClient::fullAuthCodeConfirmed,
            this, &AuthWidget::onFullAuthCodeConfirmed);
    connect(m_api, &ApiClient::profileSet,
            this, &AuthWidget::onProfileSet);
}

void AuthWidget::setupUi()
{
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);

    m_stack = new QStackedWidget(this);
    m_stack->addWidget(createEmailPage());      // 0 = EmailScreen
    m_stack->addWidget(createPasswordPage());    // 1 = PasswordScreen
    m_stack->addWidget(createCodePage());        // 2 = CodeScreen
    m_stack->addWidget(createProfilePage());     // 3 = ProfileScreen

    layout->addWidget(m_stack);
}

QWidget *AuthWidget::createEmailPage()
{
    auto *page = new QWidget(this);
    auto *layout = new QVBoxLayout(page);
    layout->setContentsMargins(24, 40, 24, 24);
    layout->setSpacing(12);

    auto *title = new QLabel("Техническая поддержка", page);
    title->setStyleSheet("font-size: 20px; font-weight: bold; color: #1976D2;");
    title->setAlignment(Qt::AlignCenter);
    layout->addWidget(title);

    auto *subtitle = new QLabel("Введите вашу электронную почту", page);
    subtitle->setStyleSheet("font-size: 13px; color: #666;");
    subtitle->setAlignment(Qt::AlignCenter);
    layout->addWidget(subtitle);
    layout->addSpacing(16);

    m_emailInput = new QLineEdit(page);
    m_emailInput->setPlaceholderText("Электронная почта");
    m_emailInput->setStyleSheet(
        "QLineEdit { border: 1px solid #E0E0E0; border-radius: 8px; padding: 10px 12px;"
        "font-size: 13px; background: #FAFAFA; }"
        "QLineEdit:focus { border-color: #1976D2; }");
    layout->addWidget(m_emailInput);

    m_emailError = new QLabel(page);
    m_emailError->setStyleSheet("color: #F44336; font-size: 11px;");
    m_emailError->setWordWrap(true);
    m_emailError->hide();
    layout->addWidget(m_emailError);

    m_emailButton = new QPushButton("Продолжить", page);
    m_emailButton->setStyleSheet(
        "QPushButton { background-color: #1976D2; color: white; border: none;"
        "border-radius: 8px; padding: 10px; font-size: 14px; font-weight: bold; }"
        "QPushButton:hover { background-color: #1565C0; }"
        "QPushButton:disabled { background-color: #BDBDBD; }");
    connect(m_emailButton, &QPushButton::clicked, this, &AuthWidget::onEmailSubmitClicked);
    layout->addWidget(m_emailButton);

    layout->addStretch();

    return page;
}

QWidget *AuthWidget::createPasswordPage()
{
    auto *page = new QWidget(this);
    auto *layout = new QVBoxLayout(page);
    layout->setContentsMargins(24, 40, 24, 24);
    layout->setSpacing(12);

    auto *title = new QLabel("Введите пароль", page);
    title->setStyleSheet("font-size: 20px; font-weight: bold; color: #1976D2;");
    title->setAlignment(Qt::AlignCenter);
    layout->addWidget(title);

    m_passwordInfo = new QLabel("Введите пароль от вашей учётной записи", page);
    m_passwordInfo->setStyleSheet("font-size: 13px; color: #666;");
    m_passwordInfo->setAlignment(Qt::AlignCenter);
    m_passwordInfo->setWordWrap(true);
    layout->addWidget(m_passwordInfo);
    layout->addSpacing(16);

    m_passwordInput = new QLineEdit(page);
    m_passwordInput->setPlaceholderText("Пароль");
    m_passwordInput->setEchoMode(QLineEdit::Password);
    m_passwordInput->setStyleSheet(
        "QLineEdit { border: 1px solid #E0E0E0; border-radius: 8px; padding: 10px 12px;"
        "font-size: 13px; background: #FAFAFA; }"
        "QLineEdit:focus { border-color: #1976D2; }");
    layout->addWidget(m_passwordInput);

    m_passwordError = new QLabel(page);
    m_passwordError->setStyleSheet("color: #F44336; font-size: 11px;");
    m_passwordError->setWordWrap(true);
    m_passwordError->hide();
    layout->addWidget(m_passwordError);

    m_passwordButton = new QPushButton("Подтвердить", page);
    m_passwordButton->setStyleSheet(
        "QPushButton { background-color: #1976D2; color: white; border: none;"
        "border-radius: 8px; padding: 10px; font-size: 14px; font-weight: bold; }"
        "QPushButton:hover { background-color: #1565C0; }"
        "QPushButton:disabled { background-color: #BDBDBD; }");
    connect(m_passwordButton, &QPushButton::clicked, this, &AuthWidget::onPasswordSubmitClicked);
    layout->addWidget(m_passwordButton);

    layout->addStretch();

    auto *backLabel = new QLabel(
        "<a href='#' style='color: #1976D2; text-decoration: none;'>Назад</a>",
        page);
    backLabel->setAlignment(Qt::AlignCenter);
    backLabel->setStyleSheet("font-size: 12px;");
    connect(backLabel, &QLabel::linkActivated, this, &AuthWidget::onBackToEmail);
    layout->addWidget(backLabel);

    return page;
}

QWidget *AuthWidget::createCodePage()
{
    auto *page = new QWidget(this);
    auto *layout = new QVBoxLayout(page);
    layout->setContentsMargins(24, 40, 24, 24);
    layout->setSpacing(12);

    auto *title = new QLabel("Подтверждение", page);
    title->setStyleSheet("font-size: 20px; font-weight: bold; color: #1976D2;");
    title->setAlignment(Qt::AlignCenter);
    layout->addWidget(title);

    m_codeInfo = new QLabel("Введите 6-значный код, отправленный на вашу почту", page);
    m_codeInfo->setStyleSheet("font-size: 13px; color: #666;");
    m_codeInfo->setAlignment(Qt::AlignCenter);
    m_codeInfo->setWordWrap(true);
    layout->addWidget(m_codeInfo);
    layout->addSpacing(16);

    m_codeInput = new QLineEdit(page);
    m_codeInput->setPlaceholderText("000000");
    m_codeInput->setMaxLength(6);
    m_codeInput->setAlignment(Qt::AlignCenter);
    m_codeInput->setStyleSheet(
        "QLineEdit { border: 1px solid #E0E0E0; border-radius: 8px; padding: 12px;"
        "font-size: 24px; letter-spacing: 8px; background: #FAFAFA; text-align: center; }"
        "QLineEdit:focus { border-color: #1976D2; }");
    m_codeInput->setValidator(new QRegExpValidator(QRegExp("\\d{6}"), m_codeInput));
    layout->addWidget(m_codeInput);

    m_codeError = new QLabel(page);
    m_codeError->setStyleSheet("color: #F44336; font-size: 11px;");
    m_codeError->setWordWrap(true);
    m_codeError->hide();
    layout->addWidget(m_codeError);

    m_codeButton = new QPushButton("Подтвердить", page);
    m_codeButton->setStyleSheet(
        "QPushButton { background-color: #1976D2; color: white; border: none;"
        "border-radius: 8px; padding: 10px; font-size: 14px; font-weight: bold; }"
        "QPushButton:hover { background-color: #1565C0; }"
        "QPushButton:disabled { background-color: #BDBDBD; }");
    connect(m_codeButton, &QPushButton::clicked, this, &AuthWidget::onConfirmCodeClicked);
    layout->addWidget(m_codeButton);

    layout->addStretch();

    auto *backLabel = new QLabel(
        "<a href='#' style='color: #1976D2; text-decoration: none;'>Назад</a>",
        page);
    backLabel->setAlignment(Qt::AlignCenter);
    backLabel->setStyleSheet("font-size: 12px;");
    connect(backLabel, &QLabel::linkActivated, this, &AuthWidget::onBackToEmail);
    layout->addWidget(backLabel);

    return page;
}

QWidget *AuthWidget::createProfilePage()
{
    auto *page = new QWidget(this);
    auto *layout = new QVBoxLayout(page);
    layout->setContentsMargins(24, 40, 24, 24);
    layout->setSpacing(12);

    auto *title = new QLabel("Ваше имя", page);
    title->setStyleSheet("font-size: 20px; font-weight: bold; color: #1976D2;");
    title->setAlignment(Qt::AlignCenter);
    layout->addWidget(title);

    auto *subtitle = new QLabel("Укажите имя, которое будет отображаться в чате", page);
    subtitle->setStyleSheet("font-size: 13px; color: #666;");
    subtitle->setAlignment(Qt::AlignCenter);
    subtitle->setWordWrap(true);
    layout->addWidget(subtitle);
    layout->addSpacing(16);

    m_profileName = new QLineEdit(page);
    m_profileName->setPlaceholderText("Ваше имя");
    m_profileName->setStyleSheet(
        "QLineEdit { border: 1px solid #E0E0E0; border-radius: 8px; padding: 10px 12px;"
        "font-size: 13px; background: #FAFAFA; }"
        "QLineEdit:focus { border-color: #1976D2; }");
    layout->addWidget(m_profileName);

    m_profileError = new QLabel(page);
    m_profileError->setStyleSheet("color: #F44336; font-size: 11px;");
    m_profileError->setWordWrap(true);
    m_profileError->hide();
    layout->addWidget(m_profileError);

    m_profileButton = new QPushButton("Продолжить", page);
    m_profileButton->setStyleSheet(
        "QPushButton { background-color: #1976D2; color: white; border: none;"
        "border-radius: 8px; padding: 10px; font-size: 14px; font-weight: bold; }"
        "QPushButton:hover { background-color: #1565C0; }"
        "QPushButton:disabled { background-color: #BDBDBD; }");
    connect(m_profileButton, &QPushButton::clicked, this, &AuthWidget::onSetProfileClicked);
    layout->addWidget(m_profileButton);

    layout->addStretch();

    return page;
}

void AuthWidget::showScreen(Screen screen)
{
    m_stack->setCurrentIndex(static_cast<int>(screen));
}

void AuthWidget::start()
{
    emit statusMessage("Подключение к серверу...");
    m_api->startAuth();
}

// ── Обработчики кнопок ──

void AuthWidget::onEmailSubmitClicked()
{
    QString email = m_emailInput->text().trimmed();

    if (email.isEmpty()) {
        m_emailError->setText("Введите электронную почту");
        m_emailError->show();
        return;
    }

    m_emailError->hide();
    m_emailButton->setEnabled(false);
    m_emailButton->setText("Отправка...");

    emit statusMessage("Инициация аутентификации...");

    // Формируем join_link если есть invite hash
    QString joinLink;
    if (!m_inviteHash.isEmpty()) {
        joinLink = QStringLiteral("https://%1/join/%2/")
                       .arg(m_api->domain(), m_inviteHash);
    }

    m_api->beginMailAuth(email, joinLink);
}

void AuthWidget::onPasswordSubmitClicked()
{
    QString password = m_passwordInput->text();

    if (password.isEmpty()) {
        m_passwordError->setText("Введите пароль");
        m_passwordError->show();
        return;
    }

    m_passwordError->hide();
    m_passwordButton->setEnabled(false);
    m_passwordButton->setText("Проверка...");

    emit statusMessage("Проверка пароля...");
    m_api->confirmFullAuthPassword(m_authKey, password);
}

void AuthWidget::onConfirmCodeClicked()
{
    QString code = m_codeInput->text().trimmed();
    if (code.length() != 6) {
        m_codeError->setText("Введите 6-значный код");
        m_codeError->show();
        return;
    }

    m_codeError->hide();
    m_codeButton->setEnabled(false);
    m_codeButton->setText("Проверка...");

    emit statusMessage("Проверка кода...");
    m_api->confirmFullAuthCode(m_authKey, code, m_inviteHash);
}

void AuthWidget::onSetProfileClicked()
{
    QString name = m_profileName->text().trimmed();
    if (name.isEmpty()) {
        m_profileError->setText("Введите имя");
        m_profileError->show();
        return;
    }

    m_profileError->hide();
    m_profileButton->setEnabled(false);
    m_profileButton->setText("Сохранение...");

    m_session->saveUserName(name);
    emit statusMessage("Сохранение профиля...");
    m_api->setProfile(name);
}

void AuthWidget::onBackToEmail()
{
    m_passwordInput->clear();
    m_passwordError->hide();
    m_codeInput->clear();
    m_codeError->hide();
    showScreen(EmailScreen);
}

// ── API ответы ──

void AuthWidget::onStartAuthFinished(bool success, const QJsonObject &response)
{
    if (!success) {
        m_emailError->setText("Не удалось подключиться к серверу");
        m_emailError->show();
        emit authError("Ошибка подключения к серверу");
        return;
    }

    // Проверяем, авторизован ли пользователь уже
    int isAuthorized = response["is_authorized"].toInt();
    if (isAuthorized == 1) {
        // Уже авторизован — пропускаем аутентификацию
        proceedAfterAuth();
        return;
    }

    // Показываем форму ввода почты
    showScreen(EmailScreen);

    // Если есть сохранённый email, подставляем
    QString savedEmail = m_session->loadEmail();
    if (!savedEmail.isEmpty()) {
        m_emailInput->setText(savedEmail);
    }
}

void AuthWidget::onMailAuthBegun(bool success, const QString &authKey, const QJsonObject &authInfo)
{
    m_emailButton->setEnabled(true);
    m_emailButton->setText("Продолжить");

    if (!success || authKey.isEmpty()) {
        m_emailError->setText("Ошибка. Проверьте email или попробуйте позже.");
        m_emailError->show();
        emit authError("Ошибка инициации аутентификации");
        return;
    }

    m_authKey = authKey;

    // Сохраняем email
    m_session->saveEmail(m_emailInput->text().trimmed());

    // Проверяем stage из auth_info — должен быть entering_password
    QJsonObject data = authInfo["data"].toObject();
    QString stage = data["stage"].toString();
    QString mail = data["mail"].toString();

    m_passwordInfo->setText(QStringLiteral("Введите пароль для %1").arg(mail));
    showScreen(PasswordScreen);
}

void AuthWidget::onFullAuthPasswordConfirmed(bool success, const QString &authKey,
                                              const QJsonObject &authInfo)
{
    m_passwordButton->setEnabled(true);
    m_passwordButton->setText("Подтвердить");

    if (!success) {
        m_passwordError->setText("Неверный пароль. Попробуйте ещё раз.");
        m_passwordError->show();
        return;
    }

    // Обновляем auth_key (может измениться)
    if (!authKey.isEmpty()) {
        m_authKey = authKey;
    }

    // Сохраняем пароль
    m_session->savePassword(m_passwordInput->text());

    // Проверяем stage — должен быть entering_code
    QJsonObject data = authInfo["data"].toObject();
    QString mail = data["mail"].toString();

    m_codeInfo->setText(QStringLiteral("Введите 6-значный код, отправленный на %1").arg(mail));
    showScreen(CodeScreen);
}

void AuthWidget::onFullAuthCodeConfirmed(bool success, const QString &authToken,
                                          bool needFillProfile, const QJsonObject &response)
{
    Q_UNUSED(response)
    m_codeButton->setEnabled(true);
    m_codeButton->setText("Подтвердить");

    if (!success) {
        m_codeError->setText("Неверный код. Попробуйте ещё раз.");
        m_codeError->show();
        return;
    }

    // Сохраняем authentication_token
    m_authToken = authToken;

    if (needFillProfile) {
        // Новый пользователь — нужно задать имя
        showScreen(ProfileScreen);
    } else {
        proceedAfterAuth();
    }
}

void AuthWidget::onProfileSet(bool success)
{
    m_profileButton->setEnabled(true);
    m_profileButton->setText("Продолжить");

    if (!success) {
        m_profileError->setText("Ошибка сохранения профиля");
        m_profileError->show();
        return;
    }

    proceedAfterAuth();
}

void AuthWidget::proceedAfterAuth()
{
    emit authCompleted();
}

} // namespace Compass
