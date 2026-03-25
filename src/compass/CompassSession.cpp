#include "CompassSession.h"
#include <QStandardPaths>
#include <QDir>

namespace Compass {

Session::Session(const QString &settingsPath, QObject *parent)
    : QObject(parent)
{
    if (settingsPath.isEmpty()) {
        QString appDataDir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
        QDir().mkpath(appDataDir);
        m_settings = new QSettings(appDataDir + "/compass_support_session.ini",
                                    QSettings::IniFormat, this);
    } else {
        m_settings = new QSettings(settingsPath, QSettings::IniFormat, this);
    }
}

bool Session::hasSavedSession() const
{
    return !m_settings->value("auth/pivot_token").toString().isEmpty()
           && !m_settings->value("auth/company_token").toString().isEmpty();
}

void Session::saveTokens(const AuthTokens &tokens)
{
    m_settings->beginGroup("auth");
    m_settings->setValue("pivot_token", tokens.pivotToken);
    m_settings->setValue("company_token", tokens.companyToken);
    m_settings->setValue("company_id", tokens.companyId);
    m_settings->setValue("user_id", tokens.userId);
    m_settings->setValue("device_id", tokens.deviceId);
    m_settings->setValue("full_name", tokens.fullName);
    m_settings->endGroup();
    m_settings->sync();
}

AuthTokens Session::loadTokens() const
{
    AuthTokens tokens;
    m_settings->beginGroup("auth");
    tokens.pivotToken = m_settings->value("pivot_token").toString();
    tokens.companyToken = m_settings->value("company_token").toString();
    tokens.companyId = m_settings->value("company_id").toInt();
    tokens.userId = m_settings->value("user_id").toInt();
    tokens.deviceId = m_settings->value("device_id").toString();
    tokens.fullName = m_settings->value("full_name").toString();
    m_settings->endGroup();
    return tokens;
}

void Session::saveSupportConversationKey(const QString &key)
{
    m_settings->setValue("chat/support_conversation_key", key);
    m_settings->sync();
}

QString Session::loadSupportConversationKey() const
{
    return m_settings->value("chat/support_conversation_key").toString();
}

void Session::saveEmail(const QString &email)
{
    m_settings->setValue("credentials/email", email);
    m_settings->sync();
}

QString Session::loadEmail() const
{
    return m_settings->value("credentials/email").toString();
}

void Session::savePassword(const QString &password)
{
    // Сохраняем в base64 (не plaintext, но и не полноценное шифрование)
    m_settings->setValue("credentials/password", password.toUtf8().toBase64());
    m_settings->sync();
}

QString Session::loadPassword() const
{
    QByteArray encoded = m_settings->value("credentials/password").toByteArray();
    if (encoded.isEmpty()) return QString();
    return QString::fromUtf8(QByteArray::fromBase64(encoded));
}

void Session::saveUserName(const QString &name)
{
    m_settings->setValue("user/name", name);
    m_settings->sync();
}

QString Session::loadUserName() const
{
    return m_settings->value("user/name").toString();
}

void Session::clear()
{
    m_settings->clear();
    m_settings->sync();
}

} // namespace Compass
