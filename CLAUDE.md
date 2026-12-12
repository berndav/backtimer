# Backtimer — notes for Claude

A Qt 6 C++/QML desktop app for backtiming a live TV show: an editable rundown of items with live on-air timing. The user is a broadcast operator, so the UI must be readable at a glance and hard to trigger by accident.

## Build and run

- Qt 6.5 or newer, CMake 3.21 or newer. Modules: Quick, QuickControls2, Network, Multimedia (QtQuick.Dialogs and QtCore are used from QML).
- Optional timecode inputs, off unless their SDK path is set in the CMake cache (paths are per machine, never in `CMakeLists.txt`):
  - `DECKLINK_SDK_DIR`: the DeckLink SDK's `Mac/include` folder. Needs Blackmagic Desktop Video at run time.
  - `AJA_SDK_DIR`: the AJA NTV2 SDK folder (containing `ajalibraries/`). `cmake/aja.cmake` builds `libajantv2` from source because the SDK 16 prebuilt macOS libraries are Intel-only. Needs the AJA driver at run time. macOS only for now.
  - CoreMIDI (MTC) is built on macOS automatically.
- `cmake/Info.plist.in` is the macOS bundle plist; it carries `NSMicrophoneUsageDescription`, without which LTC audio input can't get microphone permission.
- `cmake -S . -B build && cmake --build build`, or open `CMakeLists.txt` in Qt Creator. The CMake target is `appBacktimer`; the output is named `Backtimer`.
- On this Mac `cmake` is not on the PATH: build from Qt Creator (build dir `build-Backtimer-GCC-Debug/`) or use `~/Qt/Tools/CMake/CMake.app/Contents/bin/cmake`.
- Run with `./build/Backtimer [file.xml]` on Linux/Windows, or `./build/Backtimer.app/Contents/MacOS/Backtimer [file.xml]` on macOS (it builds as an app bundle). A sample is in `examples/evening_news.xml` (27:10 of items in a 30:00 slot, so the planned pad is +2:50).
- **Every new `.qml` file must be added to `QML_FILES` in `CMakeLists.txt`**, and new C++ files to `SOURCES`. Re-run CMake afterwards.
- Unit tests (Qt Test, `tests/`): `tst_timecode` (timecode maths, tracker) and `tst_tcinputs` (LTC decoder, MTC parser). Build, then `ctest --test-dir <dir>`. Add tests for any timing logic that can be made pure.
- Always build after a change. The first version of this project was written without a compiler, so treat any untested area with suspicion.

## Architecture

| File | Role |
|---|---|
| `src/rundownmodel.*` | `RundownModel` (QML name `Rundown`): QAbstractListModel of `ShowItem {number, description, seconds, bigTimer}`, plus show start/end times, totals, planned pad, per-row backtime, XML load/save, modified flag, file name |
| `src/showclock.*` | `ShowClock`: ticker aligned to each second boundary, time of day, on-air item (QPersistentModelIndex), remaining time, live pad, projected end. Transport: `start(row)`, `stop()`, `toggle(row)`, `next()`, `backup()` |
| `src/ntpclient.*` | `NtpClient` (owned by `ShowClock`, exposed as `showClock.ntp`): SNTP over UDP 123. Burst of 4 requests, then one every 64 s; the least-delay reply of the last 8 sets `offsetMs`. Polls only while `enabled` (i.e. NTP is the time source). Server in QSettings `ntp/server` (default `pool.ntp.org`, empty = off). `status`: Off/Syncing/Synced/Lost/Failed. Logs to category `backtimer.ntp`. `ShowClock::sourceNow()` = computer clock + `offsetMs`, and a new offset forces a tick |
| `src/timecode.h` | SMPTE labels ↔ frame counts (drop-frame aware), `hh:mm:ss:ff` formatting |
| `src/timecodetracker.*` | Pure TC logic with explicit ns timestamps (unit-tested): rate detection (24/25/30 from frames per second, DF flag, 1000/1001 pulldown measured over ≥10 s), lock after 3 frames in sequence, freewheel after 300 ms without a good frame, relock jumps to the input |
| `src/timecodereader.*` | `TimecodeReader` (owned by `ShowClock`, `showClock.timecode`): wraps the tracker for QML. Runs the chosen input while enabled (QSettings `tc/input`, `tc/device`, `tc/channel`; a missing device falls back to the first one without overwriting the saved choice). Logs lock/loss to `backtimer.tc`. `rateText` is "24", "25", "30 DF" or "30 NDF" |
| `src/timecodeinput.h` | `TimecodeInput` base: `devices()` (id, name, channel names), `start(device, channel)`, `stop()`, `frameDecoded(h, m, s, f, drop, startNs)` emitted from any thread with the frame's **start** time on `monoNowNs()` (steady clock shared by all threads) |
| `src/timecodeinputs.*` | Factory and list of the input types built in (values saved in settings: AudioLtc 0, MidiMtc 1, DeckLink 2, Aja 3) |
| `src/ltcdecoder.*` | Pure biphase-mark LTC decoder (unit-tested with generated audio) |
| `src/audioltcinput.*` | LTC on any audio input via Qt Multimedia (generic USB audio, TC boxes that appear as audio). Asks for microphone permission |
| `src/mtcparser.*`, `src/midimtcinput.*` | MIDI timecode: pure parser (unit-tested) and CoreMIDI input (dedicated USB TC readers / LTC-to-MTC converters that appear as USB MIDI) |
| `src/decklinkinput.*` | DeckLink: RP188 (falling back to VITC) from the video, format auto-detected |
| `src/ajainput.*` | AJA: RP188 from an SDI input or the analog LTC input, polled on its own thread. **Read-only**: never changes card settings (a playout app may share the card) |
| `src/timeutil.h` | Duration/clock parsing and formatting (shared by model and clock) |
| `src/main.cpp` | Forces the Fusion style and sets a dark QPalette, then `loadFromModule("Backtimer", "Main")` |
| `Main.qml` | Bootstrap only: creates `Rundown` (id `showRundown`) and `ShowClock` (id `showClock`) and wires the panels together |
| `Theme.qml` | Singleton for colours, mono font, spacing and the **shared column widths** |
| `Preferences.qml` | Singleton `Settings` (QtCore, category `preferences`): user-editable time-of-day colour and font per source plus the TC-lost colour, defaults from `Theme.tod*Default` / `Theme.monoFont` / `Theme.segmentFont`. Edited in `PreferencesDialog.qml` (Edit > Preferences…, with `ColorRow.qml` and `TimecodeInputSettings.qml`), which also sets the timecode input and the NTP server |
| `help/help.md`, `src/helptext.*`, `HelpWindow.qml` | User help (Help > Backtimer Help, standard help shortcut). The Markdown is bundled as a resource; `HelpText` (QML singleton) converts it to rich text with paragraph/heading/table spacing, shown in a separate non-modal window. **Update `help/help.md` whenever user-visible behaviour, shortcuts or preferences change** |

QML module URI is `Backtimer`. QML files live at the project root, C++ in `src/`.

### Window layout, top to bottom

1. `BigTimerPanel` (TimingBox always gets its full implicit width; the countdown and pad panels share the rest, preferred 420 px, minimum 200 px, and the pad caption shrinks to fit): large countdown on the left (only while the on-air item has Big timer ticked; otherwise a placeholder box keeps the space), `TimingBox` in the middle, `PadDisplay` on the right.
   - **Time source**: `TimeOfDayBlock` has a selector (System / NTP / TC, `Qt.NoFocus`) on the "TIME OF DAY" label line, right-aligned above the digits, bound to `ShowClock::timeSource` (saved as QSettings `clock/source`). The time of day is drawn white / yellow / LCD green by default, editable in Preferences. A short status just left of the selector shows the NTP offset or state; TC: shown as `hh:mm:ss:ff` (colon before frames even in DF) in the bundled seven-segment font (`fonts/DSEG7Classic-Bold.ttf`, OFL, `Theme.segmentFont`) with unlit "8" segments behind; red while lost (freewheeling) or before the first lock, and the status line shows the rate, "TC LOST" or "no TC input". Before the first lock the computer clock is used, with `--` for frames. Colours and fonts per source are in Preferences.
   - `TimingBox` is a ColumnLayout of two RowLayouts: Show start (`TimeField`) beside the time of day (`TimeOfDayBlock`), then Show end beside "Time to show" / "Time to end". In each row the left item is anchored left and the right item right (filler between, tops aligned so the captions line up), so the columns line up. The source selector is only as wide as "System" (`ComboBox.WidestText`), and each time-of-day font is scaled (TextMetrics) so its digits match the System font's height at 30 px; the digit row keeps the System font's line height and baseline, so switching source never moves anything. Time to show/end uses 26 px digits like show start/end. The status text beside the selector has a fixed width (widest possible text, via FontMetrics) so status changes never resize anything. The time-to clock follows the wall clock (`ShowClock::timeToMode` / `timeToText`). After the show's end it shows "Time past end" in red, counting up with no sign, while the rundown is still running, and is blank once it has stopped.
2. `CurrentItemBar`: the on-air item on its own line, aligned to the list columns, with live remaining time.
3. `RundownView`: `RundownHeader` + `ListView` of `RundownDelegate` + edit buttons (Add, Insert Above, Delete, Move Up/Down, Renumber).
4. `TransportBar`: Start/Stop (F5), Backup (F6), Next Item (F7).

Menus and keyboard shortcuts are in `AppMenuBar.qml`. File dialogs and the unsaved-changes prompt are in `FileActions.qml`. Both dialogs open in the folder of the last file opened or saved through one (QSettings `files/lastFolder`, Documents until first use).

## Timing rules (do not change without asking)

- **Pad** = time available minus time used. Positive = UNDER (amber, spare time to fill), negative = OVER (red), zero = ON TIME (green).
  - Not running: `(end − start) − sum of all item lengths`.
  - Running: `end − (now + max(remaining on current item, 0) + lengths of all later items)`.
- **Backtime** for a row = `end − (its length + lengths of all later items)`: the time of day that item must start to finish on time.
- **Synchronized timing**: every clock in the app turns over on the same tick as the time of day. `ShowClock` keeps one whole-second time of day (`m_now`), updated by a single-shot timer fired just after each second boundary, and works everything out from it. Start, Next and Backup snap the item's start to the **nearest** whole second of that clock (at most 0.5 s either way, and the error does not build up because each start is an absolute time of day). Don't reintroduce a separate stopwatch (`QElapsedTimer`) for item timing.
- **Remaining** = item length − whole seconds since its snapped start (the full length shows until the snapped start is reached). It counts down, holds `00:00` for the second in which time runs out, then counts up as `+00:01`, `+00:02`… when overrunning (`h:mm:ss` from an hour up). Colour turns amber from `00:10` and red on overrun.
- An end time at or before the start time means the show crosses midnight. `ShowClock::showEnd()` picks the end date nearest to now.
- Editing the on-air item's length takes effect immediately (`RundownModel::timingChanged` forces a tick). Deleting the on-air item moves to the item now in its place and restarts its timer. Loading or New stops the clock.
- **Start** begins from the selected row. **Next** on the last item ends the show. **Backup** goes to the previous item and restarts it from its full length (on the first item it restarts that item).

## Time entry (deliberate UX decision)

`DigitEntryField.qml` is used for item lengths and for show start/end. It has two modes.

**Section mode** is entered by clicking on the hh, mm or ss digits, or by tabbing into the field. The section is shown as the text selection (`Theme.editing` background). Typing changes only that section: each digit enters at its right and pushes its most significant digit out (`30`, type `4` → `04`, type `5` → `45`). Backspace shifts the section right (`45` → `04`); Delete sets it to `00`.

**Calculator mode** is entered only by clicking to the right of the last seconds digit (the `Theme.calcZone` padding), or Right from the seconds section. Digits enter at the right of the whole value and push earlier digits left across the colons: typing `1`, `1`, `0` shows `00:01`, `00:11`, `01:10`. The first digit typed replaces the old value; Backspace removes the rightmost digit, Delete clears to zero.

In both modes:

- Overflowing fields are normalised on commit, in C++ (`TimeUtil::parseFields`): `00:70` commits as `01:10`, `17:70:00` as 18:10:00.
- Enter or focus-out commits, Esc cancels. Uncommitted text is drawn in `Theme.editing` (blue).
- Up/Down, the ▲▼ buttons (hold to repeat) or the mouse wheel step the current section, carrying into the next one. From calculator mode they switch to section mode on `defaultSection` (lengths: ss; start/end: mm). The wheel works only while the field has focus, so scrolling the rundown can never change a value. Lengths clamp at 0 and 23:59:59; start/end (`wrapDay`) wrap round midnight.
- Left/Right move between sections.
- The ▲▼ buttons are always shown on start/end, and on a length only while its row is selected. They use `Qt.NoFocus` and give the field focus before stepping.
- All key presses are handled in `Keys.onPressed` so the TextInput never edits text itself.

**Tab order**: Tab moves hh → mm → ss within a field, then to the next field: Show start → Show end → each item length down the rundown → back to Show start. Shift+Tab goes the opposite way and enters a field on its seconds. Tab from a time field skips the number and description cells. Each `DigitEntryField` emits `tabbedOut(forward)` past its last (or first) section and has `enter(forward)`; `TimingBox`, `BigTimerPanel` and `RundownView` pass these up and `Main.qml` joins the two ends.

Lengths: `minDigits 4` (mm:ss), up to 6 digits (h:mm:ss). The model shows and saves lengths as `mm:ss` under an hour and `h:mm:ss` from an hour up (`TimeUtil::formatLength`), so 75 minutes is `1:15:00`. Start/end: 6 digits, must be under 24 h or the old value comes back.

Implementation notes:

- `TextInput::positionToRectangle()` returns coordinates without the field's padding (`cursorRectangle` and `positionAt()` do include it), so add `leftPadding`/`topPadding` when placing anything from it.
- `TextField` emits `pressed` before its own mouse handling moves the cursor, so the section selection is applied with `Qt.callLater`.
- `focusReason` is already set when `onActiveFocusChanged` runs (Qt sends the focus event first), which is how a tab-in is told apart from a click.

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
- The top bar (`TimingBar`) was later moved into the middle of `BigTimerPanel` and renamed `TimingBox`. Slot length and items total were dropped from it (the items total is still shown under the rundown).

## QML conventions in this project

- Qt 6 imports without version numbers. Plain `import QtQuick.Controls` (no style-specific import); colour controls through `palette.*` rather than overriding `background`.
- Every user-visible string wrapped in `qsTr()`.
- `required property` for model roles in delegates. Explicit `id` references, no reliance on dynamic scope. Ids in `Main.qml` must not match child property names (for example `showRundown`, not `rundown`).
- One component per file for panels, delegates and dialogs. `Main.qml` stays a thin bootstrap.
- Use `Theme` for every colour, font and column width. The header, rows and on-air bar must share `Theme.col*` widths so their columns line up.
- Transport and edit buttons use `focusPolicy: Qt.NoFocus` so Space or Enter can't fire them by accident during a show.
