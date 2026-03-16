#ifndef IP4CONFIG_H
#define IP4CONFIG_H

#include <QObject>
#include <QDBusObjectPath>

class Device;

class IP4Config : public QObject {
  Q_OBJECT
  Q_CLASSINFO("D-Bus Interface", "org.freedesktop.NetworkManager.IP4Config")

  Q_PROPERTY(QList<QVariantMap> AddressData READ addressData NOTIFY addressDataChanged)
  Q_PROPERTY(QString Gateway READ gateway NOTIFY routeDataChanged)
  Q_PROPERTY(QList<QVariantMap> RouteData READ routeData NOTIFY routeDataChanged)
  Q_PROPERTY(QList<uint> Nameservers READ nameservers NOTIFY nameserversChanged)
  Q_PROPERTY(QStringList Domains READ domains CONSTANT)
  Q_PROPERTY(QStringList Searches READ searches CONSTANT)
  Q_PROPERTY(QStringList DnsOptions READ dnsOptions CONSTANT)
  Q_PROPERTY(int DnsPriority READ dnsPriority CONSTANT)
  Q_PROPERTY(QStringList WinsServerData READ winsServerData CONSTANT)

 public:
  IP4Config(Device *device);

  QList<QVariantMap> addressData() const;
  QString gateway() const;
  QList<QVariantMap> routeData() const;
  QList<uint> nameservers() const;
  QStringList domains() const;
  QStringList searches() const;
  QStringList dnsOptions() const;
  int dnsPriority() const;
  QStringList winsServerData() const;

  void setNameservers(const QList<uint> &nameservers);

  Device *device() const;

 signals:
  void addressDataChanged();
  void routeDataChanged();
  void nameserversChanged();

 private:
  QList<uint> m_nameservers;
};

class IP6Config : public QObject {
  Q_OBJECT
  Q_CLASSINFO("D-Bus Interface", "org.freedesktop.NetworkManager.IP6Config")

  Q_PROPERTY(QList<QVariantMap> AddressData READ addressData NOTIFY addressDataChanged)
  Q_PROPERTY(QString Gateway READ gateway NOTIFY routeDataChanged)
  Q_PROPERTY(QList<QVariantMap> RouteData READ routeData NOTIFY routeDataChanged)
  Q_PROPERTY(QByteArrayList Nameservers READ nameservers NOTIFY nameserversChanged)
  Q_PROPERTY(QStringList Domains READ domains CONSTANT)
  Q_PROPERTY(QStringList Searches READ searches CONSTANT)
  Q_PROPERTY(QStringList DnsOptions READ dnsOptions CONSTANT)
  Q_PROPERTY(int DnsPriority READ dnsPriority CONSTANT)

 public:
  IP6Config(Device *device);

  QList<QVariantMap> addressData() const;
  QString gateway() const;
  QList<QVariantMap> routeData() const;
  QByteArrayList nameservers() const;;
  QStringList domains() const;
  QStringList searches() const;
  QStringList dnsOptions() const;
  int dnsPriority() const;

  void setNameservers(const QByteArrayList &nameservers);

  Device *device() const;

 signals:
  void addressDataChanged();
  void routeDataChanged();
  void nameserversChanged();

 private:
  QByteArrayList m_nameservers;
};

#endif