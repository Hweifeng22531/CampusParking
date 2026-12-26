#include <QApplication>
#include <QTabWidget>
#include <QTimer>
#include <QDir>
#include <QMetaObject>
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

    // 自检/截图用：设置环境变量 PARKING_SHOT=目录，程序会把 5 个页面各存一张截图后退出。
    // 延迟由 PARKING_SHOT_DELAY（毫秒，默认 5000）控制，方便等告警/曲线出来后再截。
    const QString shotDir = qEnvironmentVariable("PARKING_SHOT");
    if (!shotDir.isEmpty()) {
        int delay = qEnvironmentVariableIntValue("PARKING_SHOT_DELAY");
        if (delay <= 0)
            delay = 5000;
        QTimer::singleShot(delay, &w, [&w, shotDir]() {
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

    // 自测用：PARKING_AUTOTEST=A-03 → 4 秒后自动选中该车位并点击“预约该车位”
    const QString autoSpot = qEnvironmentVariable("PARKING_AUTOTEST");
    if (!autoSpot.isEmpty()) {
        QTimer::singleShot(4000, &w, [&w, autoSpot]() {
            QMetaObject::invokeMethod(&w, "onSpotClicked", Q_ARG(QString, autoSpot));
            QTimer::singleShot(300, &w, [&w]() {
                QMetaObject::invokeMethod(&w, "onReserveClicked");
            });
        });
    }

    return app.exec();
}
