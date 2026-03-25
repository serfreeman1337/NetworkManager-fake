#include "wireddevice.h"

#include <QFile>

#include <net/if.h>
#include <libnm/nm-dbus-interface.h>

#include "link.h"

WiredDevice::WiredDevice(Link *link)
    : Device(NM_DEVICE_TYPE_ETHERNET, link) {
  connect(link, &Link::flagsChanged, this, &WiredDevice::updateState);
  connect(link, &Link::carrierChanged, this, &WiredDevice::carrierChanged);
  updateState();
}

QString WiredDevice::hwAddress() const {
  return Device::hwAddress();
}

QString WiredDevice::permHwAddress() const {
  return QByteArray(link()->permHwAddress(), 6).toHex(':');;
}

uint WiredDevice::speed() const {
  QFile f("/sys/class/net/" + link()->name() + "/speed");
  if (!f.open(QIODeviceBase::ReadOnly)) {
    return 0;
  }
  return f.readAll().toInt();
}

bool WiredDevice::carrier() const {
  return link()->carrier();
}

void WiredDevice::activateConnection(Connection *connection, const QDBusMessage &request) {
  setLinkUp(true);
}

void WiredDevice::disconnect(const QDBusMessage &request) {
  setLinkUp(false);
}

void WiredDevice::updateState() {
  if (link()->flags() & IFF_RUNNING) {
    if (m_state != NM_DEVICE_STATE_IP_CONFIG && m_state != NM_DEVICE_STATE_ACTIVATED) {
      if (link()->master()) {
        setState(NM_DEVICE_STATE_ACTIVATED);
        return;
      }

      setState(NM_DEVICE_STATE_IP_CONFIG);
      updateIpState();
    }
  } else {
    setState(NM_DEVICE_STATE_DISCONNECTED);
  }
}

void WiredDevice::setLinkUp(const bool up) {
  link()->setLinkUp(up);
}