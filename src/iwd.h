#ifndef IWD_H
#define IWD_H

#include <QObject>
#include <QDBusObjectPath>
#include <QDBusMessage>

class Link;
class Device;
class Connection;
class IWDConnection;
class IWDWirelessDevice;
class IWDAccessPoint;

class IWD : public QObject {
  Q_OBJECT

 public:
  IWD(QObject *parent);

  void init();
  bool isIWDDevice(const int index) const;
  IWDWirelessDevice *newIWDWirelessDevice(Link *link);
  
  bool wirelessEnabled() const;
  void setWirelessEnabled(const bool wirelessEnabled);

  virtual void addAndActivateConnection(const QMap<QString, QVariantMap> &connection, IWDWirelessDevice *device, const QDBusObjectPath &specificObject, const QDBusMessage &request);

 signals:
  void deviceAdded(const int index);
  void connectionAdded(IWDConnection *connection);
  void wirelessEnabledChanged(const bool wirelessEnabled);

 private slots:
  void dbusInterfacesAdded(const QDBusObjectPath &path, const QMap<QString, QVariantMap> &interfaces);
  void dbusInterfacesRemoved(const QDBusObjectPath &path, const QStringList &interfaces);

  void onDeviceRemoved(QObject *device);
  void onDevicePoweredChanged(const bool powered);

 private:
  void onNetworkAdded(const QDBusObjectPath &path, const QVariantMap &properties);
  void onNetworkRemoved(const QDBusObjectPath &path);

  void onDeviceAdded(const QDBusObjectPath &path, const QVariantMap &properties);
  // void onDeviceRemoved(const QDBusObjectPath &path);

  void onKnownNetworkAdded(const QDBusObjectPath &path, const QVariantMap &properties);
  void onKnownNetworkRemoved(const QDBusObjectPath &path);

  bool m_wirelessEnabled;
  QMap<int, QDBusObjectPath> m_devicePaths;
  QMap<QDBusObjectPath, IWDWirelessDevice *> m_devices;
  QMap<QDBusObjectPath, IWDConnection *> m_knownNetworks;
};

#endif