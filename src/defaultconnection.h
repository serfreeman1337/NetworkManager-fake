#ifndef DEFAULTCONNECTION_H
#define DEFAULTCONNECTION_H

#include "connection.h"

class Device;

class DefaultConnection : public Connection {
  Q_OBJECT

 public:
  DefaultConnection(Device *device);

 private slots:
  void updateActiveConnection(const uint deviceState);
};

#endif