#ifndef IWD_WIRELESSDEVICE_H
#define IWD_WIRELESSDEVICE_H

#include "device.h"

class QTimer;
class IWD;
class IWDAccessPoint;

class IWDWirelessDevice : public Device {
  Q_OBJECT
  Q_CLASSINFO("D-Bus Interface", "org.freedesktop.NetworkManager.Device.Wireless")

  Q_PROPERTY(QString PermHwAddress READ permHwAddress CONSTANT)
  Q_PROPERTY(uint Mode READ mode CONSTANT)
  Q_PROPERTY(uint Bitrate READ bitrate NOTIFY bitrateChanged)
  Q_PROPERTY(QList<QDBusObjectPath> AccessPoints READ accessPointsList NOTIFY accessPointsChanged)
  Q_PROPERTY(QDBusObjectPath ActiveAccessPoint READ activeAccessPointPath NOTIFY activeAccessPointChanged)
  Q_PROPERTY(uint WirelessCapabilities READ wirelessCapabilities CONSTANT)
  Q_PROPERTY(qint64 LastScan READ lastScan NOTIFY lastScanChanged)

 public:
  IWDWirelessDevice(const QString &path, Link *link);

  QString permHwAddress() const;
  uint mode() const;
  uint bitrate() const;
  QList<QDBusObjectPath> accessPointsList() const;
  QDBusObjectPath activeAccessPointPath() const;
  uint wirelessCapabilities() const;
  qint64 lastScan() const;

  const QMap<QDBusObjectPath, IWDAccessPoint *>& accessPoints() const;
  IWDAccessPoint* addAccessPoint(const QDBusObjectPath &path, const QVariantMap &properties);
  void removeAccessPoint(const QDBusObjectPath &path);
  
  void addAvailableConnection(Connection *connection) override;
  void removeAvailableConnection(Connection *connection) override;
  void activateConnection(Connection *connection, const QDBusMessage &request) override;

  void disconnect(const QDBusMessage &request) override;

  bool powered() const;
  void setPowered(const bool powered);
  
 public slots:
  Q_SCRIPTABLE QList<QDBusObjectPath> GetAllAccessPoints();
  Q_SCRIPTABLE void RequestScan(const QVariantMap &options, const QDBusMessage &request);

 signals:
  Q_SCRIPTABLE void AccessPointAdded(const QDBusObjectPath &path);
  Q_SCRIPTABLE void AccessPointRemoved(const QDBusObjectPath &path);
  
  void bitrateChanged();
  void accessPointsChanged();
  void activeAccessPointChanged();
  void lastScanChanged();

  void poweredChanged(const bool powered);

 private slots:
  void dbusPropertiesChanged(const QString &interfaceName, const QVariantMap &properties, const QStringList &invalidatedProperties);
  void updateNetworkSignals();

 private:
  void propertiesChanged(const QVariantMap &properties, const QStringList &invalidatedProperties);
  void updateActiveConnection();
  void updateStationDiagnostic();
  void startUpdateNetworkSignals(); 

  const QString m_path;
  QTimer *m_updateSignalTimer;

  uint m_bitRate;
  
  bool m_powered;
  bool m_scanning;
  QString m_stationState;
  QDBusObjectPath m_connectedNetwork;
  qint64 m_lastScan;

  QMap<QDBusObjectPath, IWDAccessPoint *> m_accessPoints;
  IWDAccessPoint *m_connectedAccessPoint;
};

#endif