#pragma once

#include <QObject>
#include <QQmlEngine>

// The user help (help/help.md, bundled as a resource) for HelpWindow.qml,
// converted to rich text with spacing around paragraphs, headings and tables
// (Qt's Markdown rendering has none).
class HelpText : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    Q_PROPERTY(QString html READ html CONSTANT)

public:
    using QObject::QObject;

    QString html() const;
};
