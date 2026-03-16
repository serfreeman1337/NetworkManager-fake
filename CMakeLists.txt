cmake_minimum_required(VERSION 3.25)

project(NetworkManager-fake VERSION 0.0 LANGUAGES CXX)

find_package(Qt6 6.4.0 REQUIRED COMPONENTS Core DBus)

qt_standard_project_setup()
qt_add_executable(NetworkManager-fake
    src/propertieschanged.cpp
    src/connection.cpp
    src/activeconnection.cpp
    src/defaultconnection.cpp
    src/settings.cpp
    src/device.cpp
    src/devicestatistics.cpp
    src/wireddevice.cpp
    src/ipconfig.cpp
    src/manager.cpp
    src/resolved.cpp
    src/iwd.cpp
    src/iwdagent.cpp
    src/iwdconnection.cpp
    src/iwdaccesspoint.cpp
    src/iwdwirelessdevice.cpp
    src/link.cpp
    src/netlink.cpp
    src/main.cpp
)
target_link_libraries(NetworkManager-fake PRIVATE Qt6::Core Qt6::DBus)