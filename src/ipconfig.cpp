#include "ipconfig.h"

#include "link.h"
#include "device.h"

template <typename T>
QList<QVariantMap> addressData(const QList<T> &addresses) {
  QList<QVariantMap> addressData;

  for (const auto &address : addresses) {
    addressData.emplaceBack<QVariantMap>({
      { "address", address.address.toString() },
      { "prefix", static_cast<uint>(address.prefixLen) }
    });
  }

  return addressData;
};

template <typename T>
QString gateway(const QList<T> &routes) {
  QString gateway;

  for (const auto &route : routes) {
    if (route.gateway && route.dest.prefixLen == 0) {
      gateway = route.gateway.toString();
    }
  }

  return gateway;
};

template <typename T>
QList<QVariantMap> routeData(const QList<T> &routes) {
  QList<QVariantMap> routeData;

  for (const auto &route : routes) {
    auto &r = routeData.emplace_back<QVariantMap>({
      { "dest", route.dest.address.toString() },
      { "prefix", static_cast<uint>(route.dest.prefixLen) }
    });

    if (route.gateway) {
      r["next-hop"] = route.gateway.toString();
    }
  }

  return routeData;
};

IP4Config::IP4Config(Device *device) : QObject(device) {
  setObjectName(QLatin1StringView("/org/freedesktop/NetworkManager/IP4Config/") + QString::number(device->link()->index()));
  connect(device->link(), &Link::ipv4AddressesChanged, this, &IP4Config::addressDataChanged);
  connect(device->link(), &Link::ipv4RoutesChanged, this, &IP4Config::routeDataChanged);
};

QList<QVariantMap> IP4Config::addressData() const { return ::addressData(device()->link()->ipv4Addresses()); };
QString IP4Config::gateway() const { return ::gateway(device()->link()->ipv4Routes()); }
QList<QVariantMap> IP4Config::routeData() const { return ::routeData(device()->link()->ipv4Routes()); }
QList<uint> IP4Config::nameservers() const { return m_nameservers; };
QStringList IP4Config::domains() const { return {}; };
QStringList IP4Config::searches() const { return {}; };
QStringList IP4Config::dnsOptions() const { return {}; };
int IP4Config::dnsPriority() const { return 0; };
QStringList IP4Config::winsServerData() const { return {}; };

void IP4Config::setNameservers(const QList<uint> &nameservers) {
  m_nameservers = nameservers;
  emit nameserversChanged();
}

Device* IP4Config::device() const { return qobject_cast<Device *>(parent()); }

IP6Config::IP6Config(Device *device) : QObject(device) {
  setObjectName(QLatin1StringView("/org/freedesktop/NetworkManager/IP6Config/") + QString::number(device->link()->index()));
  connect(device->link(), &Link::ipv6AddressesChanged, this, &IP6Config::addressDataChanged);
  connect(device->link(), &Link::ipv6RoutesChanged, this, &IP6Config::routeDataChanged);
};

QList<QVariantMap> IP6Config::addressData() const { return ::addressData(device()->link()->ipv6Addresses()); };
QString IP6Config::gateway() const { return ::gateway(device()->link()->ipv6Routes()); }
QList<QVariantMap> IP6Config::routeData() const { return ::routeData(device()->link()->ipv6Routes()); }
QByteArrayList IP6Config::nameservers() const { return m_nameservers; };
QStringList IP6Config::domains() const { return {}; };
QStringList IP6Config::searches() const { return {}; };
QStringList IP6Config::dnsOptions() const { return {}; };
int IP6Config::dnsPriority() const { return 0; };

void IP6Config::setNameservers(const QByteArrayList &nameservers) {
  m_nameservers = nameservers;
  emit nameserversChanged();
}

Device* IP6Config::device() const { return qobject_cast<Device *>(parent()); }
