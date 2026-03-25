#include "netlink.h"

#include <QDebug>
#include <QSocketNotifier>

#include <unistd.h>
#include <sys/socket.h>
#include <net/if.h>
#include <netinet/in.h>
#include <linux/rtnetlink.h>

#include "link.h"

Netlink::Netlink(QObject *parent)
    : m_sock{-1},
      m_ret{0},
      QObject(parent) {
}

Netlink::~Netlink() {
  if (m_sock != -1) close(m_sock);
}

bool Netlink::init() {
  m_sock = socket(AF_NETLINK, SOCK_DGRAM, NETLINK_ROUTE);
  if (m_sock < 0) {
    qCritical("Unable to open netlink socket: %s", strerror(errno));
    return false;
  }

  sockaddr_nl sa{
    .nl_family = AF_NETLINK,
    .nl_groups = RTMGRP_LINK | RTMGRP_IPV4_IFADDR | RTMGRP_IPV6_IFADDR | RTMGRP_IPV4_ROUTE | RTMGRP_IPV6_ROUTE
  };

  if (bind(m_sock, reinterpret_cast<sockaddr *>(&sa), sizeof(sa)) < 0) {
    qCritical("Unable to bind netlink socket: %s", strerror(errno));
    return false;
  }

  QSocketNotifier *socketNotifier = new QSocketNotifier(m_sock, QSocketNotifier::Read, this);
  connect(socketNotifier, &QSocketNotifier::activated, this, &Netlink::onNetlinkRecv);

  getAll();

  return true;
}

void Netlink::getAll() {
  // First get links.
  struct GetLinkReq {
    nlmsghdr nlh;
    ifinfomsg ifi;
  };

  auto *linkReq = reinterpret_cast<GetLinkReq *>(m_buf);
  *linkReq = {
    .nlh = {
      .nlmsg_len = sizeof(GetLinkReq),
      .nlmsg_type = RTM_GETLINK,
      .nlmsg_flags = NLM_F_REQUEST | NLM_F_DUMP,
    }
  };

  m_ret = send(m_sock, linkReq, linkReq->nlh.nlmsg_len, 0);
  if (m_ret < 0) {
    qCritical("Unable to send netlink message: %s", strerror(errno));
    return;
  }

  auto recvAll = [this]() {
    for (;;) {
      m_ret = recv(m_sock, m_buf, sizeof(m_buf), 0);
      if (m_ret < 0) {
        qCritical("Netlink recv error: %s", strerror(errno));
        break;
      }
  
      auto *nlh = reinterpret_cast<nlmsghdr *>(m_buf);
      if (!NLMSG_OK(nlh, m_ret)) break;
  
      if (nlh->nlmsg_type == NLMSG_ERROR) {
        if (reinterpret_cast<nlmsgerr *>(NLMSG_DATA(nlh))->error) {
          qCritical("Netlink error: %s", strerror(-reinterpret_cast<nlmsgerr *>(NLMSG_DATA(nlh))->error));
        }
        break;
      } else if (nlh->nlmsg_type == NLMSG_DONE) {
        break;
      }
  
      handleNetlink();
    }
  };

  recvAll();

  struct GetAddrReq {
    nlmsghdr nlh;
    ifaddrmsg ifa;
  };

  auto *addrReq = reinterpret_cast<GetAddrReq *>(m_buf);
  *addrReq = {
    .nlh = {
      .nlmsg_len = sizeof(GetAddrReq),
      .nlmsg_type = RTM_GETADDR,
      .nlmsg_flags = NLM_F_REQUEST | NLM_F_DUMP
    }
  };

  m_ret = send(m_sock, addrReq, addrReq->nlh.nlmsg_len, 0);
  if (m_ret < 0) {
    qCritical("Unable to send netlink message: %s", strerror(errno));
    return;
  }

  recvAll();

  // Then routes.
  struct GetRouteReq {
    nlmsghdr nlh;
    rtmsg ifa;
  };

  auto *routeReq = reinterpret_cast<GetRouteReq *>(m_buf);
  *routeReq = {
    .nlh = {
      .nlmsg_len = sizeof(GetRouteReq),
      .nlmsg_type = RTM_GETROUTE,
      .nlmsg_flags = NLM_F_REQUEST | NLM_F_DUMP
    }
  };

  m_ret = send(m_sock, routeReq, routeReq->nlh.nlmsg_len, 0);
  if (m_ret < 0) {
    qCritical("Unable to send netlink message: %s", strerror(errno));
    return;
  }

  recvAll();
}

rtnl_link_stats64 *Netlink::getStats(const int ifindex) {
  struct GetStatsReq {
    nlmsghdr nlh;
    if_stats_msg ifsm;
  };

  auto *req = reinterpret_cast<GetStatsReq *>(m_buf);
  *req = {
    .nlh = {
      .nlmsg_len = sizeof(GetStatsReq),
      .nlmsg_type = RTM_GETSTATS,
      .nlmsg_flags = NLM_F_REQUEST
    },
    .ifsm = {
      .ifindex = static_cast<quint32>(ifindex),
      .filter_mask = IFLA_STATS_FILTER_BIT(IFLA_STATS_LINK_64)
    }
  };

  m_ret = send(m_sock, req, req->nlh.nlmsg_len, 0);
  if (m_ret < 0) {
    qCritical("Unable to send netlink message: %s", strerror(errno));
    return nullptr;
  }

  for (;;) {
    m_ret = recv(m_sock, m_buf, sizeof(m_buf), 0);
    if (m_ret < 0) {
      qCritical("Netlink recv error: %s", strerror(errno));
      return nullptr;
    }

    auto *nlh = reinterpret_cast<nlmsghdr *>(m_buf);
    if (!NLMSG_OK(nlh, m_ret)) break;

    if (nlh->nlmsg_type != RTM_NEWSTATS) { // Received netlink event or error.
      if (nlh->nlmsg_type == NLMSG_ERROR) {
        break;
      }

      handleNetlink();
      continue;
    }

    return reinterpret_cast<rtnl_link_stats64 *>(reinterpret_cast<char *>(NLMSG_DATA(nlh)) + sizeof(if_stats_msg) + sizeof(nlattr));
  }

  return nullptr;
}

void Netlink::setLinkUp(const int ifindex, const bool up) {
  struct LinkReq {
    nlmsghdr nlh;
    ifinfomsg ifi;
  };

  auto *req =reinterpret_cast<LinkReq *>(m_buf);;
  *req = {
    .nlh = {
      .nlmsg_len = sizeof(LinkReq),
      .nlmsg_type = RTM_NEWLINK,
      .nlmsg_flags = NLM_F_REQUEST,
    },
    .ifi = {
      .ifi_index = ifindex,
      .ifi_flags = static_cast<unsigned int>(up ? IFF_UP : 0),
      .ifi_change = IFF_UP
    }
  };

  m_ret = send(m_sock, req, req->nlh.nlmsg_len, 0);
  if (m_ret < 0) {
    qCritical("Unable to send netlink message: %s", strerror(errno));
  }
}

void Netlink::onNetlinkRecv() {
  m_ret = recv(m_sock, m_buf, sizeof(m_buf), 0);
  if (m_ret < 0) {
    qCritical("Netlink recv error: %s", strerror(errno));
    return;
  }
  handleNetlink();
}

void Netlink::handleNetlink() {
  for (auto *nlh = reinterpret_cast<nlmsghdr *>(m_buf); NLMSG_OK(nlh, m_ret); nlh = NLMSG_NEXT(nlh, m_ret)) {
    // qDebug("nlmsg_type=%u nlmsg_len=%u nlmsg_flags=%u nlmsg_seq=%u nlmsg_pid=%u", nlh->nlmsg_type, nlh->nlmsg_len, nlh->nlmsg_flags, nlh->nlmsg_seq, nlh->nlmsg_pid);

    switch (nlh->nlmsg_type) {
      case RTM_NEWLINK:
      case RTM_DELLINK: handleNetlinkLink(nlh);
        break;
      case RTM_NEWADDR: 
      case RTM_DELADDR: handleNetlinkAddr(nlh);
        break;
      case RTM_NEWROUTE:
      case RTM_DELROUTE: handleNetlinkRoute(nlh);
        break;
    }
  }
}

void Netlink::handleNetlinkLink(nlmsghdr *nlh) {
  auto *ifi = reinterpret_cast<ifinfomsg *>(NLMSG_DATA(nlh));
  int rta_len = IFLA_PAYLOAD(nlh);

  // qDebug("ifi_family=%d ifi_type=%d ifi_index=%d ifi_flags=%d ifi_change=%d",
  //   ifi->ifi_family,
  //   ifi->ifi_type,
  //   ifi->ifi_index,
  //   ifi->ifi_flags,
  //   ifi->ifi_change
  // );

  if (nlh->nlmsg_type == RTM_DELLINK) {
    auto *link = m_links.take(ifi->ifi_index);
    if (!link) return;
    delete link;
    return;
  }

  auto *&link = m_links[ifi->ifi_index];
  bool new_link = false;
  if (!link) {
    link = new Link(ifi->ifi_index, this);
    new_link = true;
  }

  link->setFlags(ifi->ifi_flags);

  for (auto *rta = IFLA_RTA(ifi); RTA_OK(rta, rta_len); rta = RTA_NEXT(rta, rta_len)) {
    // qDebug("rta_len=%d rta_type=%d", rta->rta_len, rta->rta_type);

    switch (rta->rta_type) {
      case IFLA_ADDRESS: // HwAddress
        // qDebug() << "IFLA_ADDRESS:" << QByteArray(reinterpret_cast<char *>(RTA_DATA(rta)), RTA_PAYLOAD(rta)).toHex(' ');
        if (RTA_PAYLOAD(rta) == 6) link->setHwAddress(reinterpret_cast<char *>(RTA_DATA(rta)));
        break;
      case IFLA_IFNAME: // If name
        // qDebug() << "IFLA_IFNAME:" << QString(QByteArray(reinterpret_cast<char *>(RTA_DATA(rta)), RTA_PAYLOAD(rta)));
        link->setName(QByteArray(reinterpret_cast<char *>(RTA_DATA(rta)), RTA_PAYLOAD(rta) - 1));
        link->setObjectName(link->name());
        break;
      case IFLA_MTU:
        // qDebug() << "IFLA_MTU:" << *reinterpret_cast<uint32_t *>(RTA_DATA(rta));
        link->setMtu(*reinterpret_cast<quint32 *>(RTA_DATA(rta)));
        break;
      case IFLA_MASTER:
        link->setMaster(*reinterpret_cast<quint32 *>(RTA_DATA(rta)));
        break;
      // case IFLA_OPERSTATE:
      //   qDebug() << "IFLA_OPERSTATE:" << *reinterpret_cast<quint8 *>(RTA_DATA(rta));
      //   break;
      // case IFLA_LINKINFO:
      //   qDebug() << "IFLA_LINKINFO?";
      //   break;
      case IFLA_CARRIER:
        // qDebug() << "IFLA_CARRIER:" << *reinterpret_cast<quint8 *>(RTA_DATA(rta));
        link->setCarrier(*reinterpret_cast<quint8 *>(RTA_DATA(rta)));
        break;
      // case IFLA_IFALIAS:
      //   qDebug() << "IFLA_IFALIAS:" << QString(QByteArray(reinterpret_cast<char *>(RTA_DATA(rta)), RTA_PAYLOAD(rta)));
      //   break;
      // case IFLA_ALT_IFNAME:
      //   qDebug() << "IFLA_ALT_IFNAME:" << QString(QByteArray(reinterpret_cast<char *>(RTA_DATA(rta)), RTA_PAYLOAD(rta)));
      //   break;
      // case IFLA_PARENT_DEV_NAME:
      //   qDebug() << "IFLA_PARENT_DEV_NAME:" << QString(QByteArray(reinterpret_cast<char *>(RTA_DATA(rta)), RTA_PAYLOAD(rta)));
      //   break;
      // case IFLA_PARENT_DEV_BUS_NAME:
      //   qDebug() << "IFLA_PARENT_DEV_BUS_NAME:" << QString(QByteArray(reinterpret_cast<char *>(RTA_DATA(rta)), RTA_PAYLOAD(rta)));
      //   break;
      case IFLA_PERM_ADDRESS:
        // qDebug() << "IFLA_PERM_ADDRESS:" << QByteArray(reinterpret_cast<char *>(RTA_DATA(rta)), RTA_PAYLOAD(rta)).toHex(' ');
        if (RTA_PAYLOAD(rta) == 6) link->setPermHwAddress(reinterpret_cast<char *>(RTA_DATA(rta)));
        break;
    }
  }

  if (new_link) {
    emit linkAdded(link);
  }
}

void Netlink::handleNetlinkAddr(nlmsghdr *nlh) {
  auto *ifa = reinterpret_cast<ifaddrmsg *>(NLMSG_DATA(nlh));
  int rta_len = IFLA_PAYLOAD(nlh);

  auto *link = m_links.value(ifa->ifa_index);
  if (!link) return;

  void *ifa_address = nullptr;
  for (auto *rta = IFA_RTA(ifa); RTA_OK(rta, rta_len); rta = RTA_NEXT(rta, rta_len)) {
    if (rta->rta_type == IFA_ADDRESS) {
      ifa_address = RTA_DATA(rta);
      break;
    }
  }

  if (!ifa_address) return;

  if (ifa->ifa_family == AF_INET) {
    HostAddress address{ *reinterpret_cast<in_addr *>(ifa_address), ifa->ifa_prefixlen };
    if (nlh->nlmsg_type == RTM_NEWADDR) {
      link->addAddress(address);
    } else {
      link->delAddress(address);
    }
  } else if (ifa->ifa_family == AF_INET6) {
    HostAddress6 address{ *reinterpret_cast<in6_addr *>(ifa_address), ifa->ifa_prefixlen };
    if (nlh->nlmsg_type == RTM_NEWADDR) {
      link->addAddress(address);
    } else {
      link->delAddress(address);
    }
  }
}

void Netlink::handleNetlinkRoute(nlmsghdr *nlh) {
  auto *rtm = reinterpret_cast<rtmsg *>(NLMSG_DATA(nlh));
  int rta_len = RTM_PAYLOAD(nlh);

  if (rtm->rtm_type != RTN_UNICAST) return;

  int rta_oif = 0;
  void *rta_dst = nullptr;
  void *rta_gateway = nullptr;
  int rta_priority = 0;
  for (auto *rta = RTM_RTA(rtm); RTA_OK(rta, rta_len); rta = RTA_NEXT(rta, rta_len)) {
    switch (rta->rta_type) {
      case RTA_DST:
        rta_dst = RTA_DATA(rta);
        break;
      case RTA_OIF:
        rta_oif = *reinterpret_cast<int *>(RTA_DATA(rta));
        break;
      case RTA_GATEWAY:
        rta_gateway = RTA_DATA(rta);
        break;
      case RTA_PRIORITY:
        rta_priority = *reinterpret_cast<int *>(RTA_DATA(rta));
        break;
    }
  }

  if (rta_oif == 0) return;

  auto *link = m_links.value(rta_oif);
  if (!link) return;

  if (rtm->rtm_family == AF_INET) {
    Route route{
      rta_dst ? *reinterpret_cast<in_addr *>(rta_dst) : in_addr{},
      rtm->rtm_dst_len,
      rta_gateway ? *reinterpret_cast<in_addr *>(rta_gateway) : in_addr{},
      rta_priority
    };

    if (nlh->nlmsg_type == RTM_NEWROUTE) {
      link->addRoute(route);
    } else {
      link->delRoute(route);
    }
  } else if (rtm->rtm_family == AF_INET6) {
    Route6 route{
      rta_dst ? *reinterpret_cast<in6_addr *>(rta_dst) : in6_addr{},
      rtm->rtm_dst_len,
      rta_gateway ? *reinterpret_cast<in6_addr *>(rta_gateway) : in6_addr{},
      rta_priority
    };

    if (nlh->nlmsg_type == RTM_NEWROUTE) {
      link->addRoute(route);
    } else {
      link->delRoute(route);
    }
  }
}