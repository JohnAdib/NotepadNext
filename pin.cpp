#include <QAction>
#include <QApplication>
#include <QDir>
#include <QMainWindow>
#include <QMenu>
#include <QSettings>
#include <QTest>
#include <QTimer>
#include <QToolBar>
#include <QToolButton>
#ifdef Q_OS_WIN
#include <windows.h>
#endif

static bool isPinned(QWidget *w) {
#ifdef Q_OS_WIN
    return GetWindowLongPtr(HWND(w->winId()), GWL_EXSTYLE) & WS_EX_TOPMOST;
#else
    return w->windowFlags().testFlag(Qt::WindowStaysOnTopHint);
#endif
}

static int runCheck() {
    QMainWindow *w = nullptr;
    for (auto *widget : QApplication::topLevelWidgets())
        if (widget->findChild<QToolBar *>("mainToolBar"))
            w = qobject_cast<QMainWindow *>(widget);
    if (!w) return 2;
    w->showNormal();
    w->resize(900, 500);
    QTest::qWait(250);
    if (isPinned(w)) return 3;
    auto *bar = w->findChild<QToolBar *>("mainToolBar");
    auto *action = w->findChild<QAction *>("actionAlwaysOnTop");
    auto *view = w->findChild<QMenu *>("menuView");
    auto capture = [&](const QString& state) {
        if (!view || !w->grab().save("editor-" + state + ".png") ||
            !bar->grab().save("toolbar-" + state + ".png")) return false;
        view->popup(w->mapToGlobal(QPoint(195, 30)));
        QTest::qWait(250);
        bool ok = view->grab().save("view-" + state + ".png");
        view->hide();
        QTest::qWait(150);
        return ok;
    };
    if (!capture(action ? "off" : "before")) return 12;
    if (!action) {
        if (!w->grab().save("before.png")) return 4;
        return 1;
    }
    auto *pin = qobject_cast<QToolButton *>(bar->widgetForAction(action));
    if (!pin || !pin->isVisible() || !pin->isCheckable() || pin->isChecked()) return 5;
    if (pin->icon().pixmap(16, 16).isNull()) return 11;
    const auto size = w->size();
    QWidget other;
    other.setFocusPolicy(Qt::StrongFocus);
    other.move(w->pos() + QPoint(150, 100));
    other.show();
    QTest::qWait(250);
    for (bool checked : {true, false}) {
        QTest::mouseClick(pin, Qt::LeftButton);
        QTest::qWait(250);
        other.raise();
        other.activateWindow();
        other.setFocus();
        QTest::qWait(250);
        if (!w->isVisible() || w->size() != size || pin->isChecked() != checked) return 6;
        if (isPinned(w) != checked) return 7;
        if (checked && !w->grab().save("after.png")) return 8;
#ifdef Q_OS_WIN
        HWND editor = HWND(w->winId());
        HWND peer = HWND(other.winId());
        if (GetActiveWindow() != peer || GetFocus() != peer) return 9;
        HWND top = GetTopWindow(nullptr);
        while (top && top != editor && top != peer) top = GetWindow(top, GW_HWNDNEXT);
        if (top != (checked ? editor : peer)) return 10;
#endif
    }
    view->setActiveAction(nullptr);
    action->trigger();
    QTest::qWait(200);
    if (!isPinned(w) || !capture("on")) return 13;
    return 0;
}

static void startCheck() {
    QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, QDir::currentPath());
    QTimer::singleShot(1000, [] { QCoreApplication::exit(runCheck()); });
}
Q_COREAPP_STARTUP_FUNCTION(startCheck)
