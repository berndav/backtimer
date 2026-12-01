/****************************************************************************
** Generated QML type registration code
**
** WARNING! All changes made in this file will be lost!
*****************************************************************************/

#include <QtQml/qqml.h>
#include <QtQml/qqmlmoduleregistration.h>

#if __has_include(<rundownmodel.h>)
#  include <rundownmodel.h>
#endif
#if __has_include(<showclock.h>)
#  include <showclock.h>
#endif


#if !defined(QT_STATIC)
#define Q_QMLTYPE_EXPORT Q_DECL_EXPORT
#else
#define Q_QMLTYPE_EXPORT
#endif
Q_QMLTYPE_EXPORT void qml_register_types_Backtimer()
{
    QT_WARNING_PUSH QT_WARNING_DISABLE_DEPRECATED
    QMetaType::fromType<QAbstractItemModel *>().id();
    qmlRegisterEnum<QAbstractItemModel::LayoutChangeHint>("QAbstractItemModel::LayoutChangeHint");
    qmlRegisterEnum<QAbstractItemModel::CheckIndexOption>("QAbstractItemModel::CheckIndexOption");
    QMetaType::fromType<QAbstractListModel *>().id();
    qmlRegisterTypesAndRevisions<RundownModel>("Backtimer", 1);
    qmlRegisterTypesAndRevisions<ShowClock>("Backtimer", 1);
    QT_WARNING_POP
    qmlRegisterModule("Backtimer", 1, 0);
}

static const QQmlModuleRegistration backtimerRegistration("Backtimer", qml_register_types_Backtimer);
