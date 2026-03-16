#ifndef ACTIVECONNECTION_H
#define ACTIVECONNECTION_H

#include <QObject>
#include <QDBusObjectPath>

class Device;
class Connection;

class ActiveConnection : public QObject {
  Q_OBJECT
  Q_CLASSINFO("D-Bus Interface", "org.freedesktop.NetworkManager.Connection.Active")

  Q_PROPERTY(QDBusObjectPath Connection READ connectionPath CONSTANT)
  Q_PROPERTY(QDBusObjectPath SpecificObject READ specificObject CONSTANT)
  Q_PROPERTY(QString Id READ id CONSTANT)
  Q_PROPERTY(QString Uuid READ uuid CONSTANT)
  Q_PROPERTY(QString Type READ type CONSTANT)
  Q_PROPERTY(QList<QDBusObjectPath> Devices READ devices CONSTANT)
  Q_PROPERTY(uint State READ state NOTIFY StateChanged)
  // Q_PROPERTY(uint StateFlags READ stateFlags)
  Q_PROPERTY(bool Default READ isDefault CONSTANT)
  Q_PROPERTY(QDBusObjectPath Ip4Config READ ip4ConfigPath CONSTANT)
  // Q_PROPERTY(QDBusObjectPath Dhcp4Config READ dhcp4ConfigPath CONSTANT)
  Q_PROPERTY(bool Default6 READ isDefault CONSTANT)
  Q_PROPERTY(QDBusObjectPath Ip6Config READ ip6ConfigPath CONSTANT)
  // Q_PROPERTY(QDBusObjectPath Dhcp6Config READ dhcp6ConfigPath CONSTANT)
  Q_PROPERTY(bool Vpn READ vpn CONSTANT)
  // Q_PROPERTY(QDBusObjectPath Controller READ controller CONSTANT)
  // Q_PROPERTY(QDBusObjectPath Master READ master CONSTANT)

 public:
  ActiveConnection(Device *device, Connection *connection);

  QDBusObjectPath connectionPath() const;
  QDBusObjectPath specificObject() const;
  QString id() const;
  QString uuid() const;
  QString type() const;
  QList<QDBusObjectPath> devices() const;
  uint state() const;
  // uint stateFlags() const;
  bool isDefault() const;
  QDBusObjectPath ip4ConfigPath() const;
  // QDBusObjectPath dhcp4ConfigPath() const;
  QDBusObjectPath ip6ConfigPath() const;
  // QDBusObjectPath dhcp6ConfigPath() const;
  bool vpn() const;
  // QDBusObjectPath controller() const;
  // QDBusObjectPath master() const;

  // void setConnection(const QDBusObjectPath& connection);
  void setSpecificObject(const QDBusObjectPath& specificObject);
  // void setId(const QString& id);
  // void setUuid(const QString& uuid);
  // void setType(const QString& type);
  // void setDevices(const QList<QDBusObjectPath>& devices);
  void setState(const uint state);
  // void setStateFlags(const uint stateFlags);
  // void setIsDefault(const bool isDefault);
  // void setIp4Config(const QDBusObjectPath& ip4Config);
  // void setDhcp4Config(const QDBusObjectPath& dhcp4Config);
  // void setIp6Config(const QDBusObjectPath& ip6Config);
  // void setDhcp6Config(const QDBusObjectPath& dhcp6Config);
  // void setVpn(const bool vpn);
  // void setController(const QDBusObjectPath& controller);
  // void setMaster(const QDBusObjectPath& master);

  Device *device() const;
  Connection *connection() const;

 signals:
  Q_SCRIPTABLE void StateChanged(uint state, uint reason);
  
 public slots:
  void updateState(const uint deviceState);

 private:
  Device *m_device;

  // QDBusObjectPath m_connection;
  QDBusObjectPath m_specificObject;
  // QString m_id;
  // QString m_uuid;
  // QString m_type;
  // QList<QDBusObjectPath> m_devices;
  uint m_state;
  // uint m_stateFlags;
  // bool m_isDefault;
  // QDBusObjectPath m_ip4Config;
  // QDBusObjectPath m_dhcp4Config;
  // QDBusObjectPath m_ip6Config;
  // QDBusObjectPath m_dhcp6Config;
  // bool m_vpn;
  // QDBusObjectPath m_controller;
  // QDBusObjectPath m_master;
};

#endif