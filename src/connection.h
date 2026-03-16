#ifndef CONNECTION_H
#define CONNECTION_H

#include <QObject>
#include <QDBusMessage>

class Connection : public QObject {
  Q_OBJECT
  Q_CLASSINFO("D-Bus Interface", "org.freedesktop.NetworkManager.Settings.Connection")

 public:
  Connection(const QString &id, const QString &name, const QString &type, QObject *parent);

  QString connectionId() const;
  QString connectionUuid() const;
  QString connectionType() const;

  virtual void update(const QMap<QString, QVariantMap> &properties, const QDBusMessage &message);
  virtual void del(const QDBusMessage &message);

 public slots:
  Q_SCRIPTABLE void Update(const QMap<QString, QVariantMap> &properties, const QDBusMessage &message);
  Q_SCRIPTABLE void Delete(const QDBusMessage &message);
  Q_SCRIPTABLE QMap<QString, QVariantMap> GetSettings() const;
  Q_SCRIPTABLE QMap<QString, QVariantMap> GetSecrets(const QString &settingName) const;

 protected:
  QMap<QString, QVariantMap> m_settings;
};

#endif