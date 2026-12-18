# Backtimer — notes for Claude

A Qt 6 C++/QML desktop app for backtiming a live TV show: an editable rundown of items with live on-air timing. The user is a broadcast operator, so the UI must be readable at a glance and hard to trigger by accident.

## Build and run

- Qt 6.5 or newer, CMake 3.21 or newer. Modules: Quick, QuickControls2, Network, Multimedia (QtQuick.Dialogs and QtCore are used from QML).
- Optional timecode inputs, off unless their SDK path is set in the CMake cache (paths are per machine, never in `CMakeLists.txt`):
  - `DECKLINK_SDK_DIR`: the DeckLink SDK's `Mac/include` folder. Needs Blackmagic Desktop Video at run time.
  - `AJA_SDK_DIR`: the AJA NTV2 SDK folder (containing `ajalibraries/`). `cmake/aja.cmake` builds `libajantv2` from source because the SDK 16 prebuilt macOS libraries are Intel-only. Needs the AJA driver at run time. macOS only for now.
  - CoreMIDI (MTC) is built on macOS automatically.
- **Icons**: `icons/Backtimer.svg` (app: black stopwatch on amber, cream face, black wedge for time left) and `icons/Rundown.svg` (document: page with rundown rows, one amber, and the same stopwatch) are the masters. The `.icns` files next to them are committed and used by the build (`MACOSX_BUNDLE_ICON_FILE`, `CFBundleTypeIconFile` / `UTTypeIconFile` in the plist). After editing an SVG run `icons/make_icns.sh` (builds the small Qt Svg renderer in `icons/tool/` into `build-icons/`, renders every size, runs `iconutil`). Finder caches icons: a changed icon may only show after a log-out.
- `cmake/Info.plist.in` is the macOS bundle plist; it carries `NSMicrophoneUsageDescription`, without which LTC audio input can't get microphone permission.
- `cmake -S . -B build && cmake --build build`, or open `CMakeLists.txt` in Qt Creator. The CMake target is `appBacktimer`; the output is named `Backtimer`.
- On this Mac `cmake` is not on the PATH: build from Qt Creator (build dir `build-Backtimer-GCC-Debug/`) or use `~/Qt/Tools/CMake/CMake.app/Contents/bin/cmake`.
- Run with `./build/Backtimer [file.rundown]` on Linux/Windows, or `./build/Backtimer.app/Contents/MacOS/Backtimer [file.rundown]` on macOS (it builds as an app bundle). A sample is in `examples/Example.rundown` (27:10 of items in a 30:00 slot, so the planned pad is +2:50).
- **Distributable app (macOS)**: configure a Release build *inside the project folder* (e.g. `build-Release/`; not under `/tmp`, which is a symlink to `/private/tmp` and breaks moc's relative include paths), then `cmake --build build-Release --target deploy`. `cmake/deploy_macos.py` runs macdeployqt on a copy in `build-Release/deploy/`, then keeps only the QML modules qmlimportscanner finds in the app's QML (plus Fusion, minus the other Controls styles), the plugins it uses (cocoa, darwin media, permissions) and the frameworks those link to, strips and ad-hoc signs it. macdeployqt alone copies every Qt module (~255 MB). **If you add a QML import, a Controls style or a plugin type, check the deployed app still runs** (and update `KEEP_PLUGINS` / `UNUSED_STYLES` there).
- **Every new `.qml` file must be added to `QML_FILES` in `CMakeLists.txt`**, and new C++ files to `SOURCES`. A QML singleton (`pragma Singleton`) must also be listed in the `set_source_files_properties(... QT_QML_SINGLETON_TYPE TRUE)` line, or it is `undefined` at run time. Re-run CMake afterwards.
- Unit tests (Qt Test, `tests/`): `tst_timecode` (timecode maths, tracker), `tst_tcinputs` (LTC decoder, MTC parser) and `tst_sessionlog` (log filtering, line format, file name). QML tests in `tests/qml/` run through `qmltestrunner` on a small copy of the QML-only files they need (`tst_digitentryfield`: single/double/triple click, typing, Enter, tooltip placement; `tests/qml/Preferences.qml` stands in for the real singleton); add a file to the copy step in `CMakeLists.txt` if a test needs it. Build, then `ctest --test-dir <dir>`. Add tests for any timing logic that can be made pure.
- Always build after a change. The first version of this project was written without a compiler, so treat any untested area with suspicion.

## Architecture

| File | Role |
|---|---|
| `src/rundownmodel.*` | `RundownModel` (QML name `Rundown`): QAbstractListModel of `ShowItem {number, description, seconds, bigTimer}`, plus show start/end times, totals, planned pad, per-row backtime, XML load/save, modified flag, file name |
| `src/showclock.*` | `ShowClock`: ticker aligned to each second boundary, time of day, on-air item (QPersistentModelIndex), remaining time, live pad, projected end. Transport: `start(row)`, `stop()`, `toggle(row)` (Start / Pause / Resume), `pause()`, `resume()`, `next()`, `backup()`. `running` = a show is in progress (also while paused); `paused` |
| `src/sessionlog.*` | `SessionLog` (QML singleton, started first thing in `main()`): one log file per session, `Backtimer yyyy-MM-dd HH.mm.ss.log` in the folder from Preferences > Files (QSettings `files/logFolder`, empty = `~/Library/Logs/Backtimer` on macOS; a new folder takes effect at once, both files point at each other). A Qt message handler appends every `backtimer.*` message and every warning (QML included) to the file, flushed per line, then calls Qt's default handler, so everything also reaches the system log (macOS: subsystem `com.backtimer.Backtimer`). Categories: `backtimer.action` (`lcAction`, everything the operator does: transport with item and time of day, every edit with old -> new, files, preferences, time source, NTP server, TC input), `backtimer.app` (`lcApp`: start, quit, errors, show stopped by a delete/load), `backtimer.ntp`, `backtimer.tc`. From QML: `SessionLog.action(text)` / `SessionLog.event(text)`. Old logs are kept (user's choice). **Log any new user action** |
| `src/keystate.*` | `KeyState` (QML singleton): `shift` property kept current by an app-wide event filter that re-reads `QGuiApplication::queryKeyboardModifiers()`, so the Start/Pause button can change face while Shift is held; `shiftNow()` for clicks |
| `src/ntpclient.*` | `NtpClient` (owned by `ShowClock`, exposed as `showClock.ntp`): SNTP over UDP 123. Burst of 4 requests, then one every 64 s; the least-delay reply of the last 8 sets `offsetMs`. Polls only while `enabled` (i.e. NTP is the time source). Server in QSettings `ntp/server` (default `pool.ntp.org`, empty = off). `status`: Off/Syncing/Synced/Lost/Failed. Logs to category `backtimer.ntp`. `ShowClock::sourceNow()` = computer clock + `offsetMs`, and a new offset forces a tick |
| `src/timecode.h` | SMPTE labels ↔ frame counts (drop-frame aware), `hh:mm:ss:ff` formatting |
| `src/timecodetracker.*` | Pure TC logic with explicit ns timestamps (unit-tested): rate detection (24/25/30 from frames per second, DF flag, 1000/1001 pulldown measured over ≥10 s), lock after 3 frames in sequence, freewheel after 300 ms without a good frame, relock jumps to the input |
| `src/timecodereader.*` | `TimecodeReader` (owned by `ShowClock`, `showClock.timecode`): wraps the tracker for QML. Runs the chosen input while enabled; devices are listed only when the input starts or Preferences opens, never at start-up (listing loads the audio/MIDI/video back ends) (QSettings `tc/input`, `tc/device`, `tc/channel`; a missing device falls back to the first one without overwriting the saved choice). Logs lock/loss to `backtimer.tc`. `rateText` is "24", "25", "30 DF" or "30 NDF" |
| `src/timecodeinput.h` | `TimecodeInput` base: `devices()` (id, name, channel names), `start(device, channel)`, `stop()`, `frameDecoded(h, m, s, f, drop, startNs)` emitted from any thread with the frame's **start** time on `monoNowNs()` (steady clock shared by all threads) |
| `src/timecodeinputs.*` | Factory and list of the input types built in (values saved in settings: AudioLtc 0, MidiMtc 1, DeckLink 2, Aja 3) |
| `src/ltcdecoder.*` | Pure biphase-mark LTC decoder (unit-tested with generated audio) |
| `src/audioltcinput.*` | LTC on any audio input via Qt Multimedia (generic USB audio, TC boxes that appear as audio). Asks for microphone permission |
| `src/mtcparser.*`, `src/midimtcinput.*` | MIDI timecode: pure parser (unit-tested) and CoreMIDI input (dedicated USB TC readers / LTC-to-MTC converters that appear as USB MIDI) |
| `src/decklinkinput.*` | DeckLink: RP188 (falling back to VITC) from the video, format auto-detected |
| `src/ajainput.*` | AJA: RP188 from an SDI input or the analog LTC input, polled on its own thread. **Read-only**: never changes card settings (a playout app may share the card) |
| `src/timeutil.h` | Duration/clock parsing and formatting (shared by model and clock) |
| `src/main.cpp` | Starts the session log, selects Qt Multimedia's `darwin` back end on macOS (so FFmpeg is never loaded or shipped), forces the Fusion style and sets a dark QPalette, then `loadFromModule("Backtimer", "Main")` |
| `Main.qml` | Bootstrap only: creates `Rundown` (id `showRundown`) and `ShowClock` (id `showClock`) and wires the panels together. `PreferencesWindow` and `HelpWindow` are in `Loader`s activated the first time they're opened, so they cost nothing at start-up |
| `Theme.qml` | Singleton for colours, mono font, spacing and the **shared column widths** |
| `Preferences.qml` | Singleton `Settings` (QtCore, category `preferences`): user-editable time-of-day colour and font per source plus the TC-lost colour, defaults from `Theme.tod*Default` / `Theme.monoFont` / `Theme.segmentFont`; also `defaultFolder` and `openInLastFolder` for the file dialogs, and `itemColourRules` (JSON list of `{prefix, background, text}`, defaults in `Theme.itemColourDefaults`: EVS-SOT light green, COMMERCIAL light cyan, dark text) with `itemColourFor(description)` (first rule whose prefix starts the description, case-insensitive, leading spaces ignored). Edited in `PreferencesWindow.qml` (Edit > Preferences…): a non-modal, movable window with a section list on the left (General: `showTooltips`; Time Source: source, timecode input via `TimecodeInputSettings.qml`, NTP server; Appearance: colours/fonts via `ColorRow.qml`; Item Colours: add/remove rules, prefix, background and text colour; Files). New sections go in its `sections` list and `StackLayout` in the same order |
| `help/help.md`, `src/helptext.*`, `HelpWindow.qml` | User help (Help > Backtimer Help, standard help shortcut). The Markdown is bundled as a resource; `HelpText` (QML singleton) converts it to rich text with paragraph/heading/table spacing, shown in a separate non-modal window. **Update `help/help.md` whenever user-visible behaviour, shortcuts or preferences change** |

QML module URI is `Backtimer`. QML files live at the project root, C++ in `src/`.

### Window layout, top to bottom

1. `BigTimerPanel` (TimingBox always gets its full implicit width; the countdown and pad panels share the rest, preferred 420 px, minimum 200 px, and the pad caption shrinks to fit): large countdown on the left (only while the on-air item has Big timer ticked; otherwise a placeholder box keeps the space), `TimingBox` in the middle, `PadDisplay` on the right.
   - **Time source**: chosen in Preferences (Source: System clock / NTP / Timecode), bound to `ShowClock::timeSource` (saved as QSettings `clock/source`). It was moved off the main screen at the user's request (no one changes it mid-show). In `TimeOfDayBlock` the "TIME OF DAY" label and the digits line up on the side set by `alignment` (left in `TimingBox`; the header row mirrors with `layoutDirection`). The time of day is drawn white / yellow / LCD green by default, editable in Preferences. A short status beside the label shows the NTP offset or state; TC: shown as `hh:mm:ss:ff` (colon before frames even in DF) in the bundled seven-segment font (`fonts/DSEG7Classic-Bold.ttf`, OFL, `Theme.segmentFont`) with unlit "8" segments behind; red while lost (freewheeling) or before the first lock, and the status line shows the rate, "TC LOST" or "no TC input". Before the first lock the computer clock is used, with `--` for frames. Colours and fonts per source are in Preferences.
   - `TimingBox` is a ColumnLayout of two RowLayouts: Show start (`TimeField`) beside Show end (caption right-aligned, `titleAlignment`), so their ▲▼ arrows line up; then the time of day (`TimeOfDayBlock`, `alignment: Qt.AlignLeft`: label and digits on the left, status after the label) beside "Time to show" / "Time to end" (right-aligned). In each row the left item is anchored left and the right item right (filler between, tops aligned so the captions line up), so the columns line up. Each time-of-day font is scaled (TextMetrics) so its digits match the System font's height at 30 px; the digit row keeps the System font's line height and baseline, so switching source never moves anything. Time to show/end uses 26 px digits like show start/end, and its caption and digits are right-aligned like the time of day (`InfoBlock.alignment`). The status text beside the label has a fixed width (widest possible text, via FontMetrics) so status changes never resize anything. The time-to clock follows the wall clock (`ShowClock::timeToMode` / `timeToText`). After the show's end it shows "Time past end" in red, counting up with no sign, while the rundown is still running, and is blank once it has stopped.
2. `CurrentItemBar`: the on-air item on its own line, aligned to the list columns, with live remaining time.
3. `RundownView`: `RundownHeader` + `ListView` of `RundownDelegate` + edit buttons (Add, Insert Above, Delete, Move Up/Down, Renumber). A row matching an item colour rule is filled with the rule's background and drawn in its text colour (cell boxes and the Big timer box a shade darker); selected shows as a 3 px blue border on such rows. The on-air row always has a 3 px red border (any row, coloured or not) plus the red bar on its left, and done rows fade toward the panel colour. `CellField` and `DigitEntryField` take `textColor` (default: dim when `dimmed`).
4. `TransportBar`: Start / Pause / Resume (F5); with Shift held the same button is Stop while running, Reset (stop and select the first item) when stopped or paused (Shift+F5, and the face and colour change while Shift is down). Backup (F6), Next Item (F7). The Show menu calls `TransportBar.primaryAction()` / `shiftAction()`. The on-air bar's badge reads PAUSED (amber) while paused.

Menus and keyboard shortcuts are in `AppMenuBar.qml`. File dialogs and the unsaved-changes prompt are in `FileActions.qml`. Both dialogs open in the folder of the last file opened or saved through one (QSettings `files/lastFolder`) if Preferences > Files > "Open in last used folder" is on (the default); otherwise, or before first use, in the default folder from Preferences (`~/Documents/Backtimer` if unset).

## Timing rules (do not change without asking)

- **Pad** = time available minus time used. Positive = UNDER (amber, spare time to fill), negative = OVER (red), zero = ON TIME (green).
  - Not running: `(end − start) − sum of all item lengths`.
  - Running: `end − (now + max(remaining on current item, 0) + lengths of all later items)`.
- **Backtime** for a row = `end − (its length + lengths of all later items)`: the time of day that item must start to finish on time.
- **Synchronized timing**: every clock in the app turns over on the same tick as the time of day. `ShowClock` keeps one whole-second time of day (`m_now`), updated by a single-shot timer fired just after each second boundary, and works everything out from it. Start, Next and Backup snap the item's start to the **nearest** whole second of that clock (at most 0.5 s either way, and the error does not build up because each start is an absolute time of day). Don't reintroduce a separate stopwatch (`QElapsedTimer`) for item timing.
- **Remaining** = item length − whole seconds since its snapped start (the full length shows until the snapped start is reached). It counts down, holds `00:00` for the second in which time runs out, then counts up as `+00:01`, `+00:02`… when overrunning (`h:mm:ss` from an hour up). Colour turns amber from `00:10` and red on overrun.
- An end time at or before the start time means the show crosses midnight. `ShowClock::showEnd()` picks the end date nearest to now.
- Editing the on-air item's length takes effect immediately (`RundownModel::timingChanged` forces a tick). Deleting the on-air item moves to the item now in its place and restarts its timer. Loading or New stops the clock.
- **Pause** (approved by the user 2026-12-16) freezes only the on-air item's remaining time (`m_pausedElapsed`, the whole seconds shown when paused). Time of day, pad and projected end keep following the wall clock, so the pad shrinks while paused (projected end counts from now). **Resume** sets the item start to the nearest whole second minus the elapsed time. Next/Backup while paused change the item and stay paused at its full length.
- **Start** begins from the selected row. **Next** on the last item ends the show. **Backup** goes to the previous item and restarts it from its full length (on the first item it restarts that item).

## Time entry (deliberate UX decision)

`DigitEntryField.qml` is used for item lengths and for show start/end. The user redesigned it on 2026-12-15 (replacing an earlier section/calculator design). How the field is entered sets the mode:

**Whole field** (`mode "all"`): Tab or Shift+Tab in, or triple-click. The whole value is selected; digits enter calculator style (first digit replaces the value, each digit enters at the right and pushes earlier ones left across the colons: `1`,`1`,`0` → `00:01`, `00:11`, `01:10`). `.` closes the part being typed (padding it to 2 digits) and moves it one place left; typing continues in ss: `1.30` → `01:30`, `1..` → `1:00:00`, `18.30.` → `18:30:00`. Typed parts are kept in `parts`; digits past `maxDigits` are ignored. Backspace removes the last digit typed (or undoes the last `.`), Delete clears to zero.

**Overwrite** (`mode "overwrite"`): single click. Editing starts at the clicked digit; each digit replaces the digit under the cursor (shown as a one-character selection) and moves right, skipping colons, and stops after the last ss digit. Backspace moves left and zeroes that digit; Delete zeroes the digit under the cursor. Left/Right move; `.` jumps to the next part.

**Part** (`mode "section"`): double-click on hh, mm or ss. Only that part changes: the first digit replaces the highlighted part (it starts from `00`: `18`, type `9` → `09`; `sectionFresh`), then each digit enters at its right and pushes its first digit out (type `5` → `95`). Entering a part again (double-click, Left/Right, `.`, an arrow) makes the next digit replace it again. Backspace shifts it right, Delete sets `00`. Left/Right or `.` move to the neighbouring part.

Everywhere:

- Overflowing fields are normalised on commit, in C++ (`TimeUtil::parseFields`): `00:70` commits as `01:10`, `17:70:00` as 18:10:00.
- Enter or focus-out commits, Esc cancels; Enter and Esc both leave the field (focus off, highlight cleared). Uncommitted text is drawn in `Theme.editing` (blue).
- Up/Down and the mouse wheel step the part being edited (part mode: that part; overwrite: the part under the cursor; otherwise `defaultSection`: lengths ss, start/end mm), carrying into the next part, and leave that part selected. The wheel works only while the field has focus, so scrolling the rundown can never change a value. Lengths clamp at 0 and 23:59:59; start/end (`wrapDay`) wrap round midnight.
- Arrows: lengths have ▲▼ on the right (`sideSpinner`, width `Theme.lengthInset`, which the header and on-air bar also use as right padding so the columns line up), shown only while the row is selected; they step ss. Start/end have ▲ above and ▼ below each part (`sectionSpinners`, drawn outside the field; `TimeField` leaves `spinHeight` of margin). Arrows use `Qt.NoFocus`, give the field focus before stepping, and repeat while held.
- Hover help is `tipText`, shown by the field's own `ToolTip` (not the attached one): only if `Preferences.showTooltips`, never while the field has focus, and placed above the field (outside the ▲ arrows) or below it if there's no room above, so it never covers the field. All hover hints use `Hint.qml` (a ToolTip, centred above its parent, gated by `Preferences.showTooltips`, with explicit colours: a ToolTip takes the system tool-tip palette, not the app palette, so it came out dark grey on macOS). **Every hint's text and the shared look (colours, font size, delay, max width) live in the `Tooltips.qml` singleton**; add new hints there. Don't use the attached `ToolTip.*`.
- All key presses are handled in `Keys.onPressed` so the TextInput never edits text itself. Clicks are read by a `TapHandler` that counts them itself (its `tapCount` stays at 1 on a TextField) and takes the digit from the click point with `positionAt()`: by the time `tapped` fires, the focus change has already moved `cursorPosition` to the end.

**Tab order**: Tab goes from field to field (no stops inside a field): Show start → Show end → then each rundown row left to right (number → description → length), row by row → back to Show start. Shift+Tab goes the opposite way. Each `DigitEntryField` and `CellField` emits `tabbedOut(forward)` on Tab/Shift+Tab and has `enter(forward)` (a `CellField` selects all its text). `RundownDelegate` chains its three fields and emits `rowTabbedOut`; `RundownView` (`enterRows`, `rowsTabbedOut`), `TimingBox` and `BigTimerPanel` pass these up and `Main.qml` joins the two ends.

Lengths: `minDigits 4` (mm:ss), up to 6 digits (h:mm:ss). The model shows and saves lengths as `mm:ss` under an hour and `h:mm:ss` from an hour up (`TimeUtil::formatLength`), so 75 minutes is `1:15:00`. Start/end: 6 digits, must be under 24 h or the old value comes back.

Implementation notes:

- `TextInput::positionToRectangle()` returns coordinates without the field's padding (`cursorRectangle` and `positionAt()` do include it), so add `leftPadding`/`topPadding` when placing anything from it.
- `TextField` emits `pressed` before its own mouse handling moves the cursor, so selections are applied with `Qt.callLater`.
- `focusReason` is already set when `onActiveFocusChanged` runs (Qt sends the focus event first), which is how a tab-in is told apart from a click.
- Properties named `left`/`right`/`range` on a Button delegate clash with FINAL base properties (load error), hence `partLeft` etc.

Number and description cells use `CellField.qml` (ordinary text editing, commit on Enter or focus-out, Esc reverts; Enter and Esc both leave the field).

## File format

Rundowns are `.rundown` files (Backtimer's own document type; XML inside). Save As adds `.rundown`; Open also accepts the older `.xml` rundowns (same contents, no `version`); Save keeps whatever file was opened.

```xml
<?xml version="1.0" encoding="UTF-8"?>
<show version="1" start="18:00:00" end="18:30:00">
    <item number="1" length="00:30" bigTimer="true">Opening titles</item>
</show>
```

Read with QXmlStreamReader (unknown elements are skipped; `bigTimer` accepts true/1/yes). Written atomically with QSaveFile. Keep the format backwards-compatible: add attributes rather than renaming or removing them. **`version`** (`RundownModel::FormatVersion`, now 1; missing = 1): bump it when a change means older Backtimers would lose information; a newer file still loads, with a warning (`loadWarning`) that saving may lose what this version doesn't know. Tests: `tst_rundownfile`.

macOS: `cmake/Info.plist.in` exports the UTI `com.backtimer.rundown` (conforms to public.xml) and claims it as Owner, so Finder shows "Backtimer Rundown" and double-click opens Backtimer. Finder sends a `QFileOpenEvent`, not an argument: `OpenRequests` (`src/openrequests.*`) turns it into `requested(path)`, and Main.qml opens it through `FileActions.openRequested()` (unsaved-changes prompt included). The document icon is `icons/Rundown.icns`.

**App folder**: `~/Documents/Backtimer` is the default folder for Open / Save As (`Preferences.appFolder`; Preferences > Files can choose another). `main()` creates it at every start if it's missing (`src/appfolder.h`), and only then copies the bundled `examples/Example.rundown` (resource `:/examples/Example.rundown`) into it, so a deleted example isn't brought back. Because the app does this itself on first launch, an installer needs nothing extra; if one is built (pkg/dmg), it may also pre-create the folder with the example, but must never overwrite an existing folder or file.

## Removed on purpose

- The "Next Up" panel was removed at the user's request. The pad took its place on the right of `BigTimerPanel`. Its `hasNext` / `next*` properties were removed in the 2026-12 cleanup, along with other properties nothing used (`projectedEndText`, `showLengthText`, NTP `delayMs`/`lastSync`, TC `nominalRate`/`dropFrame`/`pulldown`/`feedFrame`).
- The pad used to be in the top bar. It was moved out so the top bar could spread its items evenly.
- The top bar (`TimingBar`) was later moved into the middle of `BigTimerPanel` and renamed `TimingBox`. Slot length and items total were dropped from it (the items total is still shown under the rundown).

## QML conventions in this project

- Qt 6 imports without version numbers. Plain `import QtQuick.Controls` (no style-specific import); colour controls through `palette.*` rather than overriding `background`.
- Every user-visible string wrapped in `qsTr()`.
- `required property` for model roles in delegates. Explicit `id` references, no reliance on dynamic scope. Ids in `Main.qml` must not match child property names (for example `showRundown`, not `rundown`).
- One component per file for panels, delegates and dialogs. `Main.qml` stays a thin bootstrap.
- Small dim captions ("SHOW START", section titles) are `Caption.qml`; don't restyle a `Label` by hand. The countdown colour rule is `Theme.remainingColor(clock)`.
- Use `Theme` for every colour, font and column width. The header, rows and on-air bar must share `Theme.col*` widths so their columns line up.
- Transport and edit buttons use `focusPolicy: Qt.NoFocus` so Space or Enter can't fire them by accident during a show.
