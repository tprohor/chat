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

/// Виджет аутентификации: ввод почты → пароль → код подтверждения → (профиль).
/// Реализует flow onpremiseweb: begin → confirmFullAuthPassword → confirmFullAuthCode.
/// Встраивается в ChatWidget и отображается до авторизации пользователя.
class AuthWidget : public QWidget
{
    Q_OBJECT
public:
    explicit AuthWidget(ApiClient *api, Session *session,
                        const QString &inviteHash, QWidget *parent = nullptr);

    /// Экраны аутентификации
    enum Screen { EmailScreen, PasswordScreen, CodeScreen, ProfileScreen };
    void showScreen(Screen screen);

    /// Запустить процесс (вызвать start)
    void start();

signals:
    /// Аутентификация завершена успешно
    void authCompleted();

    /// Произошла ошибка
    void authError(const QString &message);

    /// Статусное сообщение для отображения
    void statusMessage(const QString &message);

private slots:
    void onEmailSubmitClicked();
    void onPasswordSubmitClicked();
    void onConfirmCodeClicked();
    void onSetProfileClicked();
    void onBackToEmail();

    // API ответы
    void onStartAuthFinished(bool success, const QJsonObject &response);
    void onMailAuthBegun(bool success, const QString &authKey, const QJsonObject &authInfo);
    void onFullAuthPasswordConfirmed(bool success, const QString &authKey, const QJsonObject &authInfo);
    void onFullAuthCodeConfirmed(bool success, const QString &authToken,
                                  bool needFillProfile, const QJsonObject &response);
    void onProfileSet(bool success);

private:
    void setupUi();
    QWidget *createEmailPage();
    QWidget *createPasswordPage();
    QWidget *createCodePage();
    QWidget *createProfilePage();

    void proceedAfterAuth();

    ApiClient *m_api;
    Session *m_session;
    QString m_inviteHash;
    QString m_authKey;
    QString m_authToken;      // authentication_token из confirmFullAuthCode

    // UI
    QStackedWidget *m_stack;

    // Email page
    QLineEdit *m_emailInput;
    QPushButton *m_emailButton;
    QLabel *m_emailError;

    // Password page
    QLineEdit *m_passwordInput;
    QPushButton *m_passwordButton;
    QLabel *m_passwordInfo;
    QLabel *m_passwordError;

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
