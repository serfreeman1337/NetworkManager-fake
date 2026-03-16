#ifndef IWD_CONNECTION_H
#define IWD_CONNECTION_H

#include <QObject>

#include "connection.h"

class IWDConnection : public Connection {
  Q_OBJECT
 public:
  IWDConnection(const QString &path, const QVariantMap &properties, QObject *parent);

  void update(const QMap<QString, QVariantMap> &properties, const QDBusMessage &request) override;
  void del(const QDBusMessage &request) override;

  void setKeyMgmt(const QString &keyMgmt);
  void updateLastConnectedTime();

 private:
  const QString m_iwdPath;
};

#endif