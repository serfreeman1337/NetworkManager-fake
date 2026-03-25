#ifndef LINK_H
#define LINK_H

#include <QObject>

#include <arpa/inet.h>
#include <netinet/in.h>

// Should have linked QtNetwork and used QHostAddress instead... 
struct Address {
  in_addr address;

  bool operator==(const Address &other) const {
    return address.s_addr == other.address.s_addr;
  }

  operator bool() const {
    return address.s_addr;
  }

  QString toString() const {
    char str[INET_ADDRSTRLEN];
    inet_ntop(AF_INET, this, str, sizeof(str));
    return QLatin1StringView{str};
  }

  bool isLinkLocal() const {
    return (address.s_addr & 0xffff) == 0xfea9; // 169.254.0.0
  }
};

struct Address6 {
  in6_addr address;

  bool operator==(const Address6 &other) const {
    return address.s6_addr32[0] == other.address.s6_addr32[0] &&
      address.s6_addr32[1] == other.address.s6_addr32[1] &&
      address.s6_addr32[2] == other.address.s6_addr32[2] &&
      address.s6_addr32[3] == other.address.s6_addr32[3];
  }

  operator bool() const {
    return address.s6_addr32[0] || address.s6_addr32[1] || address.s6_addr32[2] || address.s6_addr32[3];
  }

  QString toString() const {
    char str[INET6_ADDRSTRLEN];
    inet_ntop(AF_INET6, this, str, sizeof(str));
    return QLatin1StringView{str};
  }

  bool isLinkLocal() const {
    return address.s6_addr16[0] == 0x80fe; // fe80::
  }
};

struct HostAddress {
  Address address;
  quint8 prefixLen;
  bool operator==(const HostAddress &other) const { return address == other.address && prefixLen == other.prefixLen; }
};

struct HostAddress6 {
  Address6 address;
  quint8 prefixLen;
  bool operator==(const HostAddress6 &other) const { return address == other.address && prefixLen == other.prefixLen; }
};

struct Route {
  HostAddress dest;
  Address gateway;
  int priority;

  bool operator==(const Route &other) const {
    return dest == other.dest && gateway == other.gateway && priority == other.priority;
  }
};

struct Route6 {
  HostAddress6 dest;
  Address6 gateway;
  int priority;

  bool operator==(const Route6 &other) const {
    return dest == other.dest && gateway == other.gateway && priority == other.priority;
  }
};

class rtnl_link_stats64;

class Link : public QObject {
  Q_OBJECT

 public:
  Link(const int index, QObject *parent);

  int index() const;
  
  const QString &name() const;
  uint flags() const;
  int mtu() const;
  int master() const;
  bool carrier() const;
  const char* hwAddress() const;
  const char* permHwAddress() const;
  const QList<HostAddress> &ipv4Addresses() const;
  const QList<HostAddress6> &ipv6Addresses() const;
  const QList<Route> &ipv4Routes() const;
  const QList<Route6> &ipv6Routes() const;
  
  void setFlags(const uint flags);
  void setName(const QString &name);
  void setMtu(const int mtu);
  void setMaster(const int master);
  void setCarrier(const bool carrier);
  void setHwAddress(const char hwAddress[6]);
  void setPermHwAddress(const char permHwAddress[6]);
  void addAddress(const HostAddress &address);
  void addAddress(const HostAddress6 &address);
  void delAddress(const HostAddress &address);
  void delAddress(const HostAddress6 &address);
  void addRoute(const Route &route);
  void addRoute(const Route6 &route);
  void delRoute(const Route &route);
  void delRoute(const Route6 &route);

  rtnl_link_stats64 *getStats();
  void setLinkUp(const bool up);

 signals:
  void flagsChanged(const uint flags);
  void carrierChanged(const bool carrier);
  void ipv4AddressesChanged(const QList<HostAddress>& ipv4addresses);
  void ipv6AddressesChanged(const QList<HostAddress6>& ipv6addresses);
  void ipv4RoutesChanged(const QList<Route>& ipv4routes);
  void ipv6RoutesChanged(const QList<Route6>& ipv6routes);
  
 private:
  const int m_index;
  uint m_flags;
  QString m_name;
  int m_mtu;
  int m_master;
  bool m_carrier;
  char m_hwAddress[6];
  char m_permHwAddress[6];
  QList<HostAddress> m_ipv4addresses;
  QList<HostAddress6> m_ipv6addresses;
  QList<Route> m_ipv4routes;
  QList<Route6> m_ipv6routes;
};

#endif
