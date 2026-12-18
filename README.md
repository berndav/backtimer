# Backtimer

A Qt 6 / QML desktop app for backtiming a TV show.

## Build

Requires Qt 6.5 or newer (modules: Qt Quick, Qt Quick Controls, Qt Quick Dialogs) and CMake 3.21+.

```sh
cmake -S . -B build -DCMAKE_PREFIX_PATH=/path/to/Qt/6.x/<compiler>
cmake --build build
./build/Backtimer                      # or Backtimer.exe / Backtimer.app
./build/Backtimer examples/Example.rundown   # open a file at launch
```

Or open `CMakeLists.txt` in Qt Creator and press Run.

## Window layout (top to bottom)

| Area | What it shows |
|---|---|
| Large timer (left) | Big countdown for the on-air item, shown only when that item's **Big timer** box is ticked. Turns amber in the last 10 s and red when overrunning (counts up as `+mm:ss`) |
| Timing box (middle) | **Show start** over **Show end** entry fields (HH:mm:ss) on the left; time of day over **Time to show** / **Time to end** on the right; after the end, **Time past end** in red while the rundown is still running, otherwise blank |
| Pad (right) | Large pad display, amber when under, red when over, with the projected end time |
| On-air line | The current item on the same columns as the list, with live time remaining |
| Rundown | Header bar, then the editable items: number, description, length (mm:ss, or h:mm:ss from an hour up), backtime, big-timer checkbox |
| Buttons | **Start/Stop** (F5), **Backup** (F6), **Next Item** (F7) |

The window title shows the loaded file name, with `*` when there are unsaved changes.

## Timing rules

- **Pad** = time available minus time used. Positive (amber, "UNDER") means spare time to fill; negative (red, "OVER") means you need to drop time.
  - Before the show starts: `(end − start) − total of all item lengths`.
  - While running: `end − (now + time left on current item + lengths of all later items)`, so it updates live as items run long or short.
- **Backtime** for each item = the time of day it must start for the show to finish exactly at the end time (`end − lengths of this item and everything after it`).
- Shows that cross midnight are handled (an end time earlier than the start time means the next day).

## Running the show

- **Start** begins at the selected row (click a row to select it). While running it becomes **Stop**.
- **Next Item** moves on and restarts the item timer; on the last item it ends the show.
- **Backup** goes back one item and restarts its timer (on the first item it restarts it).
- The list can still be edited while on air. Changing the on-air item's length takes effect immediately; deleting it moves on to the item that takes its place.

## Editing

Click a cell to edit; **Enter** or moving focus away commits, **Esc** cancels.

Lengths and the show start/end fields use right-to-left digit entry: digits enter at the right and push earlier digits left across the colons (`1` → `00:01`, `11` → `00:11`, `110` → `01:10`). The first digit typed replaces the old value, **Backspace** removes the last digit and **Delete** clears to zero. Uncommitted entries are shown in blue. Fields that overflow are normalised on commit, so `70` (shown `00:70`) becomes `01:10`, and `177000` (shown `17:70:00`) becomes `18:10:00`. Start/end times are typed as six digits (`183000` = 18:30:00).

Edit menu / buttons: Add (Ctrl+Enter), Insert Above (Ctrl+Shift+Enter), Delete, Move Up/Down (Ctrl+Up/Down), Renumber.

## File format

```xml
<?xml version="1.0" encoding="UTF-8"?>
<show version="1" start="18:00:00" end="18:30:00">
    <item number="1" length="00:30" bigTimer="true">Opening titles</item>
    <item number="2" length="01:30" bigTimer="false">Headlines</item>
</show>
```

Files are written atomically (via `QSaveFile`), so a crash mid-save won't corrupt the existing file. Rundowns use the `.rundown` extension (XML inside; older `.xml` rundowns still open). See `examples/Example.rundown`.

## Source layout

```
src/rundownmodel.*   Item list model, backtime calculation, XML load/save
src/showclock.*      Live timing: on-air item, remaining time, live pad
src/timeutil.h       mm:ss / clock parsing and formatting
src/main.cpp         App start-up (Fusion style, dark palette)
*.qml                UI components (Main.qml wires them together)
```
