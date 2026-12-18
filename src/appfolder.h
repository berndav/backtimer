#pragma once

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QStandardPaths>

// Backtimer's own folder in the user's Documents (~/Documents/Backtimer): the
// default place for rundowns. main() makes sure it exists at every start; the
// first time it creates it, it also puts the example rundown in it (so
// deleting the example later doesn't bring it back).
namespace AppFolder {

inline QString path()
{
    return QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation) + QStringLiteral("/Backtimer");
}

enum Result { Existed, Created, Failed };

// Creates folder if it isn't there and copies example (e.g. a resource) into
// it, writable, under its own file name.
inline Result ensure(const QString &folder, const QString &example)
{
    if (QFileInfo(folder).isDir())
        return Existed;
    if (!QDir().mkpath(folder))
        return Failed;
    const QString target = QDir(folder).filePath(QFileInfo(example).fileName());
    if (QFile::copy(example, target)) // resources copy read-only
        QFile::setPermissions(target, QFile::permissions(target) | QFileDevice::WriteOwner);
    return Created;
}

} // namespace AppFolder
