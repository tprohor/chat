#ifndef COMPASSSESSION_H
#define COMPASSSESSION_H

#include <QObject>
#include <QSettings>
#include "CompassTypes.h"

namespace Compass {

/// Управление сессией: сохранение/загрузка токенов, credentials, conversation key и т.д.
/// Данные хранятся через QSettings в файловой системе.
class Session : public QObject
{
    Q_OBJECT
public:
    explicit Session(const QString &settingsPath = QString(), QObject *parent = nullptr);

    /// Проверить, есть ли сохранённая сессия
    bool hasSavedSession() const;

    /// Сохранить токены аутентификации
    void saveTokens(const AuthTokens &tokens);

    /// Загрузить токены аутентификации
    AuthTokens loadTokens() const;

    /// Сохранить ключ чата техподдержки
    void saveSupportConversationKey(const QString &key);

    /// Загрузить ключ чата техподдержки
    QString loadSupportConversationKey() const;

    /// Сохранить email пользователя
    void saveEmail(const QString &email);

    /// Загрузить email пользователя
    QString loadEmail() const;

    /// Сохранить пароль пользователя (в base64, не plaintext)
    void savePassword(const QString &password);

    /// Загрузить пароль пользователя
    QString loadPassword() const;

    /// Сохранить имя пользователя
    void saveUserName(const QString &name);

    /// Загрузить имя пользователя
    QString loadUserName() const;

    /// Очистить все данные сессии
    void clear();

private:
    QSettings *m_settings;
};

} // namespace Compass

#endif // COMPASSSESSION_H
