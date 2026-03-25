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
    connect(m_api, &ApiClient::mailLoginFinished,
            this, &AuthWidget::onMailLoginFinished);
    connect(m_api, &ApiClient::mailRegisterBegun,
            this, &AuthWidget::onMailRegisterBegun);
    connect(m_api, &ApiClient::mailCodeConfirmed,
            this, &AuthWidget::onMailCodeConfirmed);
    connect(m_api, &ApiClient::profileSet,
            this, &AuthWidget::onProfileSet);
}

void AuthWidget::setupUi()
{
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);

    m_stack = new QStackedWidget(this);
    m_stack->addWidget(createLoginPage());      // 0 = LoginScreen
    m_stack->addWidget(createRegisterPage());    // 1 = RegisterScreen
    m_stack->addWidget(createCodePage());        // 2 = CodeScreen
    m_stack->addWidget(createProfilePage());     // 3 = ProfileScreen

    layout->addWidget(m_stack);
}

QWidget *AuthWidget::createLoginPage()
{
    auto *page = new QWidget(this);
    auto *layout = new QVBoxLayout(page);
    layout->setContentsMargins(24, 40, 24, 24);
    layout->setSpacing(12);

    auto *title = new QLabel("Техническая поддержка", page);
    title->setStyleSheet("font-size: 20px; font-weight: bold; color: #1976D2;");
    title->setAlignment(Qt::AlignCenter);
    layout->addWidget(title);

    auto *subtitle = new QLabel("Войдите в учётную запись", page);
    subtitle->setStyleSheet("font-size: 13px; color: #666;");
    subtitle->setAlignment(Qt::AlignCenter);
    layout->addWidget(subtitle);
    layout->addSpacing(16);

    m_loginEmail = new QLineEdit(page);
    m_loginEmail->setPlaceholderText("Электронная почта");
    m_loginEmail->setStyleSheet(
        "QLineEdit { border: 1px solid #E0E0E0; border-radius: 8px; padding: 10px 12px;"
        "font-size: 13px; background: #FAFAFA; }"
        "QLineEdit:focus { border-color: #1976D2; }");
    layout->addWidget(m_loginEmail);

    m_loginPassword = new QLineEdit(page);
    m_loginPassword->setPlaceholderText("Пароль");
    m_loginPassword->setEchoMode(QLineEdit::Password);
    m_loginPassword->setStyleSheet(m_loginEmail->styleSheet());
    layout->addWidget(m_loginPassword);

    m_loginError = new QLabel(page);
    m_loginError->setStyleSheet("color: #F44336; font-size: 11px;");
    m_loginError->setWordWrap(true);
    m_loginError->hide();
    layout->addWidget(m_loginError);

    m_loginButton = new QPushButton("Войти", page);
    m_loginButton->setStyleSheet(
        "QPushButton { background-color: #1976D2; color: white; border: none;"
        "border-radius: 8px; padding: 10px; font-size: 14px; font-weight: bold; }"
        "QPushButton:hover { background-color: #1565C0; }"
        "QPushButton:disabled { background-color: #BDBDBD; }");
    connect(m_loginButton, &QPushButton::clicked, this, &AuthWidget::onLoginClicked);
    layout->addWidget(m_loginButton);

    layout->addStretch();

    auto *switchLabel = new QLabel(
        "<a href='#' style='color: #1976D2; text-decoration: none;'>Нет учётной записи? Зарегистрироваться</a>",
        page);
    switchLabel->setAlignment(Qt::AlignCenter);
    switchLabel->setStyleSheet("font-size: 12px;");
    connect(switchLabel, &QLabel::linkActivated, this, &AuthWidget::onSwitchToRegister);
    layout->addWidget(switchLabel);

    return page;
}

QWidget *AuthWidget::createRegisterPage()
{
    auto *page = new QWidget(this);
    auto *layout = new QVBoxLayout(page);
    layout->setContentsMargins(24, 40, 24, 24);
    layout->setSpacing(12);

    auto *title = new QLabel("Регистрация", page);
    title->setStyleSheet("font-size: 20px; font-weight: bold; color: #1976D2;");
    title->setAlignment(Qt::AlignCenter);
    layout->addWidget(title);

    auto *subtitle = new QLabel("Создайте учётную запись для чата поддержки", page);
    subtitle->setStyleSheet("font-size: 13px; color: #666;");
    subtitle->setAlignment(Qt::AlignCenter);
    subtitle->setWordWrap(true);
    layout->addWidget(subtitle);
    layout->addSpacing(16);

    m_regEmail = new QLineEdit(page);
    m_regEmail->setPlaceholderText("Электронная почта");
    m_regEmail->setStyleSheet(
        "QLineEdit { border: 1px solid #E0E0E0; border-radius: 8px; padding: 10px 12px;"
        "font-size: 13px; background: #FAFAFA; }"
        "QLineEdit:focus { border-color: #1976D2; }");
    layout->addWidget(m_regEmail);

    m_regPassword = new QLineEdit(page);
    m_regPassword->setPlaceholderText("Пароль");
    m_regPassword->setEchoMode(QLineEdit::Password);
    m_regPassword->setStyleSheet(m_regEmail->styleSheet());
    layout->addWidget(m_regPassword);

    m_regPasswordConfirm = new QLineEdit(page);
    m_regPasswordConfirm->setPlaceholderText("Подтверждение пароля");
    m_regPasswordConfirm->setEchoMode(QLineEdit::Password);
    m_regPasswordConfirm->setStyleSheet(m_regEmail->styleSheet());
    layout->addWidget(m_regPasswordConfirm);

    m_regError = new QLabel(page);
    m_regError->setStyleSheet("color: #F44336; font-size: 11px;");
    m_regError->setWordWrap(true);
    m_regError->hide();
    layout->addWidget(m_regError);

    m_regButton = new QPushButton("Зарегистрироваться", page);
    m_regButton->setStyleSheet(
        "QPushButton { background-color: #4CAF50; color: white; border: none;"
        "border-radius: 8px; padding: 10px; font-size: 14px; font-weight: bold; }"
        "QPushButton:hover { background-color: #43A047; }"
        "QPushButton:disabled { background-color: #BDBDBD; }");
    connect(m_regButton, &QPushButton::clicked, this, &AuthWidget::onRegisterClicked);
    layout->addWidget(m_regButton);

    layout->addStretch();

    auto *switchLabel = new QLabel(
        "<a href='#' style='color: #1976D2; text-decoration: none;'>Уже есть учётная запись? Войти</a>",
        page);
    switchLabel->setAlignment(Qt::AlignCenter);
    switchLabel->setStyleSheet("font-size: 12px;");
    connect(switchLabel, &QLabel::linkActivated, this, &AuthWidget::onSwitchToLogin);
    layout->addWidget(switchLabel);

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
    connect(backLabel, &QLabel::linkActivated, this, &AuthWidget::onBackToLogin);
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

void AuthWidget::onLoginClicked()
{
    QString email = m_loginEmail->text().trimmed();
    QString password = m_loginPassword->text();

    if (email.isEmpty() || password.isEmpty()) {
        m_loginError->setText("Заполните все поля");
        m_loginError->show();
        return;
    }

    m_loginError->hide();
    m_loginButton->setEnabled(false);
    m_loginButton->setText("Входим...");
    m_isRegistration = false;

    emit statusMessage("Авторизация...");
    m_api->loginWithMailPassword(email, password);
}

void AuthWidget::onRegisterClicked()
{
    QString email = m_regEmail->text().trimmed();
    QString password = m_regPassword->text();
    QString confirm = m_regPasswordConfirm->text();

    if (email.isEmpty() || password.isEmpty() || confirm.isEmpty()) {
        m_regError->setText("Заполните все поля");
        m_regError->show();
        return;
    }

    if (password != confirm) {
        m_regError->setText("Пароли не совпадают");
        m_regError->show();
        return;
    }

    if (password.length() < 6) {
        m_regError->setText("Пароль должен быть не менее 6 символов");
        m_regError->show();
        return;
    }

    m_regError->hide();
    m_regButton->setEnabled(false);
    m_regButton->setText("Регистрация...");
    m_isRegistration = true;

    emit statusMessage("Регистрация...");
    m_api->beginMailRegister(email, password, m_inviteHash);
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
    m_api->confirmMailCode(m_authKey, code);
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

void AuthWidget::onSwitchToRegister()
{
    m_loginError->hide();
    showScreen(RegisterScreen);
}

void AuthWidget::onSwitchToLogin()
{
    m_regError->hide();
    showScreen(LoginScreen);
}

void AuthWidget::onBackToLogin()
{
    m_codeError->hide();
    m_codeInput->clear();
    showScreen(m_isRegistration ? RegisterScreen : LoginScreen);
}

// ── API ответы ──

void AuthWidget::onStartAuthFinished(bool success, const QString &pivotToken)
{
    Q_UNUSED(pivotToken)
    if (!success) {
        m_loginError->setText("Не удалось подключиться к серверу");
        m_loginError->show();
        emit authError("Ошибка получения pivot-токена");
        return;
    }

    // Pivot-токен получен, показываем форму логина
    showScreen(LoginScreen);

    // Если есть сохранённые credentials, подставляем
    QString savedEmail = m_session->loadEmail();
    if (!savedEmail.isEmpty()) {
        m_loginEmail->setText(savedEmail);
    }
}

void AuthWidget::onMailLoginFinished(bool success, const QJsonObject &response)
{
    m_loginButton->setEnabled(true);
    m_loginButton->setText("Войти");

    if (!success) {
        // Возможно, нужен код подтверждения
        QString authKey = response["auth_key"].toString();
        if (!authKey.isEmpty()) {
            // Сервер требует подтверждение кода
            m_authKey = authKey;
            m_codeInfo->setText(QStringLiteral("Введите 6-значный код, отправленный на %1")
                                .arg(m_loginEmail->text()));
            showScreen(CodeScreen);
            return;
        }

        m_loginError->setText("Неверный email или пароль");
        m_loginError->show();
        emit authError("Ошибка авторизации");
        return;
    }

    // Успешный логин — сохраняем credentials
    m_session->saveEmail(m_loginEmail->text().trimmed());
    m_session->savePassword(m_loginPassword->text());

    proceedAfterAuth();
}

void AuthWidget::onMailRegisterBegun(bool success, const QString &authKey)
{
    m_regButton->setEnabled(true);
    m_regButton->setText("Зарегистрироваться");

    if (!success || authKey.isEmpty()) {
        m_regError->setText("Ошибка регистрации. Проверьте данные или попробуйте позже.");
        m_regError->show();
        emit authError("Ошибка начала регистрации");
        return;
    }

    // Код отправлен на почту
    m_authKey = authKey;
    m_codeInfo->setText(QStringLiteral("Введите 6-значный код, отправленный на %1")
                        .arg(m_regEmail->text()));
    showScreen(CodeScreen);
}

void AuthWidget::onMailCodeConfirmed(bool success, bool needProfile, const QJsonObject &response)
{
    Q_UNUSED(response)
    m_codeButton->setEnabled(true);
    m_codeButton->setText("Подтвердить");

    if (!success) {
        m_codeError->setText("Неверный код. Попробуйте ещё раз.");
        m_codeError->show();
        return;
    }

    // Код подтверждён — сохраняем credentials
    if (m_isRegistration) {
        m_session->saveEmail(m_regEmail->text().trimmed());
        m_session->savePassword(m_regPassword->text());
    } else {
        m_session->saveEmail(m_loginEmail->text().trimmed());
        m_session->savePassword(m_loginPassword->text());
    }

    if (needProfile) {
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
    // Аутентификация завершена — нужно принять invite ссылку (для вступления в пространство)
    // и войти в company. Этим занимается ChatWidget.
    emit authCompleted();
}

} // namespace Compass
