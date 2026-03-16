#ifndef WIREDEVICE_H
#define WIREDEVICE_H

#include "device.h"

class WiredDevice : public Device {
  Q_OBJECT
  Q_CLASSINFO("D-Bus Interface", "org.freedesktop.NetworkManager.Device.Wired")

  Q_PROPERTY(QString HwAddress READ hwAddress)
  Q_PROPERTY(QString PermHwAddress READ hwAddress CONSTANT)
  Q_PROPERTY(uint Speed READ speed NOTIFY carrierChanged)
  Q_PROPERTY(bool Carrier READ carrier NOTIFY carrierChanged)

 public:
  WiredDevice(Link *link);

  QString hwAddress() const;
  QString permHwAddress() const;
  uint speed() const;
  bool carrier() const;

  void activateConnection(Connection *connection, const QDBusMessage &request) override;
  void disconnect(const QDBusMessage &request) override;

 signals:
  void carrierChanged();

 private slots:
  void updateState();

 private:
  void setLinkUp(const bool up);
};

#endif