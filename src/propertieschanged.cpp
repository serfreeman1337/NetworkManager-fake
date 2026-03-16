#include "propertieschanged.h"

#include <QMetaProperty>
#include <QDBusMessage>

#include "dbus.h"

PropertiesChanged::PropertiesChanged(QObject *parent)
    : QObject(parent) {
  const auto *meta = metaObject();
  const auto *parentMeta = parent->metaObject();

  int classInfoId = 0;
  const QMetaObject *lastParentMeta = nullptr; 

  for (int i = 1; i < parentMeta->propertyCount() ; ++i) { // Start from 1 to ignore "objectName" QObject property.
    QMetaProperty metaProperty = parentMeta->property(i);
    if (!metaProperty.hasNotifySignal()) continue;

    if (!lastParentMeta) {
      lastParentMeta = metaProperty.enclosingMetaObject();
    } else if (lastParentMeta != metaProperty.enclosingMetaObject()) { // Detect propreties for other class.
      ++classInfoId;
      lastParentMeta = metaProperty.enclosingMetaObject();
    }

    meta->connect(parent, metaProperty.notifySignal(), this, [this, metaProperty, classInfoId]() {
      QDBusMessage message = QDBusMessage::createSignal(sender()->objectName(), QLatin1StringView("org.freedesktop.DBus.Properties"), QLatin1StringView("PropertiesChanged"));
      message << sender()->metaObject()->classInfo(classInfoId).value();
      message << QVariantMap({
        { metaProperty.name(), metaProperty.read(sender()) }
      });
      message << QStringList();
      dbus.send(message);
    });
  }
}