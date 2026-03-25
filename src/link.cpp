#include "link.h"

#include "netlink.h"

Link::Link(const int index, QObject *parent)
    : m_index{index},
      m_flags{0},
      m_mtu{0},
      m_master{0},
      m_carrier{false},
      m_hwAddress{0},
      m_permHwAddress{0},
      QObject(parent) {
}

int Link::index() const { return m_index; };

const QString &Link::name() const { return m_name; };
uint Link::flags() const { return m_flags; };
int Link::mtu() const { return m_mtu; }
int Link::master() const { return m_master; }
bool Link::carrier() const { return m_carrier; }
const char* Link::hwAddress() const { return m_hwAddress; }
const char* Link::permHwAddress() const { return m_permHwAddress; }
const QList<HostAddress>& Link::ipv4Addresses() const { return m_ipv4addresses; }
const QList<HostAddress6>& Link::ipv6Addresses() const { return m_ipv6addresses; }
const QList<Route>& Link::ipv4Routes() const { return m_ipv4routes; }
const QList<Route6>& Link::ipv6Routes() const { return m_ipv6routes; }

void Link::setName(const QString &name) { 
  m_name = name; 
}

void Link::setFlags(const uint flags) {
  if (m_flags == flags) return;
  m_flags = flags;
  emit flagsChanged(flags);
}

void Link::setMtu(const int mtu) { m_mtu = mtu; }
void Link::setMaster(const int master) { m_master = master; }

void Link::setCarrier(const bool carrier) {
  if (carrier == m_carrier) return;
  m_carrier = carrier;
  emit carrierChanged(carrier);
}

void Link::setHwAddress(const char *hwAddress) {
  for (int i = 0; i < 6 ; ++i) m_hwAddress[i] = hwAddress[i];
}

void Link::setPermHwAddress(const char *permHwAddress) {
  for (int i = 0; i < 6 ; ++i) m_permHwAddress[i] = permHwAddress[i];
}

void Link::addAddress(const HostAddress &address) {
  if (m_ipv4addresses.contains(address)) return;
  m_ipv4addresses.append(address);
  emit ipv4AddressesChanged(m_ipv4addresses);
}

void Link::addAddress(const HostAddress6 &address) {
  if (m_ipv6addresses.contains(address)) return;
  m_ipv6addresses.append(address);

  if (m_ipv6addresses.size() >= 2 && // TODO: properly put link-local addresses at the end. 
    m_ipv6addresses.front().address.isLinkLocal()) {
    m_ipv6addresses.swapItemsAt(0, m_ipv6addresses.size() - 1); // plasma-nm applet will not display ipv6 address if link-local at the front.
  }

  emit ipv6AddressesChanged(m_ipv6addresses);
}

void Link::delAddress(const HostAddress &address) { 
  if (m_ipv4addresses.removeOne(address)) return;
  emit ipv4AddressesChanged(m_ipv4addresses);
}

void Link::delAddress(const HostAddress6 &address) { 
  if (m_ipv6addresses.removeOne(address)) return;
  emit ipv6AddressesChanged(m_ipv6addresses);
}

void Link::addRoute(const Route &route) {
  if (m_ipv4routes.contains(route)) return;
  m_ipv4routes.append(route);
  emit ipv4RoutesChanged(m_ipv4routes);
}

void Link::addRoute(const Route6 &route) {
  if (m_ipv6routes.contains(route)) return;
  m_ipv6routes.append(route);
  emit ipv6RoutesChanged(m_ipv6routes);
}

void Link::delRoute(const Route &route) {
  if (!m_ipv4routes.removeOne(route)) return;
  emit ipv4RoutesChanged(m_ipv4routes);
}

void Link::delRoute(const Route6 &route) {
  if (!m_ipv6routes.removeOne(route)) return;
  emit ipv6RoutesChanged(m_ipv6routes);
}

rtnl_link_stats64 *Link::getStats() {
  return qobject_cast<Netlink *>(parent())->getStats(m_index);
}

void Link::setLinkUp(const bool up) {
  qobject_cast<Netlink *>(parent())->setLinkUp(m_index, up);
}