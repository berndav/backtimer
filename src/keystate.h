#pragma once

#include <QObject>
#include <QtQml/qqmlregistration.h>

// Whether Shift is held, for buttons whose action changes with Shift (the
// Start/Pause button). Kept up to date from key and mouse events anywhere in
// the application, re-reading the real keyboard state each time, so it is
// right even when Shift was pressed while another window had focus.
class KeyState : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

    Q_PROPERTY(bool shift READ shift NOTIFY shiftChanged)

public:
    explicit KeyState(QObject *parent = nullptr);

    bool shift() const { return m_shift; }

    // The state right now (for a click, in case no event has updated it yet).
    Q_INVOKABLE bool shiftNow();

signals:
    void shiftChanged();

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    void update();

    bool m_shift = false;
};
