#include "simulator.h"

#include <QCoreApplication>
#include <QMetaObject>
#include <iostream>
#include <string>
#include <thread>

#ifdef Q_OS_WIN
#include <windows.h>
#endif

int main(int argc, char *argv[])
{
#ifdef Q_OS_WIN
    SetConsoleOutputCP(CP_UTF8);   // 让中文在控制台里正常显示
#endif

    QCoreApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("ParkingSimulator"));

    ParkingSimulator simulator;
    simulator.start();

    // 用一条后台线程读标准输入，再投递回主线程处理（不阻塞 Qt 事件循环）
    std::thread([&simulator]() {
        std::string line;
        while (std::getline(std::cin, line)) {
            const QString q = QString::fromStdString(line).trimmed();
            if (q.isEmpty())
                continue;
            QMetaObject::invokeMethod(&simulator, [&simulator, q]() {
                simulator.handleLine(q);
            }, Qt::QueuedConnection);
        }
    }).detach();

    return app.exec();
}
