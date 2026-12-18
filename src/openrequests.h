#pragma once

#include <QCoreApplication>
#include <QFileOpenEvent>
#include <QObject>
#include <QtQml/qqmlregistration.h>

class QJSEngine;
class QQmlEngine;

// Files the system asks Backtimer to open: double-clicking a .rundown in
// Finder, dropping one on the Dock icon, or Open With (macOS sends a
// QFileOpenEvent rather than a command-line argument). Main.qml opens them
// through FileActions, so the unsaved-changes prompt still applies.
class OpenRequests : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

public:
    static OpenRequests *instance()
    {
        static OpenRequests *requests = new OpenRequests(QCoreApplication::instance());
        return requests;
    }
    static OpenRequests *create(QQmlEngine *, QJSEngine *);

signals:
    void requested(const QString &path);

protected:
    bool eventFilter(QObject *watched, QEvent *event) override
    {
        if (event->type() == QEvent::FileOpen) {
            const QString path = static_cast<QFileOpenEvent *>(event)->file();
            if (!path.isEmpty()) {
                emit requested(path);
                return true;
            }
        }
        return QObject::eventFilter(watched, event);
    }

private:
    explicit OpenRequests(QObject *parent) : QObject(parent)
    {
        QCoreApplication::instance()->installEventFilter(this);
    }
};
