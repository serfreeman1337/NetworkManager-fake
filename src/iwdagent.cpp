#include "iwdagent.h"

#include <QDBusMessage>
#include <QDBusReply>

#include "dbus.h"

IWDAgent::IWDAgent(const QString &path, const QString &passphrase, QObject *parent)
    : m_path{path},
      m_passphrase{passphrase},
      QObject(parent) {
  setObjectName(QLatin1StringView("/org/freedesktop/NetworkManager/iwd/agent"));
  dbus.registerObject(objectName(), this, QDBusConnection::ExportScriptableContents);

  auto message = QDBusMessage::createMethodCall(QLatin1StringView("net.connman.iwd"), QLatin1StringView("/net/connman/iwd"), QLatin1StringView("net.connman.iwd.AgentManager"), QLatin1StringView("RegisterAgent"));
  message << QDBusObjectPath(objectName());
  QDBusReply<void> reply = QDBusConnection::systemBus().call(message);
}

IWDAgent::~IWDAgent() {
  auto message = QDBusMessage::createMethodCall(QLatin1StringView("net.connman.iwd"), QLatin1StringView("/net/connman/iwd"), QLatin1StringView("net.connman.iwd.AgentManager"), QLatin1StringView("UnregisterAgent"));
  message << QDBusObjectPath(objectName());
  QDBusReply<void> reply = QDBusConnection::systemBus().call(message);
}

QString IWDAgent::RequestPassphrase(const QDBusObjectPath &path) const {
  if (path.path() != m_path) {
    return "";
  }

  return m_passphrase;
}