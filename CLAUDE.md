# Backtimer — notes for Claude

A Qt 6 C++/QML desktop app for backtiming a live TV show: an editable rundown of items with live on-air timing. The user is a broadcast operator, so the UI must be readable at a glance and hard to trigger by accident.

## Build and run

- Qt 6.5 or newer, CMake 3.21 or newer. Modules: Quick, QuickControls2 (QtQuick.Dialogs and QtCore are used from QML).
- `cmake -S . -B build && cmake --build build`, or open `CMakeLists.txt` in Qt Creator.
- Run with `./build/Backtimer [file.xml]`. A sample is in `examples/evening_news.xml` (27:10 of items in a 30:00 slot, so the planned pad is +2:50).
- **Every new `.qml` file must be added to `QML_FILES` in `CMakeLists.txt`**, and new C++ files to `SOURCES`. Re-run CMake afterwards.
- Always build after a change. The first version of this project was written without a compiler, so treat any untested area with suspicion.

## Architecture

| File | Role |
|---|---|
| `src/rundownmodel.*` | `RundownModel` (QML name `Rundown`): QAbstractListModel of `ShowItem {number, description, seconds, bigTimer}`, plus show start/end times, totals, planned pad, per-row backtime, XML load/save, modified flag, file name |
| `src/showclock.*` | `ShowClock`: 100 ms ticker, time of day, on-air item (QPersistentModelIndex), remaining time, live pad, projected end. Transport: `start(row)`, `stop()`, `toggle(row)`, `next()`, `backup()` |
| `src/timeutil.h` | Duration/clock parsing and formatting (shared by model and clock) |
| `src/main.cpp` | Forces the Fusion style and sets a dark QPalette, then `loadFromModule("Backtimer", "Main")` |
| `Main.qml` | Bootstrap only: creates `Rundown` (id `showRundown`) and `ShowClock` (id `showClock`) and wires the panels together |
| `Theme.qml` | Singleton for colours, mono font, spacing and the **shared column widths** |

QML module URI is `Backtimer`. QML files live at the project root, C++ in `src/`.

### Window layout, top to bottom

1. `TimingBar`: time of day, Show start / Show end (`TimeField`), slot length, items total. Items are spread evenly with fill spacers.
2. `BigTimerPanel`: large countdown on the left (only while the on-air item has Big timer ticked; otherwise a placeholder box keeps the space), `PadDisplay` on the right.
3. `CurrentItemBar`: the on-air item on its own line, aligned to the list columns, with live remaining time.
4. `RundownView`: `RundownHeader` + `ListView` of `RundownDelegate` + edit buttons (Add, Insert Above, Delete, Move Up/Down, Renumber).
5. `TransportBar`: Start/Stop (F5), Backup (F6), Next Item (F7).

Menus and keyboard shortcuts are in `AppMenuBar.qml`. File dialogs and the unsaved-changes prompt are in `FileActions.qml`.

## Timing rules (do not change without asking)

- **Pad** = time available minus time used. Positive = UNDER (amber, spare time to fill), negative = OVER (red), zero = ON TIME (green).
  - Not running: `(end − start) − sum of all item lengths`.
  - Running: `end − (now + max(remaining on current item, 0) + lengths of all later items)`.
- **Backtime** for a row = `end − (its length + lengths of all later items)`: the time of day that item must start to finish on time.
- **Remaining** counts down rounded up (shows 00:00 only when time is truly up), then counts up as `+mm:ss` when overrunning. Colour turns amber under 10 s and red on overrun.
- An end time at or before the start time means the show crosses midnight. `ShowClock::showEnd()` picks the end date nearest to now.
- Editing the on-air item's length takes effect immediately. Deleting the on-air item moves to the item now in its place and restarts its timer. Loading or New stops the clock.
- **Start** begins from the selected row. **Next** on the last item ends the show. **Backup** goes to the previous item and restarts it from its full length (on the first item it restarts that item).

## Time entry (deliberate UX decision)

`DigitEntryField.qml` is used for item lengths and for show start/end. It is calculator-style, right-to-left entry:

- Digits enter at the right and push earlier digits left across the colons: typing `1`, `1`, `0` shows `00:01`, `00:11`, `01:10`.
- Overflowing fields are normalised on commit, in C++ (`TimeUtil::parseFields`): `70` shows as `00:70` and commits as `01:10`. `177000` commits as 18:10:00.
- First digit typed replaces the old value. Backspace removes the rightmost digit, Delete clears to zero, Enter or focus-out commits, Esc cancels, Tab moves on (and commits).
- Lengths: `minDigits 4` (mm:ss), up to 6 digits (h:mm:ss). Start/end: 6 digits, must be under 24 h or the old value comes back.
- Uncommitted text is drawn in `Theme.editing` (blue).
- All key presses are handled in `Keys.onPressed` so the TextInput never edits text itself.

Number and description cells use `CellField.qml` (ordinary text editing, commit on Enter or focus-out, Esc reverts).

## File format

```xml
<?xml version="1.0" encoding="UTF-8"?>
<show start="18:00:00" end="18:30:00">
    <item number="1" length="00:30" bigTimer="true">Opening titles</item>
</show>
```

Read with QXmlStreamReader (unknown elements are skipped; `bigTimer` accepts true/1/yes). Written atomically with QSaveFile. Keep the format backwards-compatible: add attributes rather than renaming or removing them.

## Removed on purpose

- The "Next Up" panel was removed at the user's request. The pad took its place on the right of `BigTimerPanel`. `ShowClock` still exposes `hasNext` / `next*` properties; they are unused and can be removed.
- The pad used to be in the top bar. It was moved out so the top bar could spread its items evenly.

## QML conventions in this project

- Qt 6 imports without version numbers. Plain `import QtQuick.Controls` (no style-specific import); colour controls through `palette.*` rather than overriding `background`.
- Every user-visible string wrapped in `qsTr()`.
- `required property` for model roles in delegates. Explicit `id` references, no reliance on dynamic scope. Ids in `Main.qml` must not match child property names (for example `showRundown`, not `rundown`).
- One component per file for panels, delegates and dialogs. `Main.qml` stays a thin bootstrap.
- Use `Theme` for every colour, font and column width. The header, rows and on-air bar must share `Theme.col*` widths so their columns line up.
- Transport and edit buttons use `focusPolicy: Qt.NoFocus` so Space or Enter can't fire them by accident during a show.
