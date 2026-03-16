#include "iwdaccesspoint.h"

#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusReply>

#include <libnm/nm-dbus-interface.h>

#include "iwdconnection.h"
#include "iwdwirelessdevice.h"

IWDAccessPoint::IWDAccessPoint(const QString &path, const QVariantMap &properties, IWDWirelessDevice *device)
  : m_path{path},
    m_rsnFlags{0},
    m_frequency{0},
    m_maxBitrate{0},
    m_lastSeen{-1},
    m_knownNetwork{nullptr},
    m_signalStrength{-7500}, // 50% strength.
    QObject(device) {
  setObjectName(QLatin1StringView("/org/freedesktop/NetworkManager/AccessPoint/") + path.section('/', -1));
  propertiesChanged(properties);
}

IWDAccessPoint::~IWDAccessPoint() {
  if (m_knownNetwork) device()->removeAvailableConnection(m_knownNetwork);
}

uint IWDAccessPoint::flags() const {
  return NM_802_11_AP_FLAGS_NONE;
}

uint IWDAccessPoint::wpaFlags() const {
  return NM_802_11_AP_SEC_NONE;
}

uint IWDAccessPoint::rsnFlags() const {
  uint flags = NM_802_11_AP_SEC_NONE;

  if (m_type == QLatin1StringView("psk")) {
    flags = NM_802_11_AP_SEC_KEY_MGMT_PSK;
  } else if (m_type == QLatin1StringView("8021x")) {
    flags = NM_802_11_AP_SEC_KEY_MGMT_802_1X;
  } else {
    return flags;
  }

  flags |= NM_802_11_AP_SEC_PAIR_CCMP | NM_802_11_AP_SEC_GROUP_CCMP;
  return flags;
}

QByteArray IWDAccessPoint::ssid() const {
  return m_name.toUtf8();
}

uint IWDAccessPoint::frequency() const {
  return m_frequency;
}

QString IWDAccessPoint::hwAddress() const {
  return m_address;
}

uint IWDAccessPoint::mode() const {
  return NM_802_11_MODE_INFRA;
}

uint IWDAccessPoint::maxBitrate() const {
  return 0;
}

uint IWDAccessPoint::bandwidth() const {
  return 0;
}

quint8 IWDAccessPoint::strength() const {
  return (m_signalStrength / 100 >= -50) ? 100 : (2 * (100 + m_signalStrength / 100));
}

int IWDAccessPoint::lastSeen() const {
  return m_lastSeen;
}

void IWDAccessPoint::setFrequency(const uint frequency) {
  if (m_frequency == frequency) return;
  m_frequency = frequency;
  emit frequencyChanged();
}

void IWDAccessPoint::setHwAddress(const QString &hwAddress) {
  if (m_address == hwAddress) return;
  m_address = hwAddress;
  emit hwAddressChanged();
}

void IWDAccessPoint::setLastSeen(const int lastSeen) {
  if (m_lastSeen == lastSeen) return;
  m_lastSeen = lastSeen;
  emit lastSeenChanged();
}

IWDWirelessDevice* IWDAccessPoint::device() const {
  return qobject_cast<IWDWirelessDevice *>(parent());
}

IWDConnection *IWDAccessPoint::knownNetwork() const {
  return m_knownNetwork;
}

QString IWDAccessPoint::iwdPath() const {
  return m_path;
}

void IWDAccessPoint::setKnownNetwork(IWDConnection *connection) {
  if (m_knownNetwork) device()->removeAvailableConnection(m_knownNetwork);
  m_knownNetwork = connection;
  if (m_knownNetwork) device()->addAvailableConnection(m_knownNetwork);
}

void IWDAccessPoint::setSignalStrength(const qint16 signalStrength) {
  if (signalStrength == m_signalStrength) return;
  m_signalStrength = signalStrength;
  emit strengthChanged();
}

QDBusPendingReply<void> IWDAccessPoint::connect() const {
  auto message = QDBusMessage::createMethodCall(QLatin1StringView("net.connman.iwd"), m_path, QLatin1StringView("net.connman.iwd.Network"), QLatin1StringView("Connect"));
  return QDBusConnection::systemBus().asyncCall(message);
}

void IWDAccessPoint::propertiesChanged(const QVariantMap &properties) {
  for (const auto &[k, v] : properties.asKeyValueRange()) {
    if (k == QLatin1StringView("Name")) {
      m_name = v.toString();
    } else if (k == QLatin1StringView("Connected")) {
      m_connected = v.toBool();
    } else if (k == QLatin1StringView("Type")) {
      m_type = v.toString();
    } else if (k == QLatin1StringView("ExtendedServiceSet")) {
      auto serviceSetList = qdbus_cast<QList<QDBusObjectPath>>(v);
      if (!serviceSetList.empty()) {
        const QString maybeAddr = serviceSetList.first().path().section('/', -1);
        if (maybeAddr.size() == 12) { // This IWD path looks like it might be BSSID.
          m_address.clear();
          m_address.append(maybeAddr[0]);
          m_address.append(maybeAddr[1]);
          m_address.append(':');
          m_address.append(maybeAddr[2]);
          m_address.append(maybeAddr[3]);
          m_address.append(':');
          m_address.append(maybeAddr[4]);
          m_address.append(maybeAddr[5]);
          m_address.append(':');
          m_address.append(maybeAddr[6]);
          m_address.append(maybeAddr[7]);
          m_address.append(':');
          m_address.append(maybeAddr[8]);
          m_address.append(maybeAddr[9]);
          m_address.append(':');
          m_address.append(maybeAddr[10]);
          m_address.append(maybeAddr[11]);
        } else {
          m_address = QLatin1StringView("00:00:00:00:00:00");
        }
      }
    }
  }
}