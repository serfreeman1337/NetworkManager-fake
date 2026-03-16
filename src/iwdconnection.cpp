#include "iwdconnection.h"

#include <QDBusReply>
#include <QDBusConnection>
#include <QDateTime>

#include "dbus.h"

IWDConnection::IWDConnection(const QString &path, const QVariantMap &properties, QObject *parent)
    : m_iwdPath{path},
      Connection(path.section('/', -1), properties[QLatin1StringView("Name")].toString(), QLatin1StringView("802-11-wireless"), parent) {
  
  QVariantMap &connection = m_settings[QLatin1StringView("connection")];
  connection[QLatin1StringView("autoconnect")] = properties[QLatin1StringView("AutoConnect")].toBool();

  quint64 lastConnectedTime = QDateTime::fromString(properties[QLatin1StringView("LastConnectedTime")].toString(), Qt::ISODate).toSecsSinceEpoch();
  if (lastConnectedTime) {
    connection[QLatin1StringView("timestamp")] = lastConnectedTime;
  }

  QVariantMap &wirelessSettings = m_settings[QLatin1StringView("802-11-wireless")];
  wirelessSettings[QLatin1StringView("ssid")] = properties[QLatin1StringView("Name")].toByteArray();
  wirelessSettings[QLatin1StringView("mode")] = QLatin1StringView("infrastructure");
  wirelessSettings[QLatin1StringView("security")] = QLatin1StringView("802-11-wireless-security");

  QVariantMap &wirelessSecuritySettings = m_settings[QLatin1StringView("802-11-wireless-security")];
  wirelessSecuritySettings[QLatin1StringView("key-mgmt")] = QLatin1StringView("wpa-psk");
  wirelessSecuritySettings[QLatin1StringView("psk")] = QLatin1StringView("(look /var/lib/iwd for password)");
}

void IWDConnection::update(const QMap<QString, QVariantMap> &properties, const QDBusMessage &request) {
  bool autoConnect = true;
  auto connection = properties.value(QLatin1StringView("connection"));
  if (connection.contains(QLatin1StringView("autoconnect"))) {
    autoConnect = connection.value(QLatin1StringView("autoconnect")).toBool();
  }

  m_settings[QLatin1StringView("connection")][QLatin1StringView("autoconnect")] = autoConnect;

  auto message = QDBusMessage::createMethodCall(QLatin1StringView("net.connman.iwd"), m_iwdPath, QLatin1StringView("org.freedesktop.DBus.Properties"), QLatin1StringView("Set"));
  message.setArguments({
    QLatin1StringView("net.connman.iwd.KnownNetwork"),
    QLatin1StringView("AutoConnect"),
    QVariant::fromValue(QDBusVariant(autoConnect))
  });
  QDBusReply<void> reply = QDBusConnection::systemBus().call(message);

  if (!reply.isValid()) {
    dbus.send(request.createErrorReply(reply.error()));
  }
}

void IWDConnection::del(const QDBusMessage &request) {
  auto message = QDBusMessage::createMethodCall(QLatin1StringView("net.connman.iwd"), m_iwdPath, QLatin1StringView("net.connman.iwd.KnownNetwork"), QLatin1StringView("Forget"));
  QDBusReply<void> reply = QDBusConnection::systemBus().call(message);

  if (!reply.isValid()) {
    dbus.send(request.createErrorReply(reply.error()));
  }
}

void IWDConnection::setKeyMgmt(const QString &keyMgmt) {
  m_settings[QLatin1StringView("802-11-wireless-security")][QLatin1StringView("key-mgmt")] = keyMgmt;
}

void IWDConnection::updateLastConnectedTime() {
  const quint64 lastConnectedTime = QDateTime::currentSecsSinceEpoch();
  m_settings[QLatin1StringView("connection")][QLatin1StringView("timestamp")] = lastConnectedTime;
}