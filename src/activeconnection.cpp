#include "activeconnection.h"

#include <libnm/nm-dbus-interface.h>

#include "device.h"
#include "connection.h"

ActiveConnection::ActiveConnection(Device *device, Connection *connection)
    : m_device{device},
      m_specificObject("/"),
      m_state{NM_ACTIVE_CONNECTION_STATE_UNKNOWN},
      QObject(connection) {
  setObjectName(QLatin1StringView("/org/freedesktop/NetworkManager/ActiveConnection/") + connection->objectName().section('/', -1));

  connect(device, &Device::StateChanged, this, &ActiveConnection::updateState);
  updateState(device->state());
}

QDBusObjectPath ActiveConnection::connectionPath() const { return QDBusObjectPath(connection()->objectName()); }
QDBusObjectPath ActiveConnection::specificObject() const { return m_specificObject; }
QString ActiveConnection::id() const { return connection()->connectionId(); }
QString ActiveConnection::uuid() const { return connection()->connectionUuid(); }
QString ActiveConnection::type() const { return connection()->connectionType(); }
QList<QDBusObjectPath> ActiveConnection::devices() const { return { QDBusObjectPath(m_device->objectName()) }; }
uint ActiveConnection::state() const { return m_state; }
bool ActiveConnection::isDefault() const { return true; }
QDBusObjectPath ActiveConnection::ip4ConfigPath() const { return m_device->ip4ConfigPath(); }
// QDBusObjectPath ActiveConnection::dhcp4ConfigPath() const { return m_device->dhcp4ConfigPath(); }
QDBusObjectPath ActiveConnection::ip6ConfigPath() const { return m_device->ip6ConfigPath(); }
// QDBusObjectPath ActiveConnection::dhcp6ConfigPath() const { return m_device->dhcp6ConfigPath(); }
bool ActiveConnection::vpn() const { return false; }
// QDBusObjectPath ActiveConnection::controller() const { return QDBusObjectPath("/"); }
// QDBusObjectPath ActiveConnection::master() const { return QDBusObjectPath("/"); }

// void ActiveConnection::setConnection(const QDBusObjectPath& connection) { m_connection = connection; }
void ActiveConnection::setSpecificObject(const QDBusObjectPath& specificObject) { m_specificObject = specificObject; }
// void ActiveConnection::setId(const QString& id) { m_id = id; }
// void ActiveConnection::setUuid(const QString& uuid) { m_uuid = uuid; }
// void ActiveConnection::setType(const QString& type) { m_type = type; }
// void ActiveConnection::setDevices(const QList<QDBusObjectPath>& devices) { m_devices = devices; }

void ActiveConnection::setState(const uint state) {
  if (state == m_state) return;
  m_state = state;
  emit StateChanged(state, 0);
}

// void ActiveConnection::setStateFlags(const uint stateFlags) { m_stateFlags = stateFlags; }
// void ActiveConnection::setIsDefault(const bool isDefault) { m_isDefault = isDefault; }
// void ActiveConnection::setIp4Config(const QDBusObjectPath& ip4Config) { m_ip4Config = ip4Config; }
// void ActiveConnection::setDhcp4Config(const QDBusObjectPath& dhcp4Config) { m_dhcp4Config = dhcp4Config; }
// void ActiveConnection::setIp6Config(const QDBusObjectPath& ip6Config) { m_ip6Config = ip6Config; }
// void ActiveConnection::setDhcp6Config(const QDBusObjectPath& dhcp6Config) { m_dhcp6Config = dhcp6Config; }
// void ActiveConnection::setVpn(const bool vpn) { m_vpn = vpn; }
// void ActiveConnection::setController(const QDBusObjectPath& controller) { m_controller = controller; }
// void ActiveConnection::setMaster(const QDBusObjectPath& master) { m_master = master; }

Device *ActiveConnection::device() const { return m_device; }
Connection *ActiveConnection::connection() const { return qobject_cast<Connection *>(parent()); }

void ActiveConnection::updateState(const uint deviceState) {
  switch (deviceState) {
    case NM_DEVICE_STATE_CONFIG:
    case NM_DEVICE_STATE_IP_CONFIG:
      setState(NM_ACTIVE_CONNECTION_STATE_ACTIVATING);
      break;
    case NM_DEVICE_STATE_ACTIVATED:
      setState(NM_ACTIVE_CONNECTION_STATE_ACTIVATED);
      break;
    default:
      setState(NM_ACTIVE_CONNECTION_STATE_DEACTIVATED);
      break;
  }
}