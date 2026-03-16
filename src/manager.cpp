#include "manager.h"

#include <QDBusMessage>
#include <QDBusMetaType>
#include <QDBusServiceWatcher>
#include <QDBusConnectionInterface>

#include <net/if.h>
#include <libnm/nm-dbus-interface.h>

#include "netlink.h"
#include "link.h"

#include "dbus.h"
#include "propertieschanged.h"
#include "settings.h"
#include "connection.h"
#include "activeconnection.h"
#include "defaultconnection.h"
#include "device.h"
#include "ipconfig.h"
#include "devicestatistics.h"
#include "wireddevice.h"

#include "iwd.h"
#include "iwdconnection.h" // IWYU pragma: keep 
#include "iwdwirelessdevice.h"

#include "resolved.h"

NetworkManager::NetworkManager(QObject *parent)
    : m_netlink{nullptr},
      m_iwd{nullptr},
      m_settings{nullptr},
      m_primaryConnection{nullptr},
      m_state{NM_STATE_DISCONNECTED},
      QObject(parent) {
  setObjectName(QLatin1StringView("/org/freedesktop/NetworkManager"));

  qDBusRegisterMetaType<QList<QVariantMap>>();
  qDBusRegisterMetaType<QMap<QString, QString>>();
  qDBusRegisterMetaType<std::tuple<uint, uint>>(); // Device state reason.
  qDBusRegisterMetaType<QMap<QDBusObjectPath, QMap<QString, QVariantMap>>>(); // DBusManagerStruct 
  qDBusRegisterMetaType<std::tuple<QDBusObjectPath, qint16>>(); // IWDORderedNetwork
  qDBusRegisterMetaType<QList<std::tuple<QDBusObjectPath, qint16>>>();
  qDBusRegisterMetaType<std::tuple<QDBusObjectPath, QDBusObjectPath>>();
  qDBusRegisterMetaType<QByteArrayList>();
  qDBusRegisterMetaType<std::tuple<int, QByteArray>>();
  qDBusRegisterMetaType<QList<std::tuple<int, QByteArray>>>();
}

NetworkManager::~NetworkManager() {
  dbus.unregisterService(QLatin1StringView("org.freedesktop.NetworkManager"));
}

bool NetworkManager::init() {
  if (!dbus.registerService(QLatin1StringView("org.freedesktop.NetworkManager"))) {
    qCritical("Unable to register \"org.freedesktop.NetworkManager\" service.");
    return false;
  }

  dbus.registerObject(objectName(), this, QDBusConnection::ExportScriptableContents);
  new PropertiesChanged(this);

  m_settings = new Settings(this);
  dbus.registerObject(m_settings->objectName(), m_settings, QDBusConnection::ExportScriptableContents);

  m_netlink = new Netlink(this);
  connect(m_netlink, &Netlink::linkAdded, this, &NetworkManager::onLinkAdded);

  auto *serviceWatcher = new QDBusServiceWatcher(this);
  serviceWatcher->addWatchedService(QLatin1StringView("net.connman.iwd"));
  serviceWatcher->addWatchedService(QLatin1StringView("org.freedesktop.resolve1"));
  serviceWatcher->setWatchMode(QDBusServiceWatcher::WatchForRegistration | QDBusServiceWatcher::WatchForUnregistration);
  serviceWatcher->setConnection(QDBusConnection::systemBus());
  connect(serviceWatcher, &QDBusServiceWatcher::serviceRegistered, this, &NetworkManager::onServiceRegistered);
  connect(serviceWatcher, &QDBusServiceWatcher::serviceUnregistered, this, &NetworkManager::onServiceUnregistered);

  if (QDBusConnection::systemBus().interface()->isServiceRegistered(QLatin1StringView("net.connman.iwd"))) iwdInit();
  if (!m_netlink->init()) return false; // Get all links after IWD init.
  if (QDBusConnection::systemBus().interface()->isServiceRegistered(QLatin1StringView("org.freedesktop.resolve1"))) resolvedInit();

  return true;
}

QDBusObjectPath NetworkManager::GetDeviceByIpIface(const QString &iface) const {
  for (const auto *d : m_devices) {
    if (d->ipInterface() == iface) {
      return QDBusObjectPath(d->objectName());
    }
  }

  return QDBusObjectPath(QLatin1StringView("/"));
}

QDBusObjectPath NetworkManager::ActivateConnection(const QDBusObjectPath &connectionPath, const QDBusObjectPath &devicePath, const QDBusObjectPath &specificObject, const QDBusMessage &request) {
  Device *device = nullptr;
  for (auto *d : m_devices) {
    if (d->objectName() == devicePath.path()) {
      device = d;
      break;
    }
  }

  if (device) {
    Connection *connection = nullptr;
    for (auto *c : device->availableConnections()) {
      if (c->objectName() == connectionPath.path()) {
        connection = c;
        break;
      }
    }

    if (connection) {
      device->activateConnection(connection, request);
    } else {
      auto reply = request.createErrorReply(QLatin1StringView("org.freedesktop.NetworkManager.Failed"), QLatin1StringView("No avaiable connection found"));
      dbus.send(reply);
    }
  } else {
    auto reply = request.createErrorReply(QLatin1StringView("org.freedesktop.NetworkManager.Failed"), QLatin1StringView("No device found"));
    dbus.send(reply);
  }

  return QDBusObjectPath(QLatin1StringView("/"));
}

std::tuple<QDBusObjectPath, QDBusObjectPath> NetworkManager::AddAndActivateConnection(const QMap<QString, QVariantMap> &connection, const QDBusObjectPath &devicePath, const QDBusObjectPath &specificObject, const QDBusMessage &request) {
  Device *device = nullptr;
  for (auto *d : m_devices) {
    if (d->objectName() == devicePath.path()) {
      device = d;
      break;
    }
  }

  if (device) {
    if (m_iwd && m_iwd->isIWDDevice(device->link()->index())) {
      m_iwd->addAndActivateConnection(connection, qobject_cast<IWDWirelessDevice *>(device), specificObject, request);
    }
  } else {
    auto reply = request.createErrorReply(QLatin1StringView("org.freedesktop.NetworkManager.Failed"), QLatin1StringView("No device found"));
    dbus.send(reply);
  }

  return { QDBusObjectPath(QLatin1StringView("/")), QDBusObjectPath(QLatin1StringView("/")) };
}

QMap<QString, QString> NetworkManager::GetPermissions() const {
  return {};
}

uint NetworkManager::CheckConnectivity() const {
  return connectivity();
}

void NetworkManager::onLinkAdded(Link *link) {
  if (link->name() == QLatin1StringView("lo")) return;

  Device *device = nullptr; 
  if (m_iwd && m_iwd->isIWDDevice(link->index())) {
    device = m_iwd->newIWDWirelessDevice(link);
  } else {
    device = new WiredDevice(link);
  }

  m_devices.append(device);

  new DeviceStatisticsAdaptor(link, device);
  dbus.registerObject(device->objectName(), device, QDBusConnection::ExportAdaptors | QDBusConnection::ExportScriptableContents);
  dbus.registerObject(device->ip4Config()->objectName(), device->ip4Config(), QDBusConnection::ExportScriptableContents);
  dbus.registerObject(device->ip6Config()->objectName(), device->ip6Config(), QDBusConnection::ExportScriptableContents);
  new PropertiesChanged(device);

  // plasma-nm doesn't watch for changed properties for ip configs anyways.
  // new PropertiesChanged(device->ip4Config());
  // new PropertiesChanged(device->ip6Config());

  emit DeviceAdded(QDBusObjectPath(device->objectName()));
  emit devicesChanged();

  connect(device, &QObject::destroyed, this, &NetworkManager::onDeviceRemoved);
  connect(device, &Device::activeConnectionChanged, this, &NetworkManager::onDeviceActiveConnectionChanged);

  connect(link, &Link::ipv4RoutesChanged, this, &NetworkManager::updatePrimaryConnection);
  connect(link, &Link::ipv6RoutesChanged, this, &NetworkManager::updatePrimaryConnection);

  if (device->deviceType() == NM_DEVICE_TYPE_ETHERNET) { // Add default connection for the device.
    Connection *connection = new DefaultConnection(device);

    dbus.registerObject(connection->objectName(), connection, QDBusConnection::ExportScriptableContents);
    new PropertiesChanged(connection);

    m_settings->addConnection(connection);
    device->addAvailableConnection(connection);
  }
}

void NetworkManager::onDeviceRemoved(QObject *device) {
  m_devices.removeOne(device);
  emit DeviceRemoved(QDBusObjectPath(device->objectName()));
  emit devicesChanged();
}

void NetworkManager::onDeviceActiveConnectionChanged() {
  emit activeConnectionsChanged();
  updatePrimaryConnection();
}

void NetworkManager::updatePrimaryConnection() {
  ActiveConnection *primaryConnection = nullptr;
  int priority = 10000;

  // Look for the active connection that has a link with default route and lowest metric.
  for (const auto *device : m_devices) {
    auto *activeConnection = device->activeConnection();
    if (!activeConnection) continue;

    for (const auto &route : device->link()->ipv4Routes()) {
      if (route.dest.prefixLen == 0 && route.gateway && route.priority <= priority) {
        primaryConnection = activeConnection;
        priority = route.priority;
        break;
      }
    }

    for (const auto &route : device->link()->ipv6Routes()) {
      if (route.dest.prefixLen == 0 && route.gateway && route.priority <= priority) {
        primaryConnection = activeConnection;
        priority = route.priority;
        break;
      }
    }
  }

  if (primaryConnection == m_primaryConnection) return;

  m_primaryConnection = primaryConnection;
  emit primaryConnectionChanged();
  updateState();
}

void NetworkManager::updateState() {
  uint newState = NM_STATE_DISCONNECTED;

  if (m_primaryConnection) { // Have primary connection with default route.
    newState = NM_STATE_CONNECTED_GLOBAL;
  } else {
    for (const auto *device : m_devices) {
      auto *activeConnection = device->activeConnection();
      if (!activeConnection) continue;

      if (activeConnection->state() == NM_ACTIVE_CONNECTION_STATE_ACTIVATED) {
        newState = NM_STATE_CONNECTED_LOCAL; // Have at least one activated connection but without default route.
        break;
      } else {
        newState = NM_STATE_CONNECTING;
      }
    }
  }
  
  if (m_state != newState) {
    m_state = newState;
    emit stateChanged();
    emit StateChanged(m_state);
  }
}

void NetworkManager::iwdInit() {
  if (m_iwd) return;

  m_iwd = new IWD(this);
  connect(m_iwd, &IWD::deviceAdded, this, &NetworkManager::onIWDDeviceAdded);
  connect(m_iwd, &IWD::connectionAdded, m_settings, &Settings::addConnection);
  connect(m_iwd, &IWD::wirelessEnabledChanged, this, &NetworkManager::wirelessEnabledChanged);
  m_iwd->init();

  emit wirelessEnabled();
}

void NetworkManager::iwdStop() {
  if (!m_iwd) return;
  delete m_iwd;
  m_iwd = nullptr;
  emit wirelessEnabled();
}

void NetworkManager::resolvedInit() {
  if (m_resolved) return;

  m_resolved = new Resolved(this);
  connect(m_resolved, &Resolved::dnsUpdated, this, &NetworkManager::onDNSUpdated);
  m_resolved->init();
}

void NetworkManager::resolvedStop() {
  if (!m_resolved) return;
  delete m_resolved;
  m_resolved = nullptr;
}

void NetworkManager::onServiceRegistered(const QString &service) {
  if (service == QLatin1StringView("net.connman.iwd")) {
    iwdInit();
  } else if (service == QLatin1StringView("org.freedesktop.resolve1")) {
    resolvedInit();
  }
}

void NetworkManager::onServiceUnregistered(const QString &service) {
  if (service == QLatin1StringView("net.connman.iwd")) {
    iwdStop();
  } else if (service == QLatin1StringView("org.freedesktop.resolve1")) {
    resolvedStop();
  }
}

void NetworkManager::onIWDDeviceAdded(const int index) {
  for (auto *device : m_devices) {
    // Readd device as IWD device.
    if (device->link()->index() == index) {
      if (!qobject_cast<IWDWirelessDevice *>(device)) {
        Link *link = device->link();
        delete device;
        onLinkAdded(link);
      }
      break;
    }
  }
}

void NetworkManager::onDNSUpdated(const int index, const QList<Address> &dnsServers4, const QList<Address6> &dnsServers6) {
  Device *device = nullptr;
  for (auto *d : m_devices) {
    if (d->link()->index() == index) {
      device = d;
      break;
    }
  }

  if (!device) return;

  QList<uint> nameservers4;
  for (const auto &dns : dnsServers4) {
    nameservers4.emplaceBack(dns.address.s_addr);
  }

  QByteArrayList nameservers6;
  for (const auto &dns : dnsServers6) {
    nameservers6.emplaceBack(reinterpret_cast<const char *>(&dns.address), sizeof(dns.address));
  }

  device->ip4Config()->setNameservers(nameservers4);
  device->ip6Config()->setNameservers(nameservers6);
}

void NetworkManager::setWirelessEnabled(const bool wirelessEnabled) {
  if (m_iwd) m_iwd->setWirelessEnabled(wirelessEnabled);
}

uint NetworkManager::connectivity() const {
  return NM_CONNECTIVITY_UNKNOWN;
}

QList<QDBusObjectPath> NetworkManager::devices() const {
  QList<QDBusObjectPath> list;
  for (const auto *device : m_devices) {
    list.emplace_back(device->objectName());
  }
  return list;
}

bool NetworkManager::networkingEnabled() const {
  return true;
}

bool NetworkManager::wirelessEnabled() const {
  return m_iwd ? m_iwd->wirelessEnabled() : false;
}

bool NetworkManager::wirelessHardwareEnabled() const {
  return m_iwd ? true : false;
}

QList<QDBusObjectPath> NetworkManager::activeConnections() const {
  QList<QDBusObjectPath> list;
  for (const auto *device : m_devices) {
    if (device->activeConnection()) list.emplace_back(device->activeConnection()->objectName());
  }
  return list;
}

uint NetworkManager::state() const {
  return m_state;
}

QDBusObjectPath NetworkManager::primaryConnection() const {
  return QDBusObjectPath(m_primaryConnection ? m_primaryConnection->objectName() : QLatin1StringView("/"));
}

// void NetworkManager::setPrimaryConnection(const QDBusObjectPath &primaryConnection) {
//   m_primaryConnection = primaryConnection;
//   emit primaryConnectionChanged();
// }

QString NetworkManager::version() const {
  return QLatin1StringView("1.54.3 (not real) (fake)");
}


