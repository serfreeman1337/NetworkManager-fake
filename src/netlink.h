#ifndef NETLINK_H
#define NETLINK_H

#include <QObject>
#include <QMap>

class Link;
class nlmsghdr;
class rtnl_link_stats64;

class Netlink : public QObject {
  Q_OBJECT

 public:
  Netlink(QObject *parent = nullptr);
  ~Netlink();

  bool init();
  rtnl_link_stats64 *getStats(const int ifindex);
  void setLinkUp(const int ifindex, const bool up);

 signals:
  void linkAdded(Link *link);

 private slots:
  void onNetlinkRecv();

 private:
  void getAll();
  void handleNetlink();
  void handleNetlinkLink(nlmsghdr *nlh);
  void handleNetlinkAddr(nlmsghdr *nlh);  
  void handleNetlinkRoute(nlmsghdr *nlh);

  QMap<int, Link *> m_links;

  int m_sock;
  int m_ret;
  char m_buf[4096];
};

#endif
