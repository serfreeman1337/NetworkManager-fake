#include "defaultconnection.h"

#include <QTimer>

#include <libnm/nm-dbus-interface.h>

#include "dbus.h"
#include "propertieschanged.h"
#include "link.h"
#include "device.h"
#include "activeconnection.h"

DefaultConnection::DefaultConnection(Device *device)
    : Connection(QString::number(device->link()->index()), device->ipInterface(), QLatin1StringView("802-3-ethernet"), device) {
  connect(device, &Device::StateChanged, this, &DefaultConnection::updateActiveConnection);
  updateActiveConnection(device->state());
}

void DefaultConnection::updateActiveConnection(const uint deviceState) {
  Device *device = qobject_cast<Device *>(parent());

  if (deviceState == NM_DEVICE_STATE_IP_CONFIG || deviceState == NM_DEVICE_STATE_ACTIVATED) {
    if (!device->activeConnection()) {
      ActiveConnection *activeConnection = new ActiveConnection(device, this);

      dbus.registerObject(activeConnection->objectName(), activeConnection, QDBusConnection::ExportScriptableContents);
      new PropertiesChanged(activeConnection);

      device->setActiveConnection(activeConnection);
    }
  } else if (deviceState == NM_DEVICE_STATE_DISCONNECTED || deviceState == NM_DEVICE_STATE_UNAVAILABLE) {
    ActiveConnection *activeConnection = device->activeConnection();
    if (activeConnection && activeConnection->parent() == this) {
      activeConnection->setState(NM_ACTIVE_CONNECTION_STATE_DEACTIVATED);
      device->setActiveConnection(nullptr);
      delete activeConnection;
    }
  }
}
