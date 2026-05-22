#include "widget.h"

#include <QApplication>
#include <QFontDatabase>

int main(int argc, char *argv[])
{
    printf("Hello RK3566\n"); fflush(stdout);
    qputenv("QT_QPA_PLATFORM", "wayland");
    qputenv("QT_WAYLAND_DISABLE_WINDOWDECORATION", "1");

    QApplication a(argc, argv);

    int fontId = QFontDatabase::addApplicationFont(":/consola.ttf");
    if (fontId != -1) {
        QString family = QFontDatabase::applicationFontFamilies(fontId).at(0);
        QFont font(family);
        a.setFont(font); // 设置为全局默认字体
    }
    Widget w;

    w.setWindowFlags(Qt::Window | Qt::FramelessWindowHint |
                     Qt::WindowStaysOnTopHint | Qt::CustomizeWindowHint);
    w.setWindowState(Qt::WindowFullScreen);

    //w.show();
    w.showFullScreen();
    return a.exec();
}
