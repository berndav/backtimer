/****************************************************************************
** Meta object code from reading C++ file 'showclock.h'
**
** Created by: The Qt Meta Object Compiler version 69 (Qt 6.10.2)
**
** WARNING! All changes made in this file will be lost!
*****************************************************************************/

#include "../../../src/showclock.h"
#include <QtCore/qmetatype.h>

#include <QtCore/qtmochelpers.h>

#include <memory>


#include <QtCore/qxptype_traits.h>
#if !defined(Q_MOC_OUTPUT_REVISION)
#error "The header file 'showclock.h' doesn't include <QObject>."
#elif Q_MOC_OUTPUT_REVISION != 69
#error "This file was generated using the moc from 6.10.2. It"
#error "cannot be used with the include files from this version of Qt."
#error "(The moc has changed too much.)"
#endif

#ifndef Q_CONSTINIT
#define Q_CONSTINIT
#endif

QT_WARNING_PUSH
QT_WARNING_DISABLE_DEPRECATED
QT_WARNING_DISABLE_GCC("-Wuseless-cast")
namespace {
struct qt_meta_tag_ZN9ShowClockE_t {};
} // unnamed namespace

template <> constexpr inline auto ShowClock::qt_create_metaobjectdata<qt_meta_tag_ZN9ShowClockE_t>()
{
    namespace QMC = QtMocConstants;
    QtMocHelpers::StringRefStorage qt_stringData {
        "ShowClock",
        "QML.Element",
        "auto",
        "rundownChanged",
        "",
        "runningChanged",
        "currentIndexChanged",
        "currentItemChanged",
        "ticked",
        "start",
        "fromRow",
        "stop",
        "toggle",
        "next",
        "backup",
        "rundown",
        "RundownModel*",
        "running",
        "currentIndex",
        "currentNumber",
        "currentDescription",
        "currentLengthText",
        "currentBigTimer",
        "hasNext",
        "nextNumber",
        "nextDescription",
        "nextLengthText",
        "timeOfDay",
        "remainingMs",
        "remainingText",
        "overrun",
        "padSeconds",
        "padText",
        "projectedEndText"
    };

    QtMocHelpers::UintData qt_methods {
        // Signal 'rundownChanged'
        QtMocHelpers::SignalData<void()>(3, 4, QMC::AccessPublic, QMetaType::Void),
        // Signal 'runningChanged'
        QtMocHelpers::SignalData<void()>(5, 4, QMC::AccessPublic, QMetaType::Void),
        // Signal 'currentIndexChanged'
        QtMocHelpers::SignalData<void()>(6, 4, QMC::AccessPublic, QMetaType::Void),
        // Signal 'currentItemChanged'
        QtMocHelpers::SignalData<void()>(7, 4, QMC::AccessPublic, QMetaType::Void),
        // Signal 'ticked'
        QtMocHelpers::SignalData<void()>(8, 4, QMC::AccessPublic, QMetaType::Void),
        // Method 'start'
        QtMocHelpers::MethodData<void(int)>(9, 4, QMC::AccessPublic, QMetaType::Void, {{
            { QMetaType::Int, 10 },
        }}),
        // Method 'start'
        QtMocHelpers::MethodData<void()>(9, 4, QMC::AccessPublic | QMC::MethodCloned, QMetaType::Void),
        // Method 'stop'
        QtMocHelpers::MethodData<void()>(11, 4, QMC::AccessPublic, QMetaType::Void),
        // Method 'toggle'
        QtMocHelpers::MethodData<void(int)>(12, 4, QMC::AccessPublic, QMetaType::Void, {{
            { QMetaType::Int, 10 },
        }}),
        // Method 'next'
        QtMocHelpers::MethodData<void()>(13, 4, QMC::AccessPublic, QMetaType::Void),
        // Method 'backup'
        QtMocHelpers::MethodData<void()>(14, 4, QMC::AccessPublic, QMetaType::Void),
    };
    QtMocHelpers::UintData qt_properties {
        // property 'rundown'
        QtMocHelpers::PropertyData<RundownModel*>(15, 0x80000000 | 16, QMC::DefaultPropertyFlags | QMC::Writable | QMC::EnumOrFlag | QMC::StdCppSet, 0),
        // property 'running'
        QtMocHelpers::PropertyData<bool>(17, QMetaType::Bool, QMC::DefaultPropertyFlags, 1),
        // property 'currentIndex'
        QtMocHelpers::PropertyData<int>(18, QMetaType::Int, QMC::DefaultPropertyFlags, 2),
        // property 'currentNumber'
        QtMocHelpers::PropertyData<QString>(19, QMetaType::QString, QMC::DefaultPropertyFlags, 3),
        // property 'currentDescription'
        QtMocHelpers::PropertyData<QString>(20, QMetaType::QString, QMC::DefaultPropertyFlags, 3),
        // property 'currentLengthText'
        QtMocHelpers::PropertyData<QString>(21, QMetaType::QString, QMC::DefaultPropertyFlags, 3),
        // property 'currentBigTimer'
        QtMocHelpers::PropertyData<bool>(22, QMetaType::Bool, QMC::DefaultPropertyFlags, 3),
        // property 'hasNext'
        QtMocHelpers::PropertyData<bool>(23, QMetaType::Bool, QMC::DefaultPropertyFlags, 3),
        // property 'nextNumber'
        QtMocHelpers::PropertyData<QString>(24, QMetaType::QString, QMC::DefaultPropertyFlags, 3),
        // property 'nextDescription'
        QtMocHelpers::PropertyData<QString>(25, QMetaType::QString, QMC::DefaultPropertyFlags, 3),
        // property 'nextLengthText'
        QtMocHelpers::PropertyData<QString>(26, QMetaType::QString, QMC::DefaultPropertyFlags, 3),
        // property 'timeOfDay'
        QtMocHelpers::PropertyData<QString>(27, QMetaType::QString, QMC::DefaultPropertyFlags, 4),
        // property 'remainingMs'
        QtMocHelpers::PropertyData<qint64>(28, QMetaType::LongLong, QMC::DefaultPropertyFlags, 4),
        // property 'remainingText'
        QtMocHelpers::PropertyData<QString>(29, QMetaType::QString, QMC::DefaultPropertyFlags, 4),
        // property 'overrun'
        QtMocHelpers::PropertyData<bool>(30, QMetaType::Bool, QMC::DefaultPropertyFlags, 4),
        // property 'padSeconds'
        QtMocHelpers::PropertyData<int>(31, QMetaType::Int, QMC::DefaultPropertyFlags, 4),
        // property 'padText'
        QtMocHelpers::PropertyData<QString>(32, QMetaType::QString, QMC::DefaultPropertyFlags, 4),
        // property 'projectedEndText'
        QtMocHelpers::PropertyData<QString>(33, QMetaType::QString, QMC::DefaultPropertyFlags, 4),
    };
    QtMocHelpers::UintData qt_enums {
    };
    QtMocHelpers::UintData qt_constructors {};
    QtMocHelpers::ClassInfos qt_classinfo({
            {    1,    2 },
    });
    return QtMocHelpers::metaObjectData<ShowClock, void>(QMC::MetaObjectFlag{}, qt_stringData,
            qt_methods, qt_properties, qt_enums, qt_constructors, qt_classinfo);
}
Q_CONSTINIT const QMetaObject ShowClock::staticMetaObject = { {
    QMetaObject::SuperData::link<QObject::staticMetaObject>(),
    qt_staticMetaObjectStaticContent<qt_meta_tag_ZN9ShowClockE_t>.stringdata,
    qt_staticMetaObjectStaticContent<qt_meta_tag_ZN9ShowClockE_t>.data,
    qt_static_metacall,
    nullptr,
    qt_staticMetaObjectRelocatingContent<qt_meta_tag_ZN9ShowClockE_t>.metaTypes,
    nullptr
} };

void ShowClock::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    auto *_t = static_cast<ShowClock *>(_o);
    if (_c == QMetaObject::InvokeMetaMethod) {
        switch (_id) {
        case 0: _t->rundownChanged(); break;
        case 1: _t->runningChanged(); break;
        case 2: _t->currentIndexChanged(); break;
        case 3: _t->currentItemChanged(); break;
        case 4: _t->ticked(); break;
        case 5: _t->start((*reinterpret_cast<std::add_pointer_t<int>>(_a[1]))); break;
        case 6: _t->start(); break;
        case 7: _t->stop(); break;
        case 8: _t->toggle((*reinterpret_cast<std::add_pointer_t<int>>(_a[1]))); break;
        case 9: _t->next(); break;
        case 10: _t->backup(); break;
        default: ;
        }
    }
    if (_c == QMetaObject::IndexOfMethod) {
        if (QtMocHelpers::indexOfMethod<void (ShowClock::*)()>(_a, &ShowClock::rundownChanged, 0))
            return;
        if (QtMocHelpers::indexOfMethod<void (ShowClock::*)()>(_a, &ShowClock::runningChanged, 1))
            return;
        if (QtMocHelpers::indexOfMethod<void (ShowClock::*)()>(_a, &ShowClock::currentIndexChanged, 2))
            return;
        if (QtMocHelpers::indexOfMethod<void (ShowClock::*)()>(_a, &ShowClock::currentItemChanged, 3))
            return;
        if (QtMocHelpers::indexOfMethod<void (ShowClock::*)()>(_a, &ShowClock::ticked, 4))
            return;
    }
    if (_c == QMetaObject::RegisterPropertyMetaType) {
        switch (_id) {
        default: *reinterpret_cast<int*>(_a[0]) = -1; break;
        case 0:
            *reinterpret_cast<int*>(_a[0]) = qRegisterMetaType< RundownModel* >(); break;
        }
    }
    if (_c == QMetaObject::ReadProperty) {
        void *_v = _a[0];
        switch (_id) {
        case 0: *reinterpret_cast<RundownModel**>(_v) = _t->rundown(); break;
        case 1: *reinterpret_cast<bool*>(_v) = _t->isRunning(); break;
        case 2: *reinterpret_cast<int*>(_v) = _t->currentIndex(); break;
        case 3: *reinterpret_cast<QString*>(_v) = _t->currentNumber(); break;
        case 4: *reinterpret_cast<QString*>(_v) = _t->currentDescription(); break;
        case 5: *reinterpret_cast<QString*>(_v) = _t->currentLengthText(); break;
        case 6: *reinterpret_cast<bool*>(_v) = _t->currentBigTimer(); break;
        case 7: *reinterpret_cast<bool*>(_v) = _t->hasNext(); break;
        case 8: *reinterpret_cast<QString*>(_v) = _t->nextNumber(); break;
        case 9: *reinterpret_cast<QString*>(_v) = _t->nextDescription(); break;
        case 10: *reinterpret_cast<QString*>(_v) = _t->nextLengthText(); break;
        case 11: *reinterpret_cast<QString*>(_v) = _t->timeOfDay(); break;
        case 12: *reinterpret_cast<qint64*>(_v) = _t->remainingMs(); break;
        case 13: *reinterpret_cast<QString*>(_v) = _t->remainingText(); break;
        case 14: *reinterpret_cast<bool*>(_v) = _t->isOverrun(); break;
        case 15: *reinterpret_cast<int*>(_v) = _t->padSeconds(); break;
        case 16: *reinterpret_cast<QString*>(_v) = _t->padText(); break;
        case 17: *reinterpret_cast<QString*>(_v) = _t->projectedEndText(); break;
        default: break;
        }
    }
    if (_c == QMetaObject::WriteProperty) {
        void *_v = _a[0];
        switch (_id) {
        case 0: _t->setRundown(*reinterpret_cast<RundownModel**>(_v)); break;
        default: break;
        }
    }
}

const QMetaObject *ShowClock::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *ShowClock::qt_metacast(const char *_clname)
{
    if (!_clname) return nullptr;
    if (!strcmp(_clname, qt_staticMetaObjectStaticContent<qt_meta_tag_ZN9ShowClockE_t>.strings))
        return static_cast<void*>(this);
    return QObject::qt_metacast(_clname);
}

int ShowClock::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QObject::qt_metacall(_c, _id, _a);
    if (_id < 0)
        return _id;
    if (_c == QMetaObject::InvokeMetaMethod) {
        if (_id < 11)
            qt_static_metacall(this, _c, _id, _a);
        _id -= 11;
    }
    if (_c == QMetaObject::RegisterMethodArgumentMetaType) {
        if (_id < 11)
            *reinterpret_cast<QMetaType *>(_a[0]) = QMetaType();
        _id -= 11;
    }
    if (_c == QMetaObject::ReadProperty || _c == QMetaObject::WriteProperty
            || _c == QMetaObject::ResetProperty || _c == QMetaObject::BindableProperty
            || _c == QMetaObject::RegisterPropertyMetaType) {
        qt_static_metacall(this, _c, _id, _a);
        _id -= 18;
    }
    return _id;
}

// SIGNAL 0
void ShowClock::rundownChanged()
{
    QMetaObject::activate(this, &staticMetaObject, 0, nullptr);
}

// SIGNAL 1
void ShowClock::runningChanged()
{
    QMetaObject::activate(this, &staticMetaObject, 1, nullptr);
}

// SIGNAL 2
void ShowClock::currentIndexChanged()
{
    QMetaObject::activate(this, &staticMetaObject, 2, nullptr);
}

// SIGNAL 3
void ShowClock::currentItemChanged()
{
    QMetaObject::activate(this, &staticMetaObject, 3, nullptr);
}

// SIGNAL 4
void ShowClock::ticked()
{
    QMetaObject::activate(this, &staticMetaObject, 4, nullptr);
}
QT_WARNING_POP
