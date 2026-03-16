#include "iwd.h"

#include <QSettings>
#include <QDBusMessage>
#include <QDBusReply>

#include "link.h"
#include "dbus.h"
#include "propertieschanged.h"
#include "iwdagent.h"
#include "iwdconnection.h"
#include "iwdwirelessdevice.h"
#include "iwdaccesspoint.h"

IWD::IWD(QObject *parent)
    : m_wirelessEnabled{false},
      QObject(parent) {
}

void IWD::init() {
  QDBusConnection::systemBus().connect(QLatin1StringView("net.connman.iwd"), QLatin1StringView("/"), QLatin1StringView("org.freedesktop.DBus.ObjectManager"), QLatin1StringView("InterfacesAdded"), this, SLOT(dbusInterfacesAdded(QDBusObjectPath, QMap<QString, QVariantMap>)));
  QDBusConnection::systemBus().connect(QLatin1StringView("net.connman.iwd"), QLatin1StringView("/"), QLatin1StringView("org.freedesktop.DBus.ObjectManager"), QLatin1StringView("InterfacesRemoved"), this, SLOT(dbusInterfacesRemoved(QDBusObjectPath, QStringList)));

  auto message = QDBusMessage::createMethodCall(QLatin1StringView("net.connman.iwd"), QLatin1StringView("/"), QLatin1StringView("org.freedesktop.DBus.ObjectManager"), QLatin1StringView("GetManagedObjects"));
  QDBusReply<QMap<QDBusObjectPath, QMap<QString, QVariantMap>>> reply = QDBusConnection::systemBus().call(message);

  if (reply.isValid()) {
    for (const auto &[path, interfaces] : reply.value().asKeyValueRange()) {
      if (interfaces.firstKey() == QLatin1StringView("net.connman.iwd.Device")) {
        onDeviceAdded(path, interfaces.first());
      } else if (interfaces.firstKey() == QLatin1StringView("net.connman.iwd.KnownNetwork")) {
        onKnownNetworkAdded(path, interfaces.first());
      }
    }
  }
}

bool IWD::isIWDDevice(const int index) const {
  return m_devicePaths.contains(index);
}

IWDWirelessDevice *IWD::newIWDWirelessDevice(Link *link) {
  QDBusObjectPath path = m_devicePaths.value(link->index());
  auto *device = new IWDWirelessDevice(path.path(), link);
  m_devices[path] = device;
  connect(device, &QObject::destroyed, this, &IWD::onDeviceRemoved);

  // Add networks for this device.
  QDBusMessage message = QDBusMessage::createMethodCall(QLatin1StringView("net.connman.iwd"), QLatin1StringView("/"), QLatin1StringView("org.freedesktop.DBus.ObjectManager"), QLatin1StringView("GetManagedObjects"));
  QDBusReply<QMap<QDBusObjectPath, QMap<QString, QVariantMap>>> reply = QDBusConnection::systemBus().call(message);
  if (reply.isValid()) {
    for (const auto &[path, interfaces] : reply.value().asKeyValueRange()) {
      if (interfaces.firstKey() == QLatin1StringView("net.connman.iwd.Network")) {
        onNetworkAdded(path, interfaces.first());
      }
    }
  }

  connect(device, &IWDWirelessDevice::poweredChanged, this, &IWD::onDevicePoweredChanged);
  if (device->powered()) {
    if (!m_wirelessEnabled) {
      m_wirelessEnabled = true;
      emit wirelessEnabledChanged(m_wirelessEnabled);
    }
  } else if (m_wirelessEnabled) {
    device->setPowered(true);
  }

  return device;
}

bool IWD::wirelessEnabled() const {
  return m_wirelessEnabled;
}

void IWD::setWirelessEnabled(const bool wirelessEnabled) {
  if (m_wirelessEnabled == wirelessEnabled) return;
  for (auto *device : m_devices) { // Set all devices powered or not.
    device->setPowered(wirelessEnabled);
  }
}

void IWD::addAndActivateConnection(const QMap<QString, QVariantMap> &connection, IWDWirelessDevice *device, const QDBusObjectPath &specificObject, const QDBusMessage &request) {
  IWDAccessPoint *accessPoint = nullptr;
  for (auto *ap : device->accessPoints()) {
    if (ap->objectName() == specificObject.path()) {
      accessPoint = ap;
      break;
    }
  }

  if (!accessPoint) {
    dbus.send(request.createErrorReply(QLatin1StringView("org.freedesktop.NetworkManager.Failed"), QLatin1StringView("No access point found")));
    return;
  }

  IWDAgent *agent = new IWDAgent(accessPoint->iwdPath(), connection[QLatin1StringView("802-11-wireless-security")][QLatin1StringView("psk")].toString(), nullptr);

  QDBusPendingReply<void> reply = accessPoint->connect();
  QDBusPendingCallWatcher *watcher = new QDBusPendingCallWatcher(reply, this);
  agent->setParent(watcher);

  request.setDelayedReply(true);
  connect(watcher, &QDBusPendingCallWatcher::finished, this, [request](QDBusPendingCallWatcher *call) {
    QDBusPendingReply<void> reply = *call;

    if (reply.isValid()) {
      dbus.send(request.createReply({ QDBusObjectPath(QLatin1StringView("/")), QDBusObjectPath(QLatin1StringView("/")) }));
    } else {
      dbus.send(request.createErrorReply(reply.error()));
    }

    delete call;
  });
}

void IWD::dbusInterfacesAdded(const QDBusObjectPath &path, const QMap<QString, QVariantMap>& interfaces) {
  if (interfaces.firstKey() == QLatin1StringView("net.connman.iwd.Network")) {
    onNetworkAdded(path, interfaces.first());
  } else if (interfaces.firstKey() == QLatin1StringView("net.connman.iwd.Device")) {
    onDeviceAdded(path, interfaces.first());
  } else if (interfaces.firstKey() == QLatin1StringView("net.connman.iwd.KnownNetwork")) {
    onKnownNetworkAdded(path, interfaces.first());
  }
}

void IWD::dbusInterfacesRemoved(const QDBusObjectPath &path, const QStringList& interfaces) {
  if (interfaces.first() == QLatin1StringView("net.connman.iwd.Network")) {
    onNetworkRemoved(path);
  } else if (interfaces.first() == QLatin1StringView("net.connman.iwd.KnownNetwork")) {
    onKnownNetworkRemoved(path);
  }
}

void IWD::onDeviceRemoved(QObject *device) {
  for (const auto &[path, d] : m_devices.asKeyValueRange()) {
    if (d == device) {
      const int index = path.path().section('/', -1).toInt();
      m_devices.remove(path);
      m_devicePaths.remove(index);
      onDevicePoweredChanged(false);
      break;
    }
  }
}

void IWD::onDevicePoweredChanged(const bool powered) {
  if (powered) {
    if (!m_wirelessEnabled) {
      m_wirelessEnabled = true;
      emit wirelessEnabledChanged(m_wirelessEnabled);
    }
  } else {
    bool wirelessEnabled = false;
    for (const auto *device : m_devices) { // See if there're any other powered devices.
      if (device->powered()) {
        wirelessEnabled = true;
        break;
      }
    }
    if (m_wirelessEnabled != wirelessEnabled) {
      m_wirelessEnabled = wirelessEnabled;
      emit wirelessEnabledChanged(m_wirelessEnabled);
    }
  }
}

void IWD::onNetworkAdded(const QDBusObjectPath &path, const QVariantMap &properties) {
  auto *device = m_devices.value(properties[QLatin1StringView("Device")].value<QDBusObjectPath>());
  if (!device) return;

  auto *accessPoint = device->addAccessPoint(path, properties);

  auto *connection = m_knownNetworks.value(properties[QLatin1StringView("KnownNetwork")].value<QDBusObjectPath>());
  if (connection) {
    accessPoint->setKnownNetwork(connection);
  }
}

void IWD::onNetworkRemoved(const QDBusObjectPath &path) {
  auto *device = m_devices.value(QDBusObjectPath(path.path().section('/', 0, 5)));
  if (!device) return;
  device->removeAccessPoint(path);
}

void IWD::onDeviceAdded(const QDBusObjectPath &path, const QVariantMap &properties) {
  const int index = path.path().section('/', -1).toInt();
  m_devicePaths[index] = path;
  emit deviceAdded(index);
}

void IWD::onKnownNetworkAdded(const QDBusObjectPath &path, const QVariantMap &properties) {
  IWDConnection *&connection = m_knownNetworks[path];
  if (connection) return;

  connection = new IWDConnection(path.path(), properties, this);

  dbus.registerObject(connection->objectName(), connection, QDBusConnection::ExportScriptableContents);
  new PropertiesChanged(connection);

  emit connectionAdded(connection);

  // Set this known network for every access points.
  const QString networkPath = path.path().section('/', -1);
  for (const auto &[devicePath, device] : m_devices.asKeyValueRange()) {
    const QDBusObjectPath accessPointPath(devicePath.path() + QLatin1StringView("/") + networkPath);

    IWDAccessPoint *accessPoint = device->accessPoints().value(accessPointPath);
    if (!accessPoint) continue;

    accessPoint->setKnownNetwork(connection);
  }
}

void IWD::onKnownNetworkRemoved(const QDBusObjectPath &path) {
  IWDConnection *connection = m_knownNetworks.take(path);
  if (!connection) return;

  // Unset this known network for every access points.
  const QString networkPath = path.path().section('/', -1);
  for (const auto &[devicePath, device] : m_devices.asKeyValueRange()) {
    const QDBusObjectPath accessPointPath(devicePath.path() + QLatin1StringView("/") + networkPath);

    IWDAccessPoint *accessPoint = device->accessPoints().value(accessPointPath);
    if (!accessPoint) continue;

    accessPoint->setKnownNetwork(nullptr);
  }

  delete connection;
}