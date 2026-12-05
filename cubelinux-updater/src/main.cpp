#include "updatecontroller.h"

#include <QAction>
#include <QApplication>
#include <QIcon>
#include <QMenu>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QSystemTrayIcon>
#include <QWindow>

int main(int argc, char *argv[])
{
    QApplication application(argc, argv);
    application.setApplicationName(QStringLiteral("cubelinux Updater"));
    application.setOrganizationName(QStringLiteral("cubelinux"));
    application.setQuitOnLastWindowClosed(false);

    UpdateController controller;
    QQmlApplicationEngine engine;
    engine.rootContext()->setContextProperty(QStringLiteral("updateController"), &controller);
    engine.loadFromModule(QStringLiteral("CubeLinux.Updater"), QStringLiteral("Main"));
    if (engine.rootObjects().isEmpty()) {
        return 1;
    }

    auto *window = qobject_cast<QWindow *>(engine.rootObjects().constFirst());
    const bool startInBackground = application.arguments().contains(QStringLiteral("--background"));
    if (startInBackground) {
        window->hide();
    }
    QSystemTrayIcon tray(QIcon::fromTheme(QStringLiteral("system-software-update")));
    tray.setToolTip(QStringLiteral("cubelinux Updater"));

    QMenu menu;
    QAction *openAction = menu.addAction(QObject::tr("Open Updater"));
    QAction *checkAction = menu.addAction(QObject::tr("Check for updates"));
    menu.addSeparator();
    QAction *quitAction = menu.addAction(QObject::tr("Quit"));
    tray.setContextMenu(&menu);

    QObject::connect(openAction, &QAction::triggered, window, [window] {
        window->show();
        window->raise();
        window->requestActivate();
    });
    QObject::connect(checkAction, &QAction::triggered, &controller,
                     &UpdateController::checkForUpdates);
    QObject::connect(quitAction, &QAction::triggered, &application,
                     &QApplication::quit);
    QObject::connect(&tray, &QSystemTrayIcon::activated, window,
                     [window](QSystemTrayIcon::ActivationReason reason) {
        if (reason == QSystemTrayIcon::Trigger ||
            reason == QSystemTrayIcon::DoubleClick) {
            window->show();
            window->raise();
            window->requestActivate();
        }
    });
    QObject::connect(&controller, &UpdateController::notificationRequested,
                     &tray, [&tray](const QString &title, const QString &body) {
        tray.showMessage(title, body, QSystemTrayIcon::Information, 10000);
    });
    QObject::connect(&controller, &UpdateController::statusChanged, &tray,
                     [&tray, &controller] {
        tray.setToolTip(QStringLiteral("cubelinux Updater — %1")
                            .arg(controller.statusText()));
    });

    if (QSystemTrayIcon::isSystemTrayAvailable()) {
        tray.show();
    } else {
        window->show();
    }
    return application.exec();
}
