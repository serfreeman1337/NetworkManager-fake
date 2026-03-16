#ifndef NM_MANAGER_H

#include <QObject>
#include <QDBusObjectPath>
#include <QDBusMessage>

#include "link.h"

class Netlink;
class IWD;
class Resolved;
class Settings;
class Device;
class Connection;
class ActiveConnection;

class NetworkManager : public QObject {
  Q_OBJECT
  Q_CLASSINFO("D-Bus Interface", "org.freedesktop.NetworkManager")

  Q_PROPERTY(QList<QDBusObjectPath> Devices READ devices NOTIFY devicesChanged)
  Q_PROPERTY(bool NetworkingEnabled READ networkingEnabled CONSTANT)
  Q_PROPERTY(bool WirelessEnabled READ wirelessEnabled WRITE setWirelessEnabled NOTIFY wirelessEnabledChanged)
  Q_PROPERTY(bool WirelessHardwareEnabled READ wirelessHardwareEnabled NOTIFY wirelessHardwareEnabledChanged)
  // Q_PROPERTY(uint RadioFlags READ radioFlags)
  Q_PROPERTY(QList<QDBusObjectPath> ActiveConnections READ activeConnections NOTIFY activeConnectionsChanged)
  // Q_PROPERTY(uint Metered READ metered)
  Q_PROPERTY(QDBusObjectPath PrimaryConnection READ primaryConnection NOTIFY primaryConnectionChanged)
  Q_PROPERTY(QString Version READ version CONSTANT)
  Q_PROPERTY(uint State READ state NOTIFY stateChanged)
  Q_PROPERTY(uint Connectivity READ connectivity)

 public:
  explicit NetworkManager(QObject *parent = nullptr);
  ~NetworkManager();

  bool init();

 signals:
  Q_SCRIPTABLE void StateChanged(const uint state);
  Q_SCRIPTABLE void DeviceAdded(const QDBusObjectPath &path);
  Q_SCRIPTABLE void DeviceRemoved(const QDBusObjectPath &path);

  void devicesChanged();
  void wirelessEnabledChanged();
  void wirelessHardwareEnabledChanged();
  void activeConnectionsChanged();
  void stateChanged();
  void primaryConnectionChanged();

 public slots:
  Q_SCRIPTABLE QDBusObjectPath GetDeviceByIpIface(const QString &iface) const;
  Q_SCRIPTABLE QDBusObjectPath ActivateConnection(const QDBusObjectPath &connection, const QDBusObjectPath &device, const QDBusObjectPath &specificObject, const QDBusMessage &request);
  Q_SCRIPTABLE std::tuple<QDBusObjectPath, QDBusObjectPath> AddAndActivateConnection(const QMap<QString, QVariantMap> &connection, const QDBusObjectPath &device, const QDBusObjectPath &specificObject, const QDBusMessage &request);
  Q_SCRIPTABLE QMap<QString, QString> GetPermissions() const;
  Q_SCRIPTABLE uint CheckConnectivity() const;

 private slots:
  void onLinkAdded(Link *link);
  void onDeviceRemoved(QObject *device);
  void onDeviceActiveConnectionChanged();
  void onServiceRegistered(const QString &service);
  void onServiceUnregistered(const QString &service);
  void onIWDDeviceAdded(const int index);
  void onDNSUpdated(const int index, const QList<Address> &dns4, const QList<Address6> &dns6);
  
 private:
  void iwdInit();
  void iwdStop();
  void resolvedInit();
  void resolvedStop();

  QList<QDBusObjectPath> devices() const;
  bool networkingEnabled() const;
  bool wirelessEnabled() const;
  bool wirelessHardwareEnabled() const;
  uint connectivity() const;
  QList<QDBusObjectPath> activeConnections() const;
  uint state() const;
  QDBusObjectPath primaryConnection() const;
  QString version() const;
  
  void setWirelessEnabled(const bool wirelessEnabled);

  void activateConnection(Device *device, Connection *connection);
  void updatePrimaryConnection();
  void updateState();

  Netlink *m_netlink;
  IWD *m_iwd;
  Resolved *m_resolved;
  Settings *m_settings;

  QList<Device *> m_devices;
  ActiveConnection *m_primaryConnection;
  uint m_state;
};

#endif