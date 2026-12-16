#include "keystate.h"

#include <QEvent>
#include <QGuiApplication>

KeyState::KeyState(QObject *parent)
    : QObject(parent)
{
    qApp->installEventFilter(this);
    update();
}

bool KeyState::shiftNow()
{
    update();
    return m_shift;
}

void KeyState::update()
{
    const bool shift = QGuiApplication::queryKeyboardModifiers() & Qt::ShiftModifier;
    if (shift != m_shift) {
        m_shift = shift;
        emit shiftChanged();
    }
}

bool KeyState::eventFilter(QObject *watched, QEvent *event)
{
    switch (event->type()) {
    case QEvent::KeyPress:
    case QEvent::KeyRelease:
    case QEvent::MouseMove:
    case QEvent::HoverMove:
    case QEvent::Enter:
    case QEvent::Leave:
    case QEvent::ApplicationStateChange:
    case QEvent::FocusIn:
    case QEvent::FocusOut:
        update();
        break;
    default:
        break;
    }
    return QObject::eventFilter(watched, event);
}
