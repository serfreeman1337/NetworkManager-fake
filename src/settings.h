#ifndef SETTINGS_H
#define SETTINGS_H

#include <QObject>
#include <QDBusObjectPath>

class Connection;

class Settings : public QObject {
  Q_OBJECT
  Q_CLASSINFO("D-Bus Interface", "org.freedesktop.NetworkManager.Settings")

  Q_PROPERTY(QList<QDBusObjectPath> Connections READ connectionsList)

 public:
  Settings(QObject *parent = nullptr);

  QList<QDBusObjectPath> connectionsList() const;

 public slots:
  void addConnection(Connection *connection);
  void removeConnection(QObject *connection);

 signals:
  Q_SCRIPTABLE void NewConnection(const QDBusObjectPath& path);
  Q_SCRIPTABLE void ConnectionRemoved(const QDBusObjectPath& path);

 private:
  QList<Connection *> m_connections;
};

#endif