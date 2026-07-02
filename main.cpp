#include <QApplication>

#include "mainwindow.h"

int main(int argc, char* argv[])
{
    // 让QT强制走XWayland或者X11, 防止后面vlc绑定媒体播放器时因底层图像渲染和窗口管理不同导致异常
    qputenv("QT_QPA_PLATFORM", "xcb");
    QApplication a(argc, argv);
    MainWindow w;
    w.show();

    return a.exec();
}
