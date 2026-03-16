#ifndef DBUS_H
#define DBUS_H

#include <QDBusConnection>

// #define dbus QDBusConnection::sessionBus()
#define dbus QDBusConnection::systemBus()

#endif