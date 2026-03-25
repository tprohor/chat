#ifndef COMPASSAUTHWIDGET_H
#define COMPASSAUTHWIDGET_H

#include <QWidget>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QStackedWidget>
#include <QRegExpValidator>

#include "CompassApiClient.h"
#include "CompassSession.h"

namespace Compass {

/// Виджет аутентификации: логин / регистрация / подтверждение кода / ввод имени.
/// Встраивается в ChatWidget и отображается до авторизации пользователя.
class AuthWidget : public QWidget
{
    Q_OBJECT
public:
    explicit AuthWidget(ApiClient *api, Session *session,
                        const QString &inviteHash, QWidget *parent = nullptr);

    /// Показать нужный экран
    enum Screen { LoginScreen, RegisterScreen, CodeScreen, ProfileScreen };
    void showScreen(Screen screen);

    /// Запустить процесс (проверить сохранённые credentials)
    void start();

signals:
    /// Аутентификация завершена успешно
    void authCompleted();

    /// Произошла ошибка
    void authError(const QString &message);

    /// Статусное сообщение для отображения
    void statusMessage(const QString &message);

private slots:
    void onLoginClicked();
    void onRegisterClicked();
    void onConfirmCodeClicked();
    void onSetProfileClicked();
    void onSwitchToRegister();
    void onSwitchToLogin();
    void onBackToLogin();

    // API ответы
    void onStartAuthFinished(bool success, const QString &pivotToken);
    void onMailLoginFinished(bool success, const QJsonObject &response);
    void onMailRegisterBegun(bool success, const QString &authKey);
    void onMailCodeConfirmed(bool success, bool needProfile, const QJsonObject &response);
    void onProfileSet(bool success);

private:
    void setupUi();
    QWidget *createLoginPage();
    QWidget *createRegisterPage();
    QWidget *createCodePage();
    QWidget *createProfilePage();

    void proceedAfterAuth();

    ApiClient *m_api;
    Session *m_session;
    QString m_inviteHash;
    QString m_authKey;
    bool m_isRegistration = false;

    // UI
    QStackedWidget *m_stack;

    // Login page
    QLineEdit *m_loginEmail;
    QLineEdit *m_loginPassword;
    QPushButton *m_loginButton;
    QLabel *m_loginError;

    // Register page
    QLineEdit *m_regEmail;
    QLineEdit *m_regPassword;
    QLineEdit *m_regPasswordConfirm;
    QPushButton *m_regButton;
    QLabel *m_regError;

    // Code page
    QLineEdit *m_codeInput;
    QPushButton *m_codeButton;
    QLabel *m_codeInfo;
    QLabel *m_codeError;

    // Profile page
    QLineEdit *m_profileName;
    QPushButton *m_profileButton;
    QLabel *m_profileError;
};

} // namespace Compass

#endif // COMPASSAUTHWIDGET_H
