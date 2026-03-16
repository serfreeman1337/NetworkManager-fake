#include "devicestatistics.h"

#include <QTimer>
#include <QDBusMessage>

#include <linux/if_link.h>

#include "link.h"
#include "dbus.h"

DeviceStatisticsAdaptor::DeviceStatisticsAdaptor(Link *link, QObject *parent)
    : m_link{link},
      m_refreshTimer{nullptr},
      m_refreshRateMs{0},
      m_rxBytes{0},
      m_txBytes{0},
      QDBusAbstractAdaptor(parent) {
}

uint DeviceStatisticsAdaptor::refreshRateMs() const {
  return m_refreshRateMs;
}

quint64 DeviceStatisticsAdaptor::rxBytes() {
  updateStats();
  return m_txBytes;
}

quint64 DeviceStatisticsAdaptor::txBytes() {
  updateStats();
  return m_rxBytes;
}

void DeviceStatisticsAdaptor::setRefreshRateMs(const quint64 refreshRateMs) {
  if (m_refreshRateMs == refreshRateMs) return;

  if (refreshRateMs) {
    if (!m_refreshTimer) {
      m_refreshTimer = new QTimer(this);
      connect(m_refreshTimer, &QTimer::timeout, this, &DeviceStatisticsAdaptor::updateStats);
    }
    m_refreshTimer->start(refreshRateMs);
    updateStats();
  } else if (!refreshRateMs) {
    if (m_refreshTimer) {
      delete m_refreshTimer;
      m_refreshTimer = nullptr;
    }
  }

  m_refreshRateMs = refreshRateMs;

  QDBusMessage message = QDBusMessage::createSignal(parent()->objectName(), QLatin1StringView("org.freedesktop.DBus.Properties"), QLatin1StringView("PropertiesChanged"));
  message << QLatin1StringView("org.freedesktop.NetworkManager.Device.Statistics");
  message << QVariantMap({
    { QLatin1StringView("RefreshRateMs"), m_refreshRateMs }
  });
  message << QStringList();
  dbus.send(message);
}

void DeviceStatisticsAdaptor::updateStats() {
  auto *stats = m_link->getStats();
  if (!stats || (stats->rx_bytes == m_rxBytes && stats->tx_bytes == m_txBytes)) {
    return;
  }

  QVariantMap properties;

  if (m_rxBytes != stats->rx_bytes) {
    m_rxBytes = stats->rx_bytes;
    properties[QLatin1StringView("RxBytes")] = m_rxBytes;
  }

  if (m_txBytes != stats->tx_bytes) {
    m_txBytes = stats->tx_bytes;
    properties[QLatin1StringView("TxBytes")] = m_txBytes;
  }

  QDBusMessage message = QDBusMessage::createSignal(parent()->objectName(), QLatin1StringView("org.freedesktop.DBus.Properties"), QLatin1StringView("PropertiesChanged"));
  message << QLatin1StringView("org.freedesktop.NetworkManager.Device.Statistics");
  message << std::move(properties);
  message << QStringList();
  dbus.send(message);
}