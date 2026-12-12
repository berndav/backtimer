#include "helptext.h"

#include <QColor>
#include <QFile>
#include <QFont>
#include <QTextBlock>
#include <QTextCursor>
#include <QTextDocument>
#include <QTextTable>

QString HelpText::html() const
{
    QFile file(QStringLiteral(":/help/help.md"));
    if (!file.open(QIODevice::ReadOnly))
        return tr("<h1>Help</h1><p>The help text could not be loaded.</p>");

    QTextDocument doc;
    // toHtml() writes the document font into the page, so set the size here.
    QFont font = doc.defaultFont();
    font.setPixelSize(14);
    doc.setDefaultFont(font);
    doc.setMarkdown(QString::fromUtf8(file.readAll()));

    QTextCursor cursor(&doc);
    for (QTextBlock block = doc.begin(); block.isValid(); block = block.next()) {
        QTextBlockFormat format = block.blockFormat();
        const int level = format.headingLevel();
        if (level == 1) {
            format.setBottomMargin(10);
        } else if (level == 2) {
            format.setTopMargin(22);
            format.setBottomMargin(8);
        } else if (level >= 3) {
            format.setTopMargin(14);
            format.setBottomMargin(6);
        } else if (block.textList()) {
            format.setBottomMargin(4);
        } else if (!cursor.currentTable()) {
            format.setBottomMargin(10);
        }
        cursor.setPosition(block.position());
        cursor.setBlockFormat(format);
    }

    // Space round tables and inside their cells.
    for (QTextFrame *frame : doc.rootFrame()->childFrames()) {
        if (auto *table = qobject_cast<QTextTable *>(frame)) {
            QTextTableFormat format = table->format();
            format.setCellPadding(5);
            format.setCellSpacing(0);
            format.setBorder(1);
            format.setBorderBrush(QColor(0x36, 0x3c, 0x44)); // Theme.border
            format.setBorderStyle(QTextFrameFormat::BorderStyle_Solid);
            format.setTopMargin(4);
            format.setBottomMargin(12);
            table->setFormat(format);
        }
    }

    return doc.toHtml();
}
