#ifndef RESOLVED_H
#define RESOLVED_H

#include <QObject>

#include "link.h"

class Resolved : public QObject {
  Q_OBJECT

 public:
  Resolved(QObject *parent);

  void init();
  // void revertDNS(const int ifindex);

 signals:
  void dnsUpdated(const int ifinidex, QList<Address> &dns4, QList<Address6> &dns6);

 private slots:
  void dbusPropertiesChanged(const QString &interfaceName, const QVariantMap &properties, const QStringList &invalidatedProperties);

 private:
  void dnsChanged(const QList<std::tuple<int, int, QByteArray>> &dnsList);
  // void reorderIPv6(const int ifindex, const QList<Address> &dnsServers4, const QList<Address6> &dnsServers6);

 QList<int> m_reordered;
};

#endif