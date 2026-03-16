#include "settings.h"

#include "connection.h"

Settings::Settings(QObject *parent) : QObject(parent) {
  setObjectName(QLatin1StringView("/org/freedesktop/NetworkManager/Settings"));
}

QList<QDBusObjectPath> Settings::connectionsList() const {
  QList<QDBusObjectPath> list;
  list.reserve(m_connections.size());
  for (const auto *connection : m_connections) {
    list.emplace_back(connection->objectName());
  }
  return list;
}

void Settings::addConnection(Connection *connection) {
  if (m_connections.contains(connection)) return;
  m_connections.append(connection);
  connect(connection, &QObject::destroyed, this, &Settings::removeConnection);
  emit NewConnection(QDBusObjectPath(connection->objectName()));
}

void Settings::removeConnection(QObject *connection) {
  if (!m_connections.removeOne(connection)) return;
  emit ConnectionRemoved(QDBusObjectPath(connection->objectName()));
}