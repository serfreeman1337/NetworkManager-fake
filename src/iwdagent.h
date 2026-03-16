#ifndef IWD_AGENT_H
#define IWD_AGENT_H

#include <QObject>
#include <QDBusObjectPath>

class IWDAgent : public QObject {
  Q_OBJECT
  Q_CLASSINFO("D-Bus Interface", "net.connman.iwd.Agent")
  
 public:
  IWDAgent(const QString &path, const QString &passphrase, QObject *parent);
  ~IWDAgent();

 public slots:
  Q_SCRIPTABLE QString RequestPassphrase(const QDBusObjectPath &path) const;

 private:
  const QString m_path;
  const QString m_passphrase; 
};

#endif