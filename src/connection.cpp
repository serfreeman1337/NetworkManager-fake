#include "connection.h"

#include <QUuid>

Connection::Connection(const QString &id, const QString &name, const QString &type, QObject *parent)
    : m_settings({
        { QLatin1StringView("connection"), {
          { QLatin1StringView("id"),  name },
          { QLatin1StringView("uuid"), QUuid::createUuid().toString(QUuid::WithoutBraces) },
          { QLatin1StringView("type"), type }
        }}
      }),
      QObject(parent) {
  setObjectName(QLatin1StringView("/org/freedesktop/NetworkManager/Settings/") + id);
}

QString Connection::connectionId() const { return m_settings[QLatin1StringView("connection")][QLatin1StringView("id")].toString(); }
QString Connection::connectionUuid() const { return m_settings[QLatin1StringView("connection")][QLatin1StringView("uuid")].toString(); }
QString Connection::connectionType() const { return m_settings[QLatin1StringView("connection")][QLatin1StringView("type")].toString(); }

void Connection::update(const QMap<QString, QVariantMap> &properties, const QDBusMessage &message) {
}

void Connection::del(const QDBusMessage &message) {
}

void Connection::Update(const QMap<QString, QVariantMap> &properties, const QDBusMessage &message) {
  update(properties, message);
}

void Connection::Delete(const QDBusMessage &message) {
  del(message);
}

QMap<QString, QVariantMap> Connection::GetSettings() const {
  return m_settings;
}

QMap<QString, QVariantMap> Connection::GetSecrets(const QString &settingName) const {
  QMap<QString, QVariantMap> secrets;
  secrets.insert(settingName, m_settings.value(settingName));
  return secrets;
}