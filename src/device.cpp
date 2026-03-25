#include "device.h"

#include <QByteArray>
#include <QDBusConnection>

#include <net/if.h>
#include <libnm/nm-dbus-interface.h>

#include "link.h"
#include "ipconfig.h"
#include "connection.h"
#include "activeconnection.h"

Device::Device(const uint deviceType, Link *link) 
    : m_ip4Config{new IP4Config(this)},
      m_ip6Config{new IP6Config(this)},
      m_activeConnection{nullptr},
      m_defaultConnection{nullptr},
      // m_capabilities{0},
      m_state{NM_DEVICE_STATE_UNKNOWN},
      // m_managed{false},
      // m_autoConnect{false},
      // m_firmwareMissing{false},
      // m_nmPluginMissing{false},
      m_deviceType{deviceType},
      // m_mtu{0},deviceType
      // m_metered{false},
      // m_real{false},
      // m_ip4Connectivity{0},
      // m_ip6Connectivity{0},
      // m_interfaceFlags{0},
      QObject(link) {
  setObjectName(QLatin1StringView("/org/freedesktop/NetworkManager/Devices/") + QString::number(link->index()));

  connect(link, &Link::ipv4AddressesChanged, this, &Device::onIp4Changed);
  connect(link, &Link::ipv6AddressesChanged, this, &Device::onIp6Changed);
  connect(link, &Link::ipv4RoutesChanged, this, &Device::onIp4Changed);
  connect(link, &Link::ipv6RoutesChanged, this, &Device::onIp6Changed);
  updateIpState();
}

// QString Device::udi() const { return m_udi; }
// QString Device::path() const { return m_path; }
QString Device::interface() const { return link()->name(); }
QString Device::ipInterface() const { return link()->name(); }
// QString Device::driver() const { return m_driver; }
// QString Device::driverVersion() const { return m_driverVersion; }
// QString Device::firmwareVersion() const { return m_firmwareVersion; }
// uint Device::capabilities() const { return m_capabilities; }
uint Device::state() const { return m_state; }
std::tuple<uint, uint> Device::stateReason() const { return { m_state, 0 }; }
QDBusObjectPath Device::activeConnectionPath() const { return QDBusObjectPath(m_activeConnection ? m_activeConnection->objectName() : QLatin1StringView("/")); }
QDBusObjectPath Device::ip4ConfigPath() const { return QDBusObjectPath(m_ip4Config->objectName()); } 
// QDBusObjectPath Device::dhcp4ConfigPath() const { return QDBusObjectPath("/"); }
QDBusObjectPath Device::ip6ConfigPath() const { return QDBusObjectPath(m_ip6Config->objectName()); }
// QDBusObjectPath Device::dhcp6ConfigPath() const { return QDBusObjectPath("/"); }
bool Device::managed() const { return true; }
// bool Device::autoConnect() const { return m_autoConnect; }
// bool Device::firmwareMissing() const { return m_firmwareMissing; }
// bool Device::nmPluginMissing() const { return m_nmPluginMissing; }
uint Device::deviceType() const { return m_deviceType; }

QList<QDBusObjectPath> Device::availableConnectionPaths() const {
  QList<QDBusObjectPath> availableConnections;
  for (const auto *connection : m_availableConnections) {
    availableConnections.emplace_back(connection->objectName());
  }
  return availableConnections;
}

// QString Device::physicalPortId() const { return m_physicalPortId; }
uint Device::mtu() const { return link()->mtu(); }
// uint Device::metered() const { return m_metered; }
bool Device::real() const { return true; } // (no fake)
// uint Device::ip4Connectivity() const { return m_ip4Connectivity; }
// uint Device::ip6Connectivity() const { return m_ip6Connectivity; }
// uint Device::interfaceFlags() const { return m_interfaceFlags; }
QString Device::hwAddress() const { return QByteArray(link()->hwAddress(), 6).toHex(':'); }
// QList<QDBusObjectPath> Device::ports() const { return m_ports; }

// void Device::setUdi(const QString& udi) { m_udi = udi; }
// void Device::setPath(const QString& path) { m_path = path; }
// void Device::setInterface(const QString& interface) { m_interface = interface; }
// void Device::setIpInterface(const QString& ipInterface) { m_ipInterface = ipInterface; }
// void Device::setDriver(const QString& driver) { m_driver = driver; }
// void Device::setDriverVersion(const QString& driverVersion) { m_driverVersion = driverVersion; }
// void Device::setFirmwareVersion(const QString& firmwareVersion) { m_firmwareVersion = firmwareVersion; }
// void Device::setCapabilities(const uint capabilities) { m_capabilities = capabilities; }

void Device::setState(const uint state) {
  if (state == m_state) return;
  const uint old_state = m_state;
  m_state = state;
  emit StateChanged(state, old_state, 0);
}

// void Device::setStateReason(const DeviceStateReason stateReason) {
//   m_stateReason = stateReason;
//   emit stateReasonChanged();
// }

// void Device::setManaged(const bool managed) { m_managed = managed; }
// void Device::setAutoConnect(const bool autoConnect) { m_autoConnect = autoConnect; }
// void Device::setFirmwareMissing(const bool firmwareMissing) { m_firmwareMissing = firmwareMissing; }
// void Device::setNmPluginMissing(const bool nmPluginMissing) { m_nmPluginMissing = nmPluginMissing; }
// void Device::setDeviceType(const uint deviceType) { m_deviceType = deviceType; }

// void Device::setPhysicalPortId(const QString& physicalPortId) { m_physicalPortId = physicalPortId; }
// void Device::setMtu(const uint mtu) {
//   m_mtu = mtu;
//   emit mtuChanged();
// }

// void Device::setMetered(const bool metered) {m_metered = metered; }
// void Device::setReal(const bool real) { m_real = real; }

// void Device::setIp4Connectivity(const uint ip4Connectivity) {
//   m_ip4Connectivity = ip4Connectivity;
//   emit ip4ConnectivityChanged();
// }

// void Device::setIp6Connectivity(const uint ip6Connectivity) {
//   m_ip6Connectivity = ip6Connectivity;
//   emit ip6ConnectivityChanged();
// }

// void Device::setInterfaceFlags(const uint interfaceFlags) {
//   m_interfaceFlags = interfaceFlags;
//   emit interfaceFlagsChanged();
// }

// void Device::setHwAddress(const QString& hwAddress) {
//   m_hwAddress = hwAddress;
//   emit hwAddressChanged();
// }

// void Device::setPorts(const QList<QDBusObjectPath>& ports) { m_ports = ports; } 

Link *Device::link() const { return qobject_cast<Link *>(parent()); }

IP4Config *Device::ip4Config() const { return m_ip4Config; }
IP6Config *Device::ip6Config() const { return m_ip6Config; }

const QList<Connection *>& Device::availableConnections() const {
  return m_availableConnections;
}

void Device::addAvailableConnection(Connection *connection) {
  if (m_availableConnections.contains(connection)) return;
  m_availableConnections.append(connection);
  emit availableConnectionsChanged();
}

void Device::removeAvailableConnection(Connection *connection) {
  if (!m_availableConnections.removeOne(connection)) return;
  emit availableConnectionsChanged();
}

void Device::activateConnection(Connection *connection, const QDBusMessage &request) {
}

ActiveConnection *Device::activeConnection() const { return m_activeConnection; }

void Device::setActiveConnection(ActiveConnection *activeConnection) {
  if (m_activeConnection == activeConnection) return;  
  m_activeConnection = activeConnection;
  emit activeConnectionChanged();
}

void Device::disconnect(const QDBusMessage &requset) {
}

void Device::Disconnect(const QDBusMessage &request) {
  disconnect(request);
}

void Device::onIp4Changed() {
  updateIpState();
  emit ip4ConfigChanged();
}

void Device::onIp6Changed() {
  updateIpState();
  emit ip6ConfigChanged();
}

void Device::updateIpState() {
  if (m_state != NM_DEVICE_STATE_IP_CONFIG && m_state != NM_DEVICE_STATE_ACTIVATED) return;

  bool hasIp = false;

  // Device considered activated when it has at least one non link-local address.
  for (const auto &ipAddress : link()->ipv4Addresses()) {
    if (!ipAddress.address.isLinkLocal()) {
      hasIp = true;
      break;
    }
  }

  if (!hasIp) {
    for (const auto &ipAddress : link()->ipv6Addresses()) {
      if (!ipAddress.address.isLinkLocal()) {
        hasIp = true;
        break;
      }
    }
  }

  setState(hasIp ? NM_DEVICE_STATE_ACTIVATED : NM_DEVICE_STATE_IP_CONFIG);
}