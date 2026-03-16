#include <QCoreApplication>

#include "manager.h"

int main(int argc, char *argv[]) {
  QCoreApplication a(argc, argv);

  NetworkManager *nm = new NetworkManager(&a);
  if (!nm->init()) {
    return 1;
  }

  return a.exec();
}