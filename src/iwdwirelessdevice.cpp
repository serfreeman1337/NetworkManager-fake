#include "iwdwirelessdevice.h"

#include <QDBusMessage>
#include <QDBusReply>
#include <QTimer>

#include <libnm/nm-dbus-interface.h>

#include "link.h"
#include "dbus.h"
#include "propertieschanged.h"
#include "activeconnection.h"
#include "iwdconnection.h"
#include "iwdaccesspoint.h"

IWDWirelessDevice::IWDWirelessDevice(const QString &path, Link *link)
    : m_path{path},
      m_updateSignalTimer{nullptr},
      m_bitRate{0},
      m_powered{false},
      m_scanning{false},
      m_lastScan{-1},
      m_connectedAccessPoint{nullptr},
      Device(NM_DEVICE_TYPE_WIFI, link) {
  const auto adaptorPath = m_path.section('/', 0, 4);
  QDBusConnection::systemBus().connect(QLatin1StringView("net.connman.iwd"), adaptorPath, QLatin1StringView("org.freedesktop.DBus.Properties"), QLatin1StringView("PropertiesChanged"), this, SLOT(dbusPropertiesChanged(QString, QVariantMap, QStringList)));
  QDBusConnection::systemBus().connect(QLatin1StringView("net.connman.iwd"), m_path, QLatin1StringView("org.freedesktop.DBus.Properties"), QLatin1StringView("PropertiesChanged"), this, SLOT(dbusPropertiesChanged(QString, QVariantMap, QStringList)));

  // Track only powered state of the adapter and not of the interface.
  auto message = QDBusMessage::createMethodCall(QLatin1StringView("net.connman.iwd"), adaptorPath, QLatin1StringView("org.freedesktop.DBus.Properties"), QLatin1StringView("Get"));
  message.setArguments({
    QLatin1StringView("net.connman.iwd.Adapter"),
    QLatin1StringView("Powered")
  });
  QDBusReply<QVariant> adapterReply = QDBusConnection::systemBus().call(message);
  if (adapterReply.isValid()) {
    m_powered = adapterReply.value().toBool();
    m_state = m_powered ? NM_DEVICE_STATE_DISCONNECTED : NM_DEVICE_STATE_UNAVAILABLE; 
  }

  message = QDBusMessage::createMethodCall(QLatin1StringView("net.connman.iwd"), m_path, QLatin1StringView("org.freedesktop.DBus.Properties"), QLatin1StringView("GetAll"));
  message.setArguments({ QLatin1StringView("net.connman.iwd.Station") });
  QDBusReply<QVariantMap> reply = QDBusConnection::systemBus().call(message);
  if (reply.isValid()) {
    propertiesChanged(reply.value(), {});
  }
}

QString IWDWirelessDevice::permHwAddress() const {
  return QByteArray(qobject_cast<Link *>(parent())->permHwAddress()).toHex(':');
}

uint IWDWirelessDevice::mode() const {
  return NM_802_11_MODE_INFRA;
}

uint IWDWirelessDevice::bitrate() const {
  return m_bitRate;
}

QList<QDBusObjectPath> IWDWirelessDevice::accessPointsList() const {
  QList<QDBusObjectPath> list;
  for (const auto &accessPoint : m_accessPoints) {
    list.emplace_back(accessPoint->objectName());
  }
  return list;
}

QDBusObjectPath IWDWirelessDevice::activeAccessPointPath() const {
  return QDBusObjectPath(m_connectedAccessPoint ? m_connectedAccessPoint->objectName() : QLatin1StringView("/"));
}

uint IWDWirelessDevice::wirelessCapabilities() const {
  return NM_WIFI_DEVICE_CAP_CIPHER_CCMP | NM_WIFI_DEVICE_CAP_RSN;
}

qint64 IWDWirelessDevice::lastScan() const {
  return m_lastScan;
}

const QMap<QDBusObjectPath, IWDAccessPoint *>& IWDWirelessDevice::accessPoints() const {
  return m_accessPoints;
}

IWDAccessPoint* IWDWirelessDevice::addAccessPoint(const QDBusObjectPath &path, const QVariantMap &properties) {
  auto *&accessPoint = m_accessPoints[path];
  if (accessPoint) return accessPoint;

  accessPoint = new IWDAccessPoint(path.path(), properties, this);
  
  if (!dbus.registerObject(accessPoint->objectName(), accessPoint, QDBusConnection::ExportScriptableContents)) {
    // Probably this AP is already registered with a different device.
    // Append device index to dbus path and try again.
    accessPoint->setObjectName(accessPoint->objectName() + "_" + QString::number(link()->index()));
    dbus.registerObject(accessPoint->objectName(), accessPoint, QDBusConnection::ExportScriptableContents);
  }
  new PropertiesChanged(accessPoint);

  if (m_connectedAccessPoint == nullptr && m_stationState == QLatin1StringView("connected") && path == m_connectedNetwork) {
    m_connectedAccessPoint = accessPoint;
  }

  emit accessPointsChanged();
  emit AccessPointAdded(QDBusObjectPath(accessPoint->objectName()));

  startUpdateNetworkSignals();

  return accessPoint;
}

void IWDWirelessDevice::removeAccessPoint(const QDBusObjectPath &path) {
  auto *accessPoint = m_accessPoints.take(path);
  if (!accessPoint) return;

  emit accessPointsChanged();
  emit AccessPointRemoved(QDBusObjectPath(accessPoint->objectName()));

  delete accessPoint;
}

void IWDWirelessDevice::addAvailableConnection(Connection *connection) {
  Device::addAvailableConnection(connection);

  if (!m_activeConnection && m_stationState == QLatin1StringView("connected") &&
    m_connectedAccessPoint && m_connectedAccessPoint->knownNetwork() == connection) {
    updateActiveConnection();
  }
}

void IWDWirelessDevice::removeAvailableConnection(Connection *connection) {
  Device::removeAvailableConnection(connection);

  if (m_activeConnection && m_activeConnection->connection() == connection) {
    ActiveConnection *activeConnection = m_activeConnection;
    activeConnection->setState(NM_ACTIVE_CONNECTION_STATE_DEACTIVATED);
    setActiveConnection(nullptr);
    delete activeConnection;
  }
}

void IWDWirelessDevice::activateConnection(Connection *connection, const QDBusMessage &request) {
  IWDAccessPoint *accessPoint = nullptr;
  for (auto *ap : m_accessPoints) {
    if (ap->knownNetwork() == connection) {
      accessPoint = ap;
      break;
    }
  }

  if (!accessPoint) {
    dbus.send(request.createErrorReply(QLatin1StringView("org.freedesktop.NetworkManager.Failed"), QLatin1StringView("No access point found")));
    return;
  }

  QDBusPendingCall reply = accessPoint->connect();
  QDBusPendingCallWatcher *watcher = new QDBusPendingCallWatcher(reply, this);

  request.setDelayedReply(true);
  connect(watcher, &QDBusPendingCallWatcher::finished, this, [request](QDBusPendingCallWatcher *call) {
    QDBusPendingReply<void> reply = *call;

    if (reply.isValid()) {
      dbus.send(request.createReply(QDBusObjectPath(QLatin1StringView("/"))));
    } else {
      dbus.send(request.createErrorReply(reply.error()));
    }

    delete call;
  });
}

void IWDWirelessDevice::disconnect(const QDBusMessage &request) {
  auto message = QDBusMessage::createMethodCall(QLatin1StringView("net.connman.iwd"), m_path, QLatin1StringView("net.connman.iwd.Station"), QLatin1StringView("Disconnect"));
  QDBusReply<void> reply = QDBusConnection::systemBus().call(message);

  if (!reply.isValid()) {
    dbus.send(request.createErrorReply(reply.error()));
  }
}

bool IWDWirelessDevice::powered() const {
  return m_powered;
}

void IWDWirelessDevice::setPowered(const bool powered) {
  if (powered == m_powered) return;

  const auto adaptorPath = m_path.section('/', 0, 4);

  auto message = QDBusMessage::createMethodCall(QLatin1StringView("net.connman.iwd"), adaptorPath, QLatin1StringView("org.freedesktop.DBus.Properties"), QLatin1StringView("Set"));
  message.setArguments({
    QLatin1StringView("net.connman.iwd.Adapter"),
    QLatin1StringView("Powered"),
    QVariant::fromValue(QDBusVariant(powered))
  });
  QDBusConnection::systemBus().send(message);
}

QList<QDBusObjectPath> IWDWirelessDevice::GetAllAccessPoints() {
  return accessPointsList();
}

void IWDWirelessDevice::RequestScan(const QVariantMap &options, const QDBusMessage &request) {
  auto message = QDBusMessage::createMethodCall(QLatin1StringView("net.connman.iwd"), m_path, QLatin1StringView("net.connman.iwd.Station"), QLatin1StringView("Scan"));
  QDBusReply<void> reply = QDBusConnection::systemBus().call(message);

  if (!reply.isValid()) {
    dbus.send(request.createErrorReply(reply.error()));
  }
}

void IWDWirelessDevice::dbusPropertiesChanged(const QString &interfaceName, const QVariantMap &properties, const QStringList &invalidatedProperties) {
  if (interfaceName != QLatin1StringView("net.connman.iwd.Station")) {
    if (interfaceName == QLatin1StringView("net.connman.iwd.Adapter")) {
      m_powered = properties[QLatin1StringView("Powered")].toBool();

      if (m_powered) {
        setState(NM_DEVICE_STATE_DISCONNECTED);
      } else {
        if (m_connectedAccessPoint) {
          m_connectedNetwork.setPath(QLatin1StringView("/"));
          m_connectedAccessPoint = nullptr;
          emit activeAccessPointChanged();
        }
        setState(NM_DEVICE_STATE_UNAVAILABLE);
      }

      emit poweredChanged(m_powered);
    }
    return;
  }

  propertiesChanged(properties, invalidatedProperties);
}

void IWDWirelessDevice::propertiesChanged(const QVariantMap &properties, const QStringList &invalidatedProperties) {
  bool stateUpdated = false;
  for (const auto &[k, v] : properties.asKeyValueRange()) {
    if (k == QLatin1StringView("Scanning")) {
      const bool was_scanning = m_scanning;
      m_scanning = v.toBool();
      if (was_scanning && !m_scanning) {
        updateNetworkSignals();
        if (m_updateSignalTimer) m_updateSignalTimer->stop();

        timespec tp;
        clock_gettime(CLOCK_BOOTTIME, &tp);
        m_lastScan = tp.tv_sec * 1000 + (tp.tv_nsec / 1000000);
        emit lastScanChanged();
      }
    } else if (k == QLatin1StringView("State")) { 
      m_stationState = v.toString();
      if (m_stationState == QLatin1StringView("connecting")) {
        setState(NM_DEVICE_STATE_CONFIG);
      } else if (m_stationState == QLatin1StringView("connected")) {
        setState(NM_DEVICE_STATE_IP_CONFIG);
        updateIpState();

        if (m_connectedAccessPoint && m_connectedAccessPoint->knownNetwork()) {
          m_connectedAccessPoint->knownNetwork()->updateLastConnectedTime();
        }
      } else if (m_stationState == QLatin1StringView("disconnecting")) {
        setState(NM_DEVICE_STATE_DEACTIVATING);
      } else if (m_stationState == QLatin1StringView("disconnected")) {
        setState(NM_DEVICE_STATE_DISCONNECTED);
      }
      stateUpdated = true;
    } else if (k == QLatin1StringView("ConnectedNetwork")) {
      m_connectedNetwork = v.value<QDBusObjectPath>();
      m_connectedAccessPoint = m_accessPoints.value(m_connectedNetwork);
      emit activeAccessPointChanged();
    }
  }

  if (stateUpdated) {
    updateActiveConnection();
  }

  if (invalidatedProperties.contains(QLatin1StringView("ConnectedNetwork"))) {
    m_connectedNetwork.setPath(QLatin1StringView("/"));
    m_connectedAccessPoint = nullptr;
    emit activeAccessPointChanged();
  }
}

void IWDWirelessDevice::updateNetworkSignals() {
  auto message = QDBusMessage::createMethodCall(QLatin1StringView("net.connman.iwd"), m_path, QLatin1StringView("net.connman.iwd.Station"), QLatin1StringView("GetOrderedNetworks"));
  QDBusReply<QList<std::tuple<QDBusObjectPath, qint16>>> reply = QDBusConnection::systemBus().call(message);

  if (!reply.isValid()) return;

  for (const auto &orderedNetwork : reply.value()) {
    auto *accessPoint = m_accessPoints.value(std::get<0>(orderedNetwork));
    if (accessPoint) {
      accessPoint->setSignalStrength(std::get<1>(orderedNetwork));
    }
  }
}

void IWDWirelessDevice::updateActiveConnection() {
  if (m_stationState == QLatin1StringView("connected") || m_stationState == QLatin1StringView("connecting")) {
    if (m_stationState == QLatin1StringView("connected")) {
      updateStationDiagnostic();
    }

    if (m_activeConnection) return;

    if (m_connectedAccessPoint && m_connectedAccessPoint->knownNetwork()) {
      IWDConnection *connection = m_connectedAccessPoint->knownNetwork();
      ActiveConnection *activeConnection = new ActiveConnection(this, connection);
      activeConnection->setSpecificObject(QDBusObjectPath(m_connectedAccessPoint->objectName()));

      dbus.registerObject(activeConnection->objectName(), activeConnection, QDBusConnection::ExportScriptableContents);
      new PropertiesChanged(activeConnection);

      setActiveConnection(activeConnection);
    }
  } else {
    if (m_activeConnection &&
      m_connectedAccessPoint && m_connectedAccessPoint->knownNetwork() &&
      m_activeConnection->connection() == m_connectedAccessPoint->knownNetwork()) {
      ActiveConnection *activeConnection = m_activeConnection;
      setActiveConnection(nullptr);
      delete activeConnection;
    }
  }
}

void IWDWirelessDevice::updateStationDiagnostic() {
  if (!m_connectedAccessPoint) return;
  
  auto message = QDBusMessage::createMethodCall(QLatin1StringView("net.connman.iwd"), m_path, QLatin1StringView("net.connman.iwd.StationDiagnostic"), QLatin1StringView("GetDiagnostics"));
  QDBusReply<QVariantMap> reply = QDBusConnection::systemBus().call(message);
  if (!reply.isValid()) {
    return;
  }
  
  QVariantMap diagnostic = reply.value();
  m_connectedAccessPoint->setHwAddress(diagnostic[QLatin1StringView("ConnectedBss")].toString());
  m_connectedAccessPoint->setFrequency(diagnostic[QLatin1StringView("Frequency")].toUInt());
  if (diagnostic[QLatin1StringView("Security")].toString().startsWith(QLatin1StringView("WPA3"))) {
    if (m_connectedAccessPoint && m_connectedAccessPoint->knownNetwork()) {
      m_connectedAccessPoint->knownNetwork()->setKeyMgmt(QLatin1StringView("sae"));
    }
  }

  uint bitRate = diagnostic[QLatin1StringView("TxBitrate")].toUInt() * 100;
  if (m_bitRate != bitRate) {
    m_bitRate = bitRate;
    emit bitrateChanged();
  }
}

void IWDWirelessDevice::startUpdateNetworkSignals() {
  if (!m_updateSignalTimer) {
    m_updateSignalTimer = new QTimer(this);
    m_updateSignalTimer->setInterval(100);
    m_updateSignalTimer->setSingleShot(true);
    connect(m_updateSignalTimer, &QTimer::timeout, this, &IWDWirelessDevice::updateNetworkSignals);
    return;
  }

  m_updateSignalTimer->start();
}