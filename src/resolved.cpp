#include "resolved.h"

#include <QByteArray>
#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusReply>

#include "link.h"

Resolved::Resolved(QObject *parent) : QObject(parent) {
}

void Resolved::init() {
  QDBusConnection::systemBus().connect(
    QLatin1StringView("org.freedesktop.resolve1"),
    QLatin1StringView("/org/freedesktop/resolve1"),
    QLatin1StringView("org.freedesktop.DBus.Properties"),
    QLatin1StringView("PropertiesChanged"),
    this,
    SLOT(dbusPropertiesChanged(QString, QVariantMap, QStringList))
  );

  auto message = QDBusMessage::createMethodCall(
    QLatin1StringView("org.freedesktop.resolve1"),
    QLatin1StringView("/org/freedesktop/resolve1"),
    QLatin1StringView("org.freedesktop.DBus.Properties"),
    QLatin1StringView("Get")
  );
  message.setArguments({ QLatin1StringView("org.freedesktop.resolve1.Manager"), QLatin1StringView("DNS") });
  QDBusReply<QVariant> reply = QDBusConnection::systemBus().call(message);

  if (reply.isValid()) {
    dnsChanged(qdbus_cast<QList<std::tuple<int, int, QByteArray>>>(reply.value()));
  }
}

void Resolved::dbusPropertiesChanged(const QString &interfaceName, const QVariantMap &properties, const QStringList &invalidatedProperties) {
  if (interfaceName != QLatin1StringView("org.freedesktop.resolve1.Manager")) return;
  const auto dnsList = properties.value(QLatin1StringView("DNS"));
  if (dnsList.isNull()) return;
  dnsChanged(qdbus_cast<QList<std::tuple<int, int, QByteArray>>>(dnsList));
}

void Resolved::dnsChanged(const QList<std::tuple<int, int, QByteArray>> &dnsList) {
  int ifindex = 0;
  QList<Address> dns4;
  QList<Address6> dns6;

  // bool ipv4First = false;

  for (const auto &dnsEntry : dnsList) {
    if (ifindex == 0) {
      ifindex = std::get<0>(dnsEntry);
    } else if (ifindex != std::get<0>(dnsEntry)) { // "DNS" property is always ordered by links.
      // if (ipv4First && dns6.size()) reorderIPv6(ifindex, dns4, dns6);

      emit dnsUpdated(ifindex, dns4, dns6);

      // ipv4First = false;
      ifindex = std::get<0>(dnsEntry);
      dns4.clear();
      dns6.clear();
    }

    switch (std::get<1>(dnsEntry)) {
      case AF_INET:
        if (std::get<2>(dnsEntry).size() == 4) {
          // if (!dns6.size()) ipv4First = true;
          dns4.append({ *reinterpret_cast<const in_addr *>(std::get<2>(dnsEntry).data()) });
        }
        break;
      case AF_INET6:
        if (std::get<2>(dnsEntry).size() == 16) {
          dns6.append({ *reinterpret_cast<const in6_addr *>(std::get<2>(dnsEntry).data()) });
        }
        break;
    }
  }

  if (ifindex) {
    // if (ipv4First && dns6.size()) reorderIPv6(ifindex, dns4, dns6);

    emit dnsUpdated(ifindex, dns4, dns6);
  }
}

// void Resolved::reorderIPv6(const int ifindex, const QList<Address> &dnsServers4, const QList<Address6> &dnsServers6) {
//   QList<std::tuple<int, QByteArray>> addresses;
//   for (const auto &dns : dnsServers6) {
//     addresses.emplaceBack(AF_INET6, QByteArray(reinterpret_cast<const char *>(&dns.address), sizeof(dns.address)));
//   }

//   // Set only IPv6 DNS servers first.
//   auto message = QDBusMessage::createMethodCall(
//     QLatin1StringView("org.freedesktop.network1"),
//     QLatin1StringView("/org/freedesktop/network1"),
//     QLatin1StringView("org.freedesktop.network1.Manager"),
//     QLatin1StringView("SetLinkDNS")
//   );
//   message.setArguments({ ifindex, QVariant::fromValue(addresses) });
//   QDBusConnection::systemBus().call(message);

//   // Then add IPv4 DNS servers at the end.
//   for (const auto &dns : dnsServers4){
//     addresses.emplaceBack(AF_INET, QByteArray(reinterpret_cast<const char *>(&dns.address), sizeof(dns.address)));
//   }

//   message.setArguments({ ifindex, QVariant::fromValue(addresses) });
//   QDBusConnection::systemBus().call(message);

//   if (!m_reordered.contains(ifindex)) {
//     m_reordered.append(ifindex);
//   }
// }

// void Resolved::revertDNS(const int ifindex) {
//   if (!m_reordered.removeOne(ifindex)) return;

//   auto message = QDBusMessage::createMethodCall(
//     QLatin1StringView("org.freedesktop.network1"),
//     QLatin1StringView("/org/freedesktop/network1"),
//     QLatin1StringView("org.freedesktop.network1.Manager"),
//     QLatin1StringView("RevertLinkDNS")
//   );
//   message.setArguments({ ifindex });
//   QDBusConnection::systemBus().call(message);
// }