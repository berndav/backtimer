/****************************************************************************
** Meta object code from reading C++ file 'rundownmodel.h'
**
** Created by: The Qt Meta Object Compiler version 69 (Qt 6.10.2)
**
** WARNING! All changes made in this file will be lost!
*****************************************************************************/

#include "../../../src/rundownmodel.h"
#include <QtCore/qmetatype.h>

#include <QtCore/qtmochelpers.h>

#include <memory>


#include <QtCore/qxptype_traits.h>
#if !defined(Q_MOC_OUTPUT_REVISION)
#error "The header file 'rundownmodel.h' doesn't include <QObject>."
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
struct qt_meta_tag_ZN12RundownModelE_t {};
} // unnamed namespace

template <> constexpr inline auto RundownModel::qt_create_metaobjectdata<qt_meta_tag_ZN12RundownModelE_t>()
{
    namespace QMC = QtMocConstants;
    QtMocHelpers::StringRefStorage qt_stringData {
        "RundownModel",
        "QML.Element",
        "Rundown",
        "countChanged",
        "",
        "timingChanged",
        "fileChanged",
        "modifiedChanged",
        "lastErrorChanged",
        "appendItem",
        "insertItem",
        "row",
        "removeItem",
        "moveItem",
        "from",
        "to",
        "renumber",
        "setNumber",
        "number",
        "setDescription",
        "description",
        "setLengthText",
        "length",
        "setBigTimer",
        "enabled",
        "setStartTime",
        "text",
        "setEndTime",
        "newShow",
        "load",
        "QUrl",
        "url",
        "loadFile",
        "path",
        "save",
        "saveAs",
        "count",
        "totalSeconds",
        "totalText",
        "startTime",
        "endTime",
        "showLengthText",
        "plannedPadSeconds",
        "fileName",
        "filePath",
        "hasFile",
        "modified",
        "lastError"
    };

    QtMocHelpers::UintData qt_methods {
        // Signal 'countChanged'
        QtMocHelpers::SignalData<void()>(3, 4, QMC::AccessPublic, QMetaType::Void),
        // Signal 'timingChanged'
        QtMocHelpers::SignalData<void()>(5, 4, QMC::AccessPublic, QMetaType::Void),
        // Signal 'fileChanged'
        QtMocHelpers::SignalData<void()>(6, 4, QMC::AccessPublic, QMetaType::Void),
        // Signal 'modifiedChanged'
        QtMocHelpers::SignalData<void()>(7, 4, QMC::AccessPublic, QMetaType::Void),
        // Signal 'lastErrorChanged'
        QtMocHelpers::SignalData<void()>(8, 4, QMC::AccessPublic, QMetaType::Void),
        // Method 'appendItem'
        QtMocHelpers::MethodData<int()>(9, 4, QMC::AccessPublic, QMetaType::Int),
        // Method 'insertItem'
        QtMocHelpers::MethodData<int(int)>(10, 4, QMC::AccessPublic, QMetaType::Int, {{
            { QMetaType::Int, 11 },
        }}),
        // Method 'removeItem'
        QtMocHelpers::MethodData<bool(int)>(12, 4, QMC::AccessPublic, QMetaType::Bool, {{
            { QMetaType::Int, 11 },
        }}),
        // Method 'moveItem'
        QtMocHelpers::MethodData<bool(int, int)>(13, 4, QMC::AccessPublic, QMetaType::Bool, {{
            { QMetaType::Int, 14 }, { QMetaType::Int, 15 },
        }}),
        // Method 'renumber'
        QtMocHelpers::MethodData<void()>(16, 4, QMC::AccessPublic, QMetaType::Void),
        // Method 'setNumber'
        QtMocHelpers::MethodData<bool(int, const QString &)>(17, 4, QMC::AccessPublic, QMetaType::Bool, {{
            { QMetaType::Int, 11 }, { QMetaType::QString, 18 },
        }}),
        // Method 'setDescription'
        QtMocHelpers::MethodData<bool(int, const QString &)>(19, 4, QMC::AccessPublic, QMetaType::Bool, {{
            { QMetaType::Int, 11 }, { QMetaType::QString, 20 },
        }}),
        // Method 'setLengthText'
        QtMocHelpers::MethodData<bool(int, const QString &)>(21, 4, QMC::AccessPublic, QMetaType::Bool, {{
            { QMetaType::Int, 11 }, { QMetaType::QString, 22 },
        }}),
        // Method 'setBigTimer'
        QtMocHelpers::MethodData<bool(int, bool)>(23, 4, QMC::AccessPublic, QMetaType::Bool, {{
            { QMetaType::Int, 11 }, { QMetaType::Bool, 24 },
        }}),
        // Method 'setStartTime'
        QtMocHelpers::MethodData<bool(const QString &)>(25, 4, QMC::AccessPublic, QMetaType::Bool, {{
            { QMetaType::QString, 26 },
        }}),
        // Method 'setEndTime'
        QtMocHelpers::MethodData<bool(const QString &)>(27, 4, QMC::AccessPublic, QMetaType::Bool, {{
            { QMetaType::QString, 26 },
        }}),
        // Method 'newShow'
        QtMocHelpers::MethodData<void()>(28, 4, QMC::AccessPublic, QMetaType::Void),
        // Method 'load'
        QtMocHelpers::MethodData<bool(const QUrl &)>(29, 4, QMC::AccessPublic, QMetaType::Bool, {{
            { 0x80000000 | 30, 31 },
        }}),
        // Method 'loadFile'
        QtMocHelpers::MethodData<bool(const QString &)>(32, 4, QMC::AccessPublic, QMetaType::Bool, {{
            { QMetaType::QString, 33 },
        }}),
        // Method 'save'
        QtMocHelpers::MethodData<bool()>(34, 4, QMC::AccessPublic, QMetaType::Bool),
        // Method 'saveAs'
        QtMocHelpers::MethodData<bool(const QUrl &)>(35, 4, QMC::AccessPublic, QMetaType::Bool, {{
            { 0x80000000 | 30, 31 },
        }}),
    };
    QtMocHelpers::UintData qt_properties {
        // property 'count'
        QtMocHelpers::PropertyData<int>(36, QMetaType::Int, QMC::DefaultPropertyFlags, 0),
        // property 'totalSeconds'
        QtMocHelpers::PropertyData<int>(37, QMetaType::Int, QMC::DefaultPropertyFlags, 1),
        // property 'totalText'
        QtMocHelpers::PropertyData<QString>(38, QMetaType::QString, QMC::DefaultPropertyFlags, 1),
        // property 'startTime'
        QtMocHelpers::PropertyData<QString>(39, QMetaType::QString, QMC::DefaultPropertyFlags, 1),
        // property 'endTime'
        QtMocHelpers::PropertyData<QString>(40, QMetaType::QString, QMC::DefaultPropertyFlags, 1),
        // property 'showLengthText'
        QtMocHelpers::PropertyData<QString>(41, QMetaType::QString, QMC::DefaultPropertyFlags, 1),
        // property 'plannedPadSeconds'
        QtMocHelpers::PropertyData<int>(42, QMetaType::Int, QMC::DefaultPropertyFlags, 1),
        // property 'fileName'
        QtMocHelpers::PropertyData<QString>(43, QMetaType::QString, QMC::DefaultPropertyFlags, 2),
        // property 'filePath'
        QtMocHelpers::PropertyData<QString>(44, QMetaType::QString, QMC::DefaultPropertyFlags, 2),
        // property 'hasFile'
        QtMocHelpers::PropertyData<bool>(45, QMetaType::Bool, QMC::DefaultPropertyFlags, 2),
        // property 'modified'
        QtMocHelpers::PropertyData<bool>(46, QMetaType::Bool, QMC::DefaultPropertyFlags, 3),
        // property 'lastError'
        QtMocHelpers::PropertyData<QString>(47, QMetaType::QString, QMC::DefaultPropertyFlags, 4),
    };
    QtMocHelpers::UintData qt_enums {
    };
    QtMocHelpers::UintData qt_constructors {};
    QtMocHelpers::ClassInfos qt_classinfo({
            {    1,    2 },
    });
    return QtMocHelpers::metaObjectData<RundownModel, void>(QMC::MetaObjectFlag{}, qt_stringData,
            qt_methods, qt_properties, qt_enums, qt_constructors, qt_classinfo);
}
Q_CONSTINIT const QMetaObject RundownModel::staticMetaObject = { {
    QMetaObject::SuperData::link<QAbstractListModel::staticMetaObject>(),
    qt_staticMetaObjectStaticContent<qt_meta_tag_ZN12RundownModelE_t>.stringdata,
    qt_staticMetaObjectStaticContent<qt_meta_tag_ZN12RundownModelE_t>.data,
    qt_static_metacall,
    nullptr,
    qt_staticMetaObjectRelocatingContent<qt_meta_tag_ZN12RundownModelE_t>.metaTypes,
    nullptr
} };

void RundownModel::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    auto *_t = static_cast<RundownModel *>(_o);
    if (_c == QMetaObject::InvokeMetaMethod) {
        switch (_id) {
        case 0: _t->countChanged(); break;
        case 1: _t->timingChanged(); break;
        case 2: _t->fileChanged(); break;
        case 3: _t->modifiedChanged(); break;
        case 4: _t->lastErrorChanged(); break;
        case 5: { int _r = _t->appendItem();
            if (_a[0]) *reinterpret_cast<int*>(_a[0]) = std::move(_r); }  break;
        case 6: { int _r = _t->insertItem((*reinterpret_cast<std::add_pointer_t<int>>(_a[1])));
            if (_a[0]) *reinterpret_cast<int*>(_a[0]) = std::move(_r); }  break;
        case 7: { bool _r = _t->removeItem((*reinterpret_cast<std::add_pointer_t<int>>(_a[1])));
            if (_a[0]) *reinterpret_cast<bool*>(_a[0]) = std::move(_r); }  break;
        case 8: { bool _r = _t->moveItem((*reinterpret_cast<std::add_pointer_t<int>>(_a[1])),(*reinterpret_cast<std::add_pointer_t<int>>(_a[2])));
            if (_a[0]) *reinterpret_cast<bool*>(_a[0]) = std::move(_r); }  break;
        case 9: _t->renumber(); break;
        case 10: { bool _r = _t->setNumber((*reinterpret_cast<std::add_pointer_t<int>>(_a[1])),(*reinterpret_cast<std::add_pointer_t<QString>>(_a[2])));
            if (_a[0]) *reinterpret_cast<bool*>(_a[0]) = std::move(_r); }  break;
        case 11: { bool _r = _t->setDescription((*reinterpret_cast<std::add_pointer_t<int>>(_a[1])),(*reinterpret_cast<std::add_pointer_t<QString>>(_a[2])));
            if (_a[0]) *reinterpret_cast<bool*>(_a[0]) = std::move(_r); }  break;
        case 12: { bool _r = _t->setLengthText((*reinterpret_cast<std::add_pointer_t<int>>(_a[1])),(*reinterpret_cast<std::add_pointer_t<QString>>(_a[2])));
            if (_a[0]) *reinterpret_cast<bool*>(_a[0]) = std::move(_r); }  break;
        case 13: { bool _r = _t->setBigTimer((*reinterpret_cast<std::add_pointer_t<int>>(_a[1])),(*reinterpret_cast<std::add_pointer_t<bool>>(_a[2])));
            if (_a[0]) *reinterpret_cast<bool*>(_a[0]) = std::move(_r); }  break;
        case 14: { bool _r = _t->setStartTime((*reinterpret_cast<std::add_pointer_t<QString>>(_a[1])));
            if (_a[0]) *reinterpret_cast<bool*>(_a[0]) = std::move(_r); }  break;
        case 15: { bool _r = _t->setEndTime((*reinterpret_cast<std::add_pointer_t<QString>>(_a[1])));
            if (_a[0]) *reinterpret_cast<bool*>(_a[0]) = std::move(_r); }  break;
        case 16: _t->newShow(); break;
        case 17: { bool _r = _t->load((*reinterpret_cast<std::add_pointer_t<QUrl>>(_a[1])));
            if (_a[0]) *reinterpret_cast<bool*>(_a[0]) = std::move(_r); }  break;
        case 18: { bool _r = _t->loadFile((*reinterpret_cast<std::add_pointer_t<QString>>(_a[1])));
            if (_a[0]) *reinterpret_cast<bool*>(_a[0]) = std::move(_r); }  break;
        case 19: { bool _r = _t->save();
            if (_a[0]) *reinterpret_cast<bool*>(_a[0]) = std::move(_r); }  break;
        case 20: { bool _r = _t->saveAs((*reinterpret_cast<std::add_pointer_t<QUrl>>(_a[1])));
            if (_a[0]) *reinterpret_cast<bool*>(_a[0]) = std::move(_r); }  break;
        default: ;
        }
    }
    if (_c == QMetaObject::IndexOfMethod) {
        if (QtMocHelpers::indexOfMethod<void (RundownModel::*)()>(_a, &RundownModel::countChanged, 0))
            return;
        if (QtMocHelpers::indexOfMethod<void (RundownModel::*)()>(_a, &RundownModel::timingChanged, 1))
            return;
        if (QtMocHelpers::indexOfMethod<void (RundownModel::*)()>(_a, &RundownModel::fileChanged, 2))
            return;
        if (QtMocHelpers::indexOfMethod<void (RundownModel::*)()>(_a, &RundownModel::modifiedChanged, 3))
            return;
        if (QtMocHelpers::indexOfMethod<void (RundownModel::*)()>(_a, &RundownModel::lastErrorChanged, 4))
            return;
    }
    if (_c == QMetaObject::ReadProperty) {
        void *_v = _a[0];
        switch (_id) {
        case 0: *reinterpret_cast<int*>(_v) = _t->count(); break;
        case 1: *reinterpret_cast<int*>(_v) = _t->totalSeconds(); break;
        case 2: *reinterpret_cast<QString*>(_v) = _t->totalText(); break;
        case 3: *reinterpret_cast<QString*>(_v) = _t->startTimeText(); break;
        case 4: *reinterpret_cast<QString*>(_v) = _t->endTimeText(); break;
        case 5: *reinterpret_cast<QString*>(_v) = _t->showLengthText(); break;
        case 6: *reinterpret_cast<int*>(_v) = _t->plannedPadSeconds(); break;
        case 7: *reinterpret_cast<QString*>(_v) = _t->fileName(); break;
        case 8: *reinterpret_cast<QString*>(_v) = _t->filePath(); break;
        case 9: *reinterpret_cast<bool*>(_v) = _t->hasFile(); break;
        case 10: *reinterpret_cast<bool*>(_v) = _t->isModified(); break;
        case 11: *reinterpret_cast<QString*>(_v) = _t->lastError(); break;
        default: break;
        }
    }
}

const QMetaObject *RundownModel::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *RundownModel::qt_metacast(const char *_clname)
{
    if (!_clname) return nullptr;
    if (!strcmp(_clname, qt_staticMetaObjectStaticContent<qt_meta_tag_ZN12RundownModelE_t>.strings))
        return static_cast<void*>(this);
    return QAbstractListModel::qt_metacast(_clname);
}

int RundownModel::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QAbstractListModel::qt_metacall(_c, _id, _a);
    if (_id < 0)
        return _id;
    if (_c == QMetaObject::InvokeMetaMethod) {
        if (_id < 21)
            qt_static_metacall(this, _c, _id, _a);
        _id -= 21;
    }
    if (_c == QMetaObject::RegisterMethodArgumentMetaType) {
        if (_id < 21)
            *reinterpret_cast<QMetaType *>(_a[0]) = QMetaType();
        _id -= 21;
    }
    if (_c == QMetaObject::ReadProperty || _c == QMetaObject::WriteProperty
            || _c == QMetaObject::ResetProperty || _c == QMetaObject::BindableProperty
            || _c == QMetaObject::RegisterPropertyMetaType) {
        qt_static_metacall(this, _c, _id, _a);
        _id -= 12;
    }
    return _id;
}

// SIGNAL 0
void RundownModel::countChanged()
{
    QMetaObject::activate(this, &staticMetaObject, 0, nullptr);
}

// SIGNAL 1
void RundownModel::timingChanged()
{
    QMetaObject::activate(this, &staticMetaObject, 1, nullptr);
}

// SIGNAL 2
void RundownModel::fileChanged()
{
    QMetaObject::activate(this, &staticMetaObject, 2, nullptr);
}

// SIGNAL 3
void RundownModel::modifiedChanged()
{
    QMetaObject::activate(this, &staticMetaObject, 3, nullptr);
}

// SIGNAL 4
void RundownModel::lastErrorChanged()
{
    QMetaObject::activate(this, &staticMetaObject, 4, nullptr);
}
QT_WARNING_POP
