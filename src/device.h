#ifndef DEVICE_H
#define DEVICE_H

#include <QObject>
#include <QDBusObjectPath>
#include <QDBusArgument>
#include <QDBusMessage>

class Link;
class IP4Config;
class IP6Config;
class Connection;
class ActiveConnection;

class Device : public QObject {
  Q_OBJECT
  Q_CLASSINFO("D-Bus Interface", "org.freedesktop.NetworkManager.Device")

  // Q_PROPERTY(QString Udi READ udi CONSTANT)
  // Q_PROPERTY(QString Path READ path CONSTANT)
  Q_PROPERTY(QString Interface READ interface CONSTANT)
  Q_PROPERTY(QString IpInterface READ ipInterface CONSTANT)
  // Q_PROPERTY(QString Driver READ driver CONSTANT)
  // Q_PROPERTY(QString DriverVersion READ driverVersion CONSTANT)
  // Q_PROPERTY(QString FirmwareVersion READ firmwareVersion CONSTANT)
  // Q_PROPERTY(uint Capabilities READ capabilities CONSTANT)
  Q_PROPERTY(uint State READ state NOTIFY StateChanged)
  Q_PROPERTY(std::tuple<uint, uint> StateReason READ stateReason NOTIFY StateChanged)
  Q_PROPERTY(QDBusObjectPath ActiveConnection READ activeConnectionPath NOTIFY activeConnectionChanged)
  Q_PROPERTY(QDBusObjectPath Ip4Config READ ip4ConfigPath NOTIFY ip4ConfigChanged)
  // Q_PROPERTY(QDBusObjectPath Dhcp4Config READ dhcp4ConfigPath CONSTANT)
  Q_PROPERTY(QDBusObjectPath Ip6Config READ ip6ConfigPath NOTIFY ip6ConfigChanged)
  // Q_PROPERTY(QDBusObjectPath Dhcp6Config READ dhcp6ConfigPath CONSTANT)
  Q_PROPERTY(bool Managed READ managed CONSTANT)
  // Q_PROPERTY(bool Autoconnect READ autoConnect CONSTANT)
  // Q_PROPERTY(bool FirmwareMissing READ firmwareMissing CONSTANT)
  // Q_PROPERTY(bool NmPluginMissing READ nmPluginMissing CONSTANT)
  Q_PROPERTY(uint DeviceType READ deviceType CONSTANT)
  Q_PROPERTY(QList<QDBusObjectPath> AvailableConnections READ availableConnectionPaths NOTIFY availableConnectionsChanged)
  // Q_PROPERTY(QString PhysicalPortId READ physicalPortId CONSTANT)
  Q_PROPERTY(uint Mtu READ mtu NOTIFY mtuChanged)
  // Q_PROPERTY(uint Metered READ metered CONSTANT)
  // LldpNeighbors         readable   aa{sv}
  Q_PROPERTY(bool Real READ real CONSTANT)
  // Q_PROPERTY(uint Ip4Connectivity READ ip4Connectivity NOTIFY ip4ConnectivityChanged)
  // Q_PROPERTY(uint Ip6Connectivity READ ip6Connectivity NOTIFY ip6ConnectivityChanged)
  // Q_PROPERTY(uint InterfaceFlags READ interfaceFlags NOTIFY interfaceFlagsChanged)
  Q_PROPERTY(QString HwAddress READ hwAddress NOTIFY hwAddressChanged)
  // Q_PROPERTY(QList<QDBusObjectPath> Ports READ ports CONSTANT)

 public:
  Device(const uint deviceType, Link *link);

  // QString udi() const;
  // QString path() const;
  QString interface() const;
  QString ipInterface() const;
  // QString driver() const;
  // QString driverVersion() const;
  // QString firmwareVersion() const;
  // uint capabilities() const;
  uint state() const;
  std::tuple<uint, uint> stateReason() const;
  QDBusObjectPath activeConnectionPath() const;
  QDBusObjectPath ip4ConfigPath() const;
  // QDBusObjectPath dhcp4ConfigPath() const;
  QDBusObjectPath ip6ConfigPath() const;
  // QDBusObjectPath dhcp6ConfigPath() const;
  bool managed() const;
  // bool autoConnect() const;
  // bool firmwareMissing() const;
  // bool nmPluginMissing() const;
  uint deviceType() const;
  QList<QDBusObjectPath> availableConnectionPaths() const;
  // QString physicalPortId() const;
  uint mtu() const;
  // uint metered() const;
  bool real() const;
  // uint ip4Connectivity() const;
  // uint ip6Connectivity() const;
  // uint interfaceFlags() const;
  QString hwAddress() const;
  // QList<QDBusObjectPath> ports() const;

  // void setUdi(const QString& udi);
  // void setPath(const QString& path);
  // void setInterface(const QString& interface);
  // void setIpInterface(const QString& ipInterface);
  // void setDriver(const QString& driver);
  // void setDriverVersion(const QString& driverVersion);
  // void setFirmwareVersion(const QString& firmwareVersion);
  // void setCapabilities(const uint capabilities);
  void setState(const uint state);
  // void setStateReason(const std::tuple<uint, uint> stateReason);
  // void setManaged(const bool managed);
  // void setAutoConnect(const bool autoConnect);
  // void setFirmwareMissing(const bool firmwareMissing);
  // void setNmPluginMissing(const bool nmPluginMissing);
  // void setDeviceType(const uint deviceType);
  // void setPhysicalPortId(const QString& physicalPortId);
  // void setMtu(const uint mtu);
  // void setMetered(const bool metered);
  // void setReal(const bool real);
  // void setIp4Connectivity(const uint ip4Connectivity);
  // void setIp6Connectivity(const uint ip6Connectivity);
  // void setInterfaceFlags(const uint interfaceFlags);
  // void setHwAddress(const QString& hwAddress);
  // void setPorts(const QList<QDBusObjectPath>& ports);

  Link *link() const;

  IP4Config *ip4Config() const;
  IP6Config *ip6Config() const;

  const QList<Connection *>& availableConnections() const;
  virtual void addAvailableConnection(Connection *connection);
  virtual void removeAvailableConnection(Connection *connection);
  virtual void activateConnection(Connection *connection, const QDBusMessage &request);

  ActiveConnection* activeConnection() const;
  void setActiveConnection(ActiveConnection *activeConnection);

  virtual void disconnect(const QDBusMessage &request);

 signals:
  Q_SCRIPTABLE void StateChanged(const uint newState, const uint oldState, const uint reason);

  // void stateReasonChanged();
  void activeConnectionChanged();
  void ip4ConfigChanged();
  void ip6ConfigChanged();
  void availableConnectionsChanged();
  void mtuChanged();
  // void ip4ConnectivityChanged();
  // void ip6ConnectivityChanged();
  // void interfaceFlagsChanged();
  void hwAddressChanged();

 public slots:
  Q_SCRIPTABLE void Disconnect(const QDBusMessage &request);

 protected slots:
  void onIp4Changed();
  void onIp6Changed();
  
 protected:
  void updateIpState();
  IP4Config *m_ip4Config;
  IP6Config *m_ip6Config;
  QList<Connection *> m_availableConnections;
  ActiveConnection *m_activeConnection;
  Connection *m_defaultConnection;

  // QString m_udi;
  // QString m_path;
  // QString m_interface;
  // QString m_ipInterface;
  // QString m_driver;
  // QString m_driverVersion;
  // QString m_firmwareVersion;
  // uint m_capabilities;
  uint m_state;
  // QDBusObjectPath m_activeConnection;
  // QDBusObjectPath m_dhcp4Config;
  // QDBusObjectPath m_dhcp6Config;
  // bool m_managed;
  // bool m_autoConnect;
  // bool m_firmwareMissing;
  // bool m_nmPluginMissing;
  const uint m_deviceType;
  // QList<QDBusObjectPath> m_availableConnections;
  // QString m_physicalPortId;
  // uint m_mtu;
  // uint m_metered;
  // bool m_real;
  // uint m_ip4Connectivity;
  // uint m_ip6Connectivity;
  // uint m_interfaceFlags;
  // QString m_hwAddress;
  // QList<QDBusObjectPath> m_ports;
};



#endif