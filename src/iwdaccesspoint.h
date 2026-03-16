#ifndef IWD_ACCESSPOINT_H
#define IWD_ACCESSPOINT_H

#include <QObject>
#include <QDBusObjectPath>
#include <QDBusPendingReply>

class IWDWirelessDevice;
class IWDConnection;

class IWDAccessPoint : public QObject {
  Q_OBJECT
  Q_CLASSINFO("D-Bus Interface", "org.freedesktop.NetworkManager.AccessPoint")

  Q_PROPERTY(uint Flags READ flags CONSTANT)
  Q_PROPERTY(uint WpaFlags READ wpaFlags CONSTANT)
  Q_PROPERTY(uint RsnFlags READ rsnFlags CONSTANT)
  Q_PROPERTY(QByteArray Ssid READ ssid CONSTANT)
  Q_PROPERTY(uint Frequency READ frequency NOTIFY frequencyChanged)
  Q_PROPERTY(QString HwAddress READ hwAddress NOTIFY hwAddressChanged)
  Q_PROPERTY(uint Mode READ mode CONSTANT)
  Q_PROPERTY(uint MaxBitrate READ maxBitrate CONSTANT)
  Q_PROPERTY(uint Bandwidth READ bandwidth CONSTANT)
  Q_PROPERTY(quint8 Strength READ strength NOTIFY strengthChanged)
  Q_PROPERTY(int LastSeen READ lastSeen NOTIFY lastSeenChanged)

 public:
  IWDAccessPoint(const QString &path, const QVariantMap &properties, IWDWirelessDevice *device);
  ~IWDAccessPoint();

  uint flags() const;
  uint wpaFlags() const;
  uint rsnFlags() const;
  QByteArray ssid() const;
  uint frequency() const;
  QString hwAddress() const;
  uint mode() const;
  uint maxBitrate() const;
  uint bandwidth() const;
  quint8 strength() const;
  int lastSeen() const;

  void setFrequency(const uint frequency);
  void setHwAddress(const QString &hwAddress);
  void setLastSeen(const int lastSeen);

  IWDWirelessDevice *device() const;
  IWDConnection *knownNetwork() const;
  QString iwdPath() const;

  void setSignalStrength(const qint16 signalStrength);
  void setKnownNetwork(IWDConnection *connection);

  QDBusPendingReply<void> connect() const;

 signals:
  void rsnFlagsChanged();
  void frequencyChanged();
  void hwAddressChanged();
  void maxBitrateChanged();
  void strengthChanged();
  void lastSeenChanged();

 private:
  void propertiesChanged(const QVariantMap &properties);

  const QString m_path;
  IWDConnection *m_knownNetwork;

  uint m_rsnFlags;
  uint m_frequency;
  uint m_maxBitrate;
  int m_lastSeen;

  QString m_name;
  bool m_connected;
  QString m_type;
  // QDBusObjectPath m_devicePath;
  QString m_address;

  qint16 m_signalStrength;
};

#endif