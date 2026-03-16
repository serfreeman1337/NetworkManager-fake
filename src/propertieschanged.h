#ifndef PROPERTIES_CHANGED_H
#define PROPERTIES_CHANGED_H

#include <QObject>

class PropertiesChanged : public QObject {
  Q_OBJECT

 public:
  PropertiesChanged(QObject *parent);
};

#endif