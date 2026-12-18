#pragma once

#include <QAbstractListModel>
#include <QList>
#include <QTime>
#include <QUrl>
#include <QtQml/qqmlregistration.h>

struct ShowItem
{
    QString number;
    QString description;
    int seconds = 0;
    bool bigTimer = false;
};

// The show rundown: an editable list of items plus the planned start/end
// times. Loads and saves XML.
class RundownModel : public QAbstractListModel
{
    Q_OBJECT
    QML_NAMED_ELEMENT(Rundown)

    Q_PROPERTY(int count READ count NOTIFY countChanged)
    Q_PROPERTY(QString totalText READ totalText NOTIFY timingChanged)
    Q_PROPERTY(QString startTime READ startTimeText NOTIFY timingChanged)
    Q_PROPERTY(QString endTime READ endTimeText NOTIFY timingChanged)
    Q_PROPERTY(QString fileName READ fileName NOTIFY fileChanged)
    Q_PROPERTY(bool hasFile READ hasFile NOTIFY fileChanged)
    Q_PROPERTY(bool modified READ isModified NOTIFY modifiedChanged)
    Q_PROPERTY(QString lastError READ lastError NOTIFY lastErrorChanged)
    // Set by a load that worked but needs a word to the user (e.g. a file from
    // a newer Backtimer); empty otherwise.
    Q_PROPERTY(QString loadWarning READ loadWarning NOTIFY lastErrorChanged)

public:
    enum Role {
        NumberRole = Qt::UserRole + 1,
        DescriptionRole,
        SecondsRole,
        LengthTextRole,
        BigTimerRole,
        BacktimeRole,
    };

    explicit RundownModel(QObject *parent = nullptr);

    // QAbstractItemModel
    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;
    bool setData(const QModelIndex &index, const QVariant &value, int role = Qt::EditRole) override;
    Qt::ItemFlags flags(const QModelIndex &index) const override;
    QHash<int, QByteArray> roleNames() const override;

    // C++ accessors
    int count() const { return int(m_items.size()); }
    const ShowItem &item(int row) const { return m_items.at(row); }
    int totalSeconds() const;
    int secondsFrom(int row) const; // sum of lengths from row to the end
    QTime startTime() const { return m_start; }
    QTime endTime() const { return m_end; }
    int showLengthSeconds() const;
    int plannedPadSeconds() const;

    QString totalText() const;
    QString startTimeText() const;
    QString endTimeText() const;
    QString fileName() const;
    QString filePath() const { return m_filePath; }
    bool hasFile() const { return !m_filePath.isEmpty(); }
    bool isModified() const { return m_modified; }
    QString lastError() const { return m_lastError; }
    QString loadWarning() const { return m_loadWarning; }

    // The rundown file format this build writes (<show version="...">).
    // Files without a version are the original format, read as version 1.
    static constexpr int FormatVersion = 1;

    // Editing
    Q_INVOKABLE int appendItem();
    Q_INVOKABLE int insertItem(int row);
    Q_INVOKABLE bool removeItem(int row);
    Q_INVOKABLE bool moveItem(int from, int to);
    Q_INVOKABLE void renumber();
    Q_INVOKABLE bool setNumber(int row, const QString &number);
    Q_INVOKABLE bool setDescription(int row, const QString &description);
    Q_INVOKABLE bool setLengthText(int row, const QString &length);
    Q_INVOKABLE bool setBigTimer(int row, bool enabled);
    Q_INVOKABLE bool setStartTime(const QString &text);
    Q_INVOKABLE bool setEndTime(const QString &text);

    // Files
    Q_INVOKABLE void newShow();
    Q_INVOKABLE bool load(const QUrl &url);
    Q_INVOKABLE bool loadFile(const QString &path);
    Q_INVOKABLE bool save();
    Q_INVOKABLE bool saveAs(const QUrl &url);

signals:
    void countChanged();
    void timingChanged();
    void fileChanged();
    void modifiedChanged();
    void lastErrorChanged();

private:
    QString backtimeText(int row) const;
    void timingsChanged();
    void setModified(bool modified);
    void setFilePath(const QString &path);
    void setError(const QString &message);
    bool writeFile(const QString &path);
    static ShowItem makeItem(const QString &number);

    QList<ShowItem> m_items;
    QTime m_start;
    QTime m_end;
    QString m_filePath;
    QString m_lastError;
    QString m_loadWarning;
    bool m_modified = false;
};
