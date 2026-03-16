#ifndef DEVICESTATISTICS_H
#define DEVICESTATISTICS_H

#include <QDBusAbstractAdaptor>

class QTimer;
class Link;

class DeviceStatisticsAdaptor : public QDBusAbstractAdaptor {
  Q_OBJECT
  Q_CLASSINFO("D-Bus Interface", "org.freedesktop.NetworkManager.Device.Statistics")

  Q_PROPERTY(uint RefreshRateMs READ refreshRateMs WRITE setRefreshRateMs)
  Q_PROPERTY(quint64 TxBytes READ txBytes)
  Q_PROPERTY(quint64 RxBytes READ rxBytes)

 public:
  DeviceStatisticsAdaptor(Link *link, QObject *parent);

  uint refreshRateMs() const;
  quint64 rxBytes();
  quint64 txBytes();

  void setRefreshRateMs(const quint64 refreshRateMs);

 private slots:
  void updateStats();

 private:
  Link *const m_link;
  QTimer *m_refreshTimer;

  uint m_refreshRateMs;
  quint64 m_rxBytes;
  quint64 m_txBytes;
};

#endif