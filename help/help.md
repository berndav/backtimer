# Backtimer Help

Backtimer times a live show against a rundown. You enter the show's start and end times and the length of each item. Backtimer then shows how long the current item has left, the time each item must start to finish on time, and how far over or under the show is running.

## The window

From top to bottom:

1. **Large timer** (left): a big countdown for the item on air. It only appears for items with **Big timer** ticked.
2. **Timing box** (middle): show start, show end, time of day and time to show.
3. **Pad** (right): how much time is spare or short.
4. **On-air bar**: the item on air, its length and its remaining time.
5. **Rundown**: the list of items, with buttons to edit it.
6. **Transport**: Start/Stop, Backup and Next Item.

## Running a show

| Key | Button | What it does |
|---|---|---|
| F5 | Start | Starts the show from the **selected** row. Click a row to select it. |
| F5 | Pause | Holds the on-air item's remaining time. The badge on the on-air bar reads **PAUSED**. |
| F5 | Resume | Carries on with the paused item from where it stopped. |
| Shift+F5 | Stop | (Hold Shift while the show is running.) Stops the show. |
| Shift+F5 | Reset | (Hold Shift while stopped or paused.) Stops the show and selects the first item, ready to start again. |
| F6 | Backup | Goes back to the previous item and restarts it from its full length. On the first item, it restarts that item. |
| F7 | Next Item | Puts the next item on air. On the last item, it ends the show. |

Hold **Shift** and the Start/Pause button changes to show what a click will do (**Stop** or **Reset**).

While paused, the time of day keeps running, and so does the pad: every second paused is a second less to spare. **Next** and **Backup** still work while paused; the new item waits at its full length until you resume.

The transport buttons never take keyboard focus, so Space or Enter can't press them by accident. Use the F keys or click.

Start, Next and Backup snap to the nearest whole second of the time of day. Every timer in the window turns over at the same moment as the time-of-day clock.

### Remaining time

The on-air bar and the large timer count the current item down from its length.

- From **00:10** the time turns amber.
- It holds **00:00** for one second when the time runs out.
- Then it counts up in red as an overrun: **+00:01**, **+00:02**…

You can change the length of the item on air while it runs. The new length takes effect at once.

## Pad

The pad is the time available minus the time used.

- **UNDER** (amber): time is spare and must be filled.
- **OVER** (red): too much material. Something must be dropped or shortened.
- **ON TIME** (green): exactly right.

When the show isn't running, the pad is the slot length (end − start) minus the total of all item lengths. While it runs, it is the show end minus when the rundown will now finish: now, plus what is left of the current item, plus all later items.

## Backtime

The **Backtime** column shows the time of day each item must start for the show to end on time. It is the show end minus that item's length and all the items after it.

## Timing box

- **Show start** and **Show end**: edit them like any time field (see *Entering times*). If the end is at or before the start, the show crosses midnight.
- **Time of day**: the clock everything is timed from. See *Time source*.
- **Time to show**: counts down to the show start time. Between the start and end times it becomes **Time to end**. This follows the clock, whether or not you have pressed Start. After the end time, while the rundown is still running, it shows **Time past end** in red, counting up. Once the show is stopped after its end time, it is blank.

## Time source

Choose where the time comes from with **Source** in Preferences (**Edit > Preferences…**). It isn't on the main screen, so it can't be changed by accident during a show. Your choice is remembered.

- **System clock**: the computer's clock (white).
- **NTP**: the computer's clock corrected from a network time server (yellow). The status beside the TIME OF DAY label shows the correction, for example **+4 ms**, or **syncing…**, **lost**, **no reply** or **no server**. Set the server in Preferences.
- **Timecode**: timecode from an external input (green seven-segment digits, `hh:mm:ss:ff`). The status shows the frame rate (**24**, **25**, **30 DF** or **30 NDF**) when locked.
  - **Red digits** mean the timecode has been lost and Backtimer is freewheeling, or it hasn't locked yet. Before the first lock, the computer clock is shown with **--** for frames.
  - The status shows **TC LOST** or **no TC input**.

You can change the colours and fonts in Preferences.

## Editing the rundown

Click a number or description to edit it. **Enter** (or clicking away) keeps the change and **Esc** undoes it; both leave the field.

Click a row to select it. Then use the buttons under the list or the Edit menu:

| Command | Shortcut | |
|---|---|---|
| Add | Ctrl+Return (⌘Return on Mac) | Adds an item at the end. |
| Insert Above | Ctrl+Shift+Return | Inserts an item above the selected row. |
| Delete | | Deletes the selected item. If it is on air, the item that takes its place goes on air and its timer restarts. |
| Move Up / Move Down | Ctrl+Up / Ctrl+Down | Moves the selected item. |
| Renumber | | Numbers the items 1, 2, 3… from the top. |

The **#** and **Description** cells are ordinary text. Press Enter or click away to keep a change, or Esc to undo it.

Tick **Big timer** on any item that should show the large countdown while it is on air.

The total of all item lengths is shown under the list.

## Entering times

Item lengths and the show start and end use the same kind of time field. Changes show in blue until you commit them. **Enter**, **Tab** or clicking away commits the change, and **Esc** cancels it. Enter and Esc both leave the field.

How you get into a time field decides how typing works.

### Tab in (or triple-click): type the whole time

Tab into the field, or triple-click it, and the whole time is highlighted. Type digits and they fill the time from the right, like a calculator. Typing **1**, **1**, **0** gives **00:01**, **00:11**, **01:10**. The first digit replaces the old value.

- **.** (full stop) moves what you have typed one part to the left and carries on in the seconds. **1.30** gives **01:30**; **1..** gives **1:00:00**; **18.30.** gives **18:30:00**.
- **Backspace** removes the last digit (or the last full stop). **Delete** clears to zero.

### Click: overwrite from there

A single click puts you on the digit you clicked, which is highlighted. Each digit you type replaces it and moves to the next, skipping the colons, and stops after the last seconds digit.

- **Left** and **Right** move along. **.** jumps to the next part.
- **Backspace** moves back and sets that digit to 0. **Delete** sets the highlighted digit to 0.

### Double-click: type into one part

Double-click the hours, minutes or seconds to change only that part. The first digit you type replaces it, and the next fill it from the right: with **18** selected, typing **9** gives **09**, then **5** gives **95**.

- **Backspace** shifts the part right (**45** → **04**). **Delete** sets it to **00**.
- **Left**, **Right** or **.** move to the next part.

### Stepping

- Item lengths have ▲▼ arrows on the right (shown when the row is selected). They step the seconds, carrying into the minutes and hours.
- Show start and end have a ▲ above and a ▼ below the hours, minutes and seconds. Each steps its own part.
- Hold an arrow to repeat.
- **Up**/**Down** and the mouse wheel step the part you are editing (the seconds of a length, or the minutes of start/end, if no part is chosen). The wheel only works on a field you have clicked into, so scrolling the rundown never changes a time.

### Rules

- Overflowing values are tidied up: **00:70** becomes **01:10**.
- Lengths go from 0 up to 23:59:59. They show as `mm:ss` under an hour and `h:mm:ss` from an hour up.
- Show start and end wrap round midnight when stepped. Typed values must be under 24 hours.

### Tab order

Tab goes from field to field: Show start → Show end → then along each rundown row (number → description → length), row by row down the rundown → back to Show start. Shift+Tab goes the other way. Tabbing into a number or description selects its text, so typing replaces it.

## Files

Rundowns are saved as XML files.

| Command | Shortcut |
|---|---|
| New | Ctrl+N (⌘N) |
| Open… | Ctrl+O (⌘O) |
| Save | Ctrl+S (⌘S) |
| Save As… | Ctrl+Shift+S (⇧⌘S) |

- Open and Save As start in the folder you last used, or in the default folder (see *Preferences > Files*).
- A `*` in the window title means there are unsaved changes. You'll be asked before they are lost.
- Opening a file or starting a new one stops the show clock.

## Session log

Backtimer keeps a log of each session, from start-up to quit: every transport key, every edit (with the old and new value), files opened and saved, preference changes, and clock events such as NTP sync or timecode lock and loss. Each line has the computer's date and time to the millisecond; transport lines also give the show's time of day and its source.

- One file per session, named after the time it started, for example `Backtimer 2026-12-16 18.02.13.log`.
- By default the files are in `~/Library/Logs/Backtimer`, which Console.app lists under **Log Reports**. Choose another folder in **Preferences > Files**.
- Old logs are kept; delete them yourself when you no longer need them.
- The same messages also go to the macOS system log. In Console.app, search for `subsystem:com.backtimer.Backtimer`.

## Preferences

Open it from **Edit > Preferences…** (⌘, on Mac). It opens in its own window, which you can move aside and leave open during a show. Choose a section from the list on the left. Changes take effect at once. Esc closes the window.

### General

- **Style**: the look of buttons, lists and fields. **Fusion** is the default and the one Backtimer was designed with; **Basic** also keeps Backtimer's colours. **Material**, **Universal** and **Imagine** are there to try, but they bring their own colours, so the Start/Pause button, fields and item colours may look wrong or be hard to read. A new style is used from the next start; **Restart Now** restarts straight away (you're asked to save any changes first, and it can't be used while the show is running). The open rundown is reopened.
- **Show tooltips**: the hints that appear when the mouse rests on a time field or button. A hint is never shown over a time field you are typing in.

### Time Source

- **Source**: where the time of day comes from: System clock, NTP or Timecode (see *Time source*).
- **Timecode input**: the kind of input, the device and, if the device has several, the channel or connector. Press **Refresh** after connecting a device. The line underneath shows whether timecode is locked. The input only runs while the time source is Timecode.
  - **LTC on audio input**: LTC fed into any audio input, such as a USB audio interface. macOS will ask for microphone permission the first time.
  - **MIDI timecode (MTC)**: USB timecode readers and LTC-to-MTC converters that appear as MIDI devices (macOS).
  - **Blackmagic DeckLink**: timecode embedded in the SDI video (RP188, or VITC). Needs Blackmagic Desktop Video installed.
  - **AJA**: timecode embedded in the SDI video, or the card's LTC input. Needs the AJA driver. Backtimer only reads from the card and never changes its settings.
  - DeckLink and AJA only appear if this copy of Backtimer was built with their support.
- **NTP server**: the network time server used when the time source is NTP, for example `pool.ntp.org`. Leave it empty to turn NTP off.

### Appearance

- **Time of day**: the colour and font for each time source, and the colour used when timecode is lost. **Default** puts one back.

### Item Colours

Colour rundown items by how their description starts. An item whose description starts with **EVS-SOT** is light green, and one starting with **COMMERCIAL** is light cyan, with dark text. Upper or lower case doesn't matter.

- **Starts with**: the text to look for at the start of the description.
- **Background…** and **Text…** choose the row's colours. The sample shows how a row will look.
- **Add** adds a rule, **Remove** deletes one, and **Defaults** puts back the two standard rules.
- If more than one rule matches, the first in the list is used.

A coloured row keeps its colour when it is selected (blue border) or on air. The item on air always has a red border and a red bar on its left. Items already done fade.

### Files

- **Default folder**: where Open and Save As start. **Choose…** picks a folder; **Default** goes back to Documents.
- **Open in last used folder**: when ticked (the default), Open and Save As start in the folder you last used, and in the default folder until you have opened or saved a file. When unticked, they always start in the default folder.
- **Session log**: the folder for session logs. **Choose…** picks one, **Default** goes back to `~/Library/Logs/Backtimer`, and **Show** opens the folder in Finder. A new folder takes effect at once. The line underneath shows this session's file.
