#include "mainwindow.h"
#include <QApplication>

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    QApplication::setApplicationName(QStringLiteral("lr6-fft"));
    MainWindow w;
    w.show();
    return app.exec();
}
