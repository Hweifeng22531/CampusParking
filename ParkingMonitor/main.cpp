#include <QApplication>
#include <QTabWidget>
#include <QTimer>
#include <QDir>
#include "mainwindow.h"

#ifdef Q_OS_WIN
#include <windows.h>
#endif

int main(int argc, char *argv[])
{
#ifdef Q_OS_WIN
    SetConsoleOutputCP(CP_UTF8);
#endif

    QApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("ParkingMonitor"));
    MainWindow w;
    w.show();

    // 自检用：设置环境变量 PARKING_SHOT=目录，程序会把 5 个页面各存一张截图后退出
    const QString shotDir = qEnvironmentVariable("PARKING_SHOT");
    if (!shotDir.isEmpty()) {
        QTimer::singleShot(5000, &w, [&w, shotDir]() {
            QDir().mkpath(shotDir);
            auto *tabs = w.findChild<QTabWidget *>();
            for (int i = 0; tabs && i < tabs->count(); ++i) {
                tabs->setCurrentIndex(i);
                QApplication::processEvents();
                w.grab().save(QStringLiteral("%1/tab%2.png").arg(shotDir).arg(i));
            }
            QApplication::quit();
        });
    }

    return app.exec();
}
