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
| F5 | Stop | Stops timing. |
| F6 | Backup | Goes back to the previous item and restarts it from its full length. On the first item, it restarts that item. |
| F7 | Next Item | Puts the next item on air. On the last item, it ends the show. |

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

The selector above the time of day chooses where the time comes from. Your choice is remembered.

- **System**: the computer's clock (white).
- **NTP**: the computer's clock corrected from a network time server (yellow). The status beside the selector shows the correction, for example **+4 ms**, or **syncing…**, **lost**, **no reply** or **no server**. Set the server in Preferences.
- **TC**: timecode from an external input (green seven-segment digits, `hh:mm:ss:ff`). The status shows the frame rate (**24**, **25**, **30 DF** or **30 NDF**) when locked.
  - **Red digits** mean the timecode has been lost and Backtimer is freewheeling, or it hasn't locked yet. Before the first lock, the computer clock is shown with **--** for frames.
  - The status shows **TC LOST** or **no TC input**.

You can change the colours and fonts in Preferences.

## Editing the rundown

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

Item lengths and the show start and end use the same kind of time field. Changes show in blue until you commit them. **Enter**, **Tab** or clicking away commits the change, and **Esc** cancels it.

### Typing into one part

Click on the hours, minutes or seconds (or Tab into the field) to select that part. Typed digits fill that part from the right. With **30** selected, typing **4** gives **04**, and then **5** gives **45**.

- **Backspace** shifts the part right (**45** → **04**). **Delete** sets it to **00**.
- **Left** and **Right** move between parts.

### Calculator entry

Click just to the right of the seconds, or press Right from the seconds. Digits then fill the whole time from the right, like a calculator. Typing **1**, **1**, **0** gives **00:01**, **00:11**, **01:10**.

- The first digit replaces the old value.
- **Backspace** removes the last digit. **Delete** clears to zero.

### Stepping

**Up**/**Down**, the ▲▼ buttons (hold to repeat) or the mouse wheel step the selected part up or down. Steps carry into the next part. The wheel only works on a field you have clicked into, so scrolling the rundown never changes a time.

### Rules

- Overflowing values are tidied up: **00:70** becomes **01:10**.
- Lengths go from 0 up to 23:59:59. They show as `mm:ss` under an hour and `h:mm:ss` from an hour up.
- Show start and end wrap round midnight when stepped. Typed values must be under 24 hours.

### Tab order

Tab moves through hours → minutes → seconds. Then it goes on to the next time field: Show start → Show end → each item length down the rundown → back to Show start. Shift+Tab goes the other way. Tab skips the number and description cells.

## Files

Rundowns are saved as XML files.

| Command | Shortcut |
|---|---|
| New | Ctrl+N (⌘N) |
| Open… | Ctrl+O (⌘O) |
| Save | Ctrl+S (⌘S) |
| Save As… | Ctrl+Shift+S (⇧⌘S) |

- Open and Save As start in the folder you last used.
- A `*` in the window title means there are unsaved changes. You'll be asked before they are lost.
- Opening a file or starting a new one stops the show clock.

## Preferences

Open it from **Edit > Preferences…** (⌘, on Mac).

- **Time of day**: the colour and font for each time source, and the colour used when timecode is lost. **Default** puts one back.
- **Timecode input**: the kind of input, the device and, if the device has several, the channel or connector. Press **Refresh** after connecting a device. The line underneath shows whether timecode is locked. The input only runs while the time source is TC.
  - **LTC on audio input**: LTC fed into any audio input, such as a USB audio interface. macOS will ask for microphone permission the first time.
  - **MIDI timecode (MTC)**: USB timecode readers and LTC-to-MTC converters that appear as MIDI devices (macOS).
  - **Blackmagic DeckLink**: timecode embedded in the SDI video (RP188, or VITC). Needs Blackmagic Desktop Video installed.
  - **AJA**: timecode embedded in the SDI video, or the card's LTC input. Needs the AJA driver. Backtimer only reads from the card and never changes its settings.
  - DeckLink and AJA only appear if this copy of Backtimer was built with their support.
- **NTP server**: the network time server used when the time source is NTP, for example `pool.ntp.org`. Leave it empty to turn NTP off.
