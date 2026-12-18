#pragma once

#include <QObject>
#include <QStringList>
#include <QtQml/qqmlregistration.h>

class QJSEngine;
class QQmlEngine;

// The Qt Quick Controls style (Preferences > General > Style).
//
// Qt fixes the style before the first window is created, so a new choice is
// saved (QSettings "appearance/style") and used from the next start; the
// Restart button quits through the normal path (unsaved-changes prompt
// included) and main() starts the app again. Only the styles that work on
// every platform are offered; Fusion is the default and the one the app was
// designed for.
class AppStyle : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

    Q_PROPERTY(QStringList styles READ styles CONSTANT)
    Q_PROPERTY(QString current READ current CONSTANT)
    Q_PROPERTY(QString chosen READ chosen WRITE setChosen NOTIFY chosenChanged)
    Q_PROPERTY(bool restartNeeded READ restartNeeded NOTIFY chosenChanged)
    // The rundown to reopen after a restart (set by Main.qml as the window closes).
    Q_PROPERTY(QString reopenPath MEMBER m_reopenPath)

public:
    static AppStyle *instance();
    static AppStyle *create(QQmlEngine *, QJSEngine *);

    // Sets the saved style (and a dark theme where the style has one).
    // Call in main() before the QML engine loads anything.
    static void apply();

    static QStringList styles();
    QString current() const { return m_current; }
    QString chosen() const { return m_chosen; }
    void setChosen(const QString &style);
    bool restartNeeded() const { return m_chosen != m_current; }

    // Ask to restart: the window closes (with the usual unsaved-changes
    // prompt) and main() starts the app again once the event loop ends.
    Q_INVOKABLE void requestRestart();
    // The quit was cancelled (unsaved-changes prompt): don't restart later.
    Q_INVOKABLE void cancelRestart();
    bool restartRequested() const { return m_restart; }
    QString reopenPath() const { return m_reopenPath; }

signals:
    void chosenChanged();
    void restartAsked(); // Main.qml closes the window

private:
    explicit AppStyle(QObject *parent = nullptr);
    static QString saved();

    QString m_current;
    QString m_chosen;
    bool m_restart = false;
    QString m_reopenPath;
};
