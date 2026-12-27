<p align="center">
  <img src="assets/GTAndroidLink-icon.svg" width="128" alt="GTAndroid Link icon" />
</p>


# GTAndroid Link

![GTAndroid Link](assets/GTAndroidLink-banner.png)

Your Android phone's notifications on the in-game phone in GTA 6 (GTA VI),
shown the way the game shows a text message, with a best-effort reply.

GTAndroid Link adds a **GTAndroid Link** app to the in-game phone. It reads the
notifications Windows already has (the ones Phone Link mirrors from your Android
phone), shows them in the app, puts a red dot on the tile when something is
unread, posts each one as the game's own text-message card and brings the phone
up in the player's hand with the message on it, and lets you answer from the
game.

It is a ViceHook plugin for the Xbox Series build of GTA VI (1.0.2.1) running
under VODKA 0.9.2, larp, darner or another compatibility layer. It changes no
game files.

## What's new in 1.2.2

- **Text stays on the screen.** The game reports text narrower than it draws it,
  so the last version's margin was not enough and the phone cut the ends off
  titles, values and the hint line. Layout widths are now the larger of the
  reported width and a per-character estimate.
- **The header has columns** instead of placing the status after the state
  label was measured, which is what put "Connected" on top of "all caught up".
- **A notification opens as a thread.** Enter shows the whole message in a
  bubble, the way the game's own messages app does, with Up and Down to scroll a
  long one, Enter to reply and Esc to go back. Rows carry a round app badge and
  two lines of the message.

## What's new in 1.2.0

- **Dismissing a notification on the phone clears it in game.** The list used to
  prune only ids at or below the newest one still in the database, so the newest
  notification - the one you are most likely to dismiss - could never go. An id
  that the database handed over and then stopped handing over is what a
  dismissal looks like from this side, and that is what removes it now.
- **Bigger, clearer text.** Senders and message text are larger, and read and
  unread notifications are further apart in colour, so the difference shows at
  phone size.
- **Nothing is cut off at the right edge.** Text is measured with a margin
  because the game draws it slightly wider than it measures, and the content
  margin clears the phone's frame.
- **Solid cards and a real settings sheet.** Cards no longer let the game show
  through, and the sheet no longer puts the header behind its own title.
- **A rounded icon and a wide banner**, cut from one artwork by
  `tools/render-icons.sh` with Pillow, so the build needs no librsvg. The banner
  is there for Palm, which reads a mod's picture from the README.

## What's new in 1.1.6

- **A new look.** The app is drawn in the game's own language now: a plum
  gradient with the accent burning in at the top, glass cards with a hairline
  edge, one hot-pink accent, tab pills, and a status pill measured around its
  own text. Every label is measured before it is placed, so the header, the
  timestamps, the unread dots and the status line can no longer land on top of
  each other.
- **Replies send.** Replying no longer presses keys on the keyboard. A
  keystroke goes to whichever window Windows has in front, which while the game
  runs is the game: the Enter meant for a Send button opened the game's phone
  menu instead, and the reply never left. UI Automation now presses the
  notification's own Send button, keeps trying while a toast animates in, and
  falls back to the clipboard only when the app really has no reply box. Text is
  matched with whitespace folded, and when no text matches but the screen holds
  exactly one reply box, that box is used rather than giving up. Each attempt
  writes what it found to `GTAndroidLink.log`, so a failure can be read there.
- **The screen is legible on the phone.** The phone draws this layer well below
  its own 512 by 1024 size, so 0.03 text arrives a few pixels high. Type is
  larger throughout, cards sit on stronger fills, the status label no longer
  shares its row with bars, and the settings sheet draws its selected row as a
  filled accent band with dark text instead of dark text on dark glass.
- **Dismissing on the phone clears it here.** The reader only ever added
  notifications, so one swiped away on the phone stayed in the list for good. A
  notification whose id is gone from Windows' database is now dropped from the
  list, from its popup and from the remembered set.
- **A click acts on the row under it.** Clicking the list confirmed whatever row
  happened to be selected, which looked like nothing happening when that was a
  different row. A click now picks the tab or the row under the pointer first.
- **Mark as read shows.** The state is drawn now (the card dims, the dot and the
  accent stripe go) and the tile's red dot follows at once instead of on the
  next poll. Windows gives no way for another program to change a notification's
  read state, so the phone's own shade is not changed by it.
- **One release file, and Palm installs it.** The release used to publish five
  ZIPs, and Palm picks one of them by scoring filenames; the plugin also sat in
  an `asi/` folder, which Palm does not read as a plugin folder, so the install
  put the file somewhere the game never loads. The release now carries a single
  `GTAndroidLink-1.1.6.zip` holding `GTAndroidLink.asi` at its root, which Palm
  reads as a native mod and installs as one. Nothing else is published, so there
  is nothing to choose wrong.
- **Versions agree.** `GTAndroidLink.manifest.ini` and the startup log line both
  said 1.1.3 while everything else said 1.1.4. They say 1.1.6 with the rest.

## What's new in 1.1.4

- **Windows notification schema.** The reader checks
  `Notification.Type` for toast records rather than treating
  `NotificationHandler.HandlerType` (for example `app:desktop` or
  `app:immersive`) as a toast flag. Its database join also supports the common
  Windows schema, where `NotificationHandler.SecondaryId` is absent.
- **Palm release asset selection.** Palm ranks GitHub release assets by
  filename. With multiple ZIPs in one release, the generic manual and optional
  phone-icon archives could tie with the manager package and be recommended
  first. The build now adds a byte-identical `-vodka.zip` alias so Palm
  consistently picks the manager package. The canonical ZIP name and the
  separate manual and phone-icon downloads remain unchanged.

## What's new in 1.1.3

- **Notification-card handoff.** The app no longer clears its own phone layer
  while ViceHook is showing the notification card. Selecting another phone
  item or closing the phone returns control cleanly to the phone UI.
- **Mark as read.** `M` (or `X` / Square on a pad) marks the selected
  notification read, opening its in-game text card marks it read too, and
  replying marks it read. The settings sheet and ViceMenu page both offer
  *Mark all read*, with feedback when there was nothing unread.
- **Settings and mouse input.** The settings sheet supports the mouse wheel and
  clicking a row, not just keyboard/controller selection. Manual refresh wakes
  the database reader instead of doing SQLite work on the game thread.

## What's new in 1.1.2

- **The category in the notification.** A card reads
  `WhatsApp — John: See you at 8?`: the phone app that sent it as the sender,
  and `Sender: message` as the text. Phone Link toasts (WhatsApp, Messages,
  SMS, ...) have their phone app peeled off as the category.
- **The reply goes to the right conversation.** The reply box and its Send
  button are found inside the notification's own container. In the notification
  centre the notification's Reply button opens the box before the text is typed
  and sent; if that is unavailable, the text is copied to the clipboard.
- **Like an in-game SMS.** The notification uses the game's own text-message
  card with its stock contact picture, and the phone opens in the player's hand
  on the message page (`[general] open_phone=1`).
- **A modern look.** The app's screen was redrawn with rounded cards, a status
  bar and signal indicator, tab pills, a scroll bar, and a message page.



## What it does

- A **GTAndroid Link** tile on the phone's home screen, after the game's own apps.
- Tabs for **All**, **WhatsApp**, **Instagram** and **Other**.
- Category, sender, message preview and time for each notification, newest first.
- The game's own **text-message card** when a notification arrives, with the
  phone coming up on the message, as the game does for an SMS.
- A red dot on the tile while there are unread notifications.
- A **status line with a signal icon and a coloured dot**: Connected (green),
  Not connected to the phone (amber), or Not connected to Windows Link (red).
  When the link is not up, the reason is shown in the app and written to
  `GTAndroidLink.log`.
- A reply box: type in the phone, press Enter, and the mod answers through the
  notification's own Reply box (see [Replying](#replying)).
- **DualSense and Xbox controller support**: navigate the app, open a reply and
  type on an on-screen keyboard with the d-pad or the left stick (see
  [Controls](#controls)).
- **Mouse support**, like the game's own apps: wheel, click, right click.
- A ViceMenu page (**ViceMenu > Plugins > GTAndroid Link**) with the status, a
  test card, a test notification and the settings.

## Requirements

- GTA VI, Xbox Series build **1.0.2.1**, running under **VODKA 0.9.2** or another
  ViceHook-compatible layer.
- **ViceHook 0.35.0 or newer** in the same mods folder. VODKA loads it from there.
  Get it from <https://github.com/0x000NULL/vicehook/releases>.
- **Phone Link** on Windows, linked to your Android phone, with notifications and
  banners turned on.
- Windows 10 or 11. The mod reads Windows' own notification database
  (`%LOCALAPPDATA%\Microsoft\Windows\Notifications\wpndatabase.db`) through
  `winsqlite3.dll`, which Windows ships. No Android app is needed.

## Download

The release carries one file. `GTAndroidLink-1.1.6.zip` holds
`GTAndroidLink.asi` at its root and nothing else: a plugin at the root of an
archive is what Palm reads as a native mod, so it installs and loads, and with a
single asset there is nothing for Palm to pick between.

| Package | What it is | GitHub release |
|---|---|---|
| `GTAndroidLink-1.1.6.zip` | **The plugin.** Palm installs it; unzip it into a mods folder by hand if you prefer. | [download](https://github.com/ChrissNeo/GTAndroid-Link/releases/download/v1.1.6/GTAndroidLink-1.1.6.zip) |

`tools/make-dist.sh` also writes, for local use and not for the release:
`GTAndroidLink-1.1.6-vicehook.zip` (the same plugin wrapped with `vicemod.json`
and `asi/` for ViceHook's own installer), `-manual.zip` (the plugin with its INI
files and `install.bat`), `-phone-icon.zip` (the optional vicerpf tile texture)
and `-source.zip`.

### Listing it in Palm's PortWatch source

The repository and mod-manager ZIP include `portwatch.json` for PortWatch
project metadata and `mod.json` for Palm's compatibility checks. Those files
do not bypass catalogue review. To request a listing, submit the public
repository or release URL, the mod version, the tested game/runner build and
reproducible test notes through the [PortWatch Mods page](https://portwatchvi.com/mods).
The [Creator Desk](https://portwatchvi.com/creators) handles corrections and
updates to an existing listing. PortWatch reviews and publishes catalogue
changes; Palm then picks up the listing from its public feed.

Until the listing is published, add this GitHub repository as a source in Palm
or install the standard ZIP directly.


## Install

### Upgrading from an older version

Take the old `GTAndroidLink.asi` (or the previous GTAndroid Link files) out of the mods
folder first. `GTAndroidLink.ini` keeps your changes; the new keys
(`open_phone`, `icon`) are added with their defaults when missing.

### With VODKA

1. Close the game.
2. Find VODKA's mods folder: the `mods` folder next to `vodka.exe`, or
   `%LOCALAPPDATA%\VODKA\mods`.
3. Make sure `ViceHook.dll` is in it (ViceHook's own `install.bat` puts it there).
4. Copy `GTAndroidLink.asi`, `GTAndroidLink.manifest.ini` and `GTAndroidLink.ini`
   into that mods folder. You can drag the folder onto `install.bat`, or run it
   and give the path:

   ```bat
   install.bat "%LOCALAPPDATA%\VODKA\mods"
   ```

5. Start the game, open the phone and choose **GTAndroid Link**.

### With ViceHook's installer

ViceHook's installer wants a package shaped the way ViceHook describes, which a
release file holding one plugin cannot be. Build that package from source with
`./tools/make-dist.sh` and install `dist/GTAndroidLink-1.1.6-vicehook.zip`:

```bat
install.bat -Mod C:\path\to\GTAndroidLink-1.1.6-vicehook.zip
```

That copies `GTAndroidLink.asi` into every mods folder the installer finds. The
plugin writes its own `GTAndroidLink.ini` beside itself.

### Palm and other mod managers

Install `GTAndroidLink-1.1.6.zip`, from the release or from a local file; it is
the one file Palm is given. It is also what the repository source in Palm
recommends, since it is the only asset in the release.

See [Listing it in Palm's PortWatch source](#listing-it-in-palms-portwatch-source)
for the actual submission route. Palm reads the central published catalogue,
not files named inside this repository.


## Phone Link setup

1. On the phone, install **Link to Windows** from the Play Store and link the
   phone in the Windows **Phone Link** app.
2. In Phone Link on Windows: **Settings > Features > Notifications** and turn
   notifications on. Turn on **Show notification banners** so they also appear as
   Windows toasts.
3. On the phone, **Settings > Notifications > WhatsApp** (and Instagram) and allow
   notifications. In Phone Link's notification settings, make sure the apps are
   not turned off.
4. Turn off **Do not disturb** / Focus assist while you play, or Windows will not
   show the banners the mod reads.

If a notification never appears, send one while the game is closed and check that
it shows in the Windows notification centre. The mod reads the same list.

## Controls

### Keyboard

| Key | Action |
|---|---|
| Up / Down | Select a notification |
| Left / Right or Tab | Change tab |
| PageUp / PageDown | Scroll the list |
| Enter | Open the reply box |
| M | Mark the selected notification read |
| S | Open the settings sheet |
| Esc | Close the sheet or the reply box, then leave the app |

### Mouse (as the game's own apps take it)

| Input | Action |
|---|---|
| Wheel | Move the selection up and down |
| Left click on a settings row | Select and activate that setting |
| Left click in the notification list | Confirm the selected row (open reply) |
| Right click | Back (close the sheet or reply box, then leave the app) |

The notification list uses the current keyboard/controller selection. In the
settings sheet, clicking a row selects and activates that row.


### DualSense and Xbox controller

The app takes the pad while it is up, so the game's own phone navigation does
not also react.

| Button | Action |
|---|---|
| D-pad or left stick | Move the selection; in the reply box, move on the keyboard |
| A / Cross | Open the reply box; in it, type the focused key |
| B / Circle | Leave the app; in the reply box, backspace |
| X / Square | Mark the selected notification read; in the reply box, send |
| Y / Triangle | Read the notification database again; in the reply box, a space |
| LB / RB or L1 / R1 | Change tab |
| Right stick click (R3) | Open the settings sheet |

The reply box shows an on-screen keyboard when it was opened with a pad: three
rows of letters and a row with **space**, **backspace**, **send** and **close**.
Move with the d-pad or the left stick and press A / Cross.

## The notification card

When a notification arrives the game's own text-message card comes up - the
same card an SMS shows, with the game's stock contact picture - reading
`WhatsApp` and `John: See you at 8?`, and the phone opens in the player's hand
on a page with the whole message (`open_phone=1`, as the game does for its own
texts). Opening the card marks that notification read in GTAndroid Link.
Choose another phone item or close the phone to return to the phone UI. The
plugin leaves the card-owned layer alone while it is displayed. If the game
refuses the card (the HUD can be busy), the message is shown as a corner notice
instead, and `GTAndroidLink.log` says which happened.


## The status line

The top of the app shows a signal icon (four bars), a coloured dot and one of:

| Status | Meaning |
|---|---|
| **Connected** (green) | Phone Link is linked to a phone and the notification database is read. "Waiting for the first notification" means no message has arrived yet. |
| **Not connected to the phone** (amber) | Phone Link is running, but no Android phone is linked to it. Link the phone in Phone Link and turn its notifications on. |
| **Not connected to Windows Link** (red) | Phone Link is not running on Windows, or the notification database could not be read. The reason is shown in the app and written to `GTAndroidLink.log`. |

The log is beside the plugin, in the mods folder (`GTAndroidLink.log`). It also
lists the columns the notification database has and every notification the mod
reads, which helps when Windows changes the database.

## Replying

Windows has no API that lets one program answer another program's notification.
The mod uses **UI Automation** to find the notification's own Reply box, put the
text in it and press its Send button. The search is scoped to the notification
whose text matches, so nothing around it is touched:

- On the toast: the box is filled and its Send button pressed.
- In the notification centre, when it is open: the notification's own
  **Reply** button is pressed first to open the box, then the text goes in and
  Send is pressed.
- If no reply box and Send button can be found, the text goes to the clipboard
  and the status line says so.

The mod never presses a key on the keyboard to do this. Synthetic keystrokes go
to whichever window is in front, which while the game runs is the game, so an
Enter meant for Send would open the game's phone menu and the reply would never
leave. Everything here is done through UI Automation on the notification's own
controls.

`reply.mode` in `GTAndroidLink.ini`:

| Value | Meaning |
|---|---|
| `0` | Auto: the toast on screen, then the notification centre if it is open, then the clipboard |
| `1` | Toast only |
| `2` | Clipboard only |
| `3` | Off |

Limits:

- The reply box has to exist. Apps whose notifications do not support direct reply
  cannot be answered; the mod copies the text instead.
- A toast is only on screen for a few seconds; after that the notification
  centre is used for about a second.
- A Microsoft or Phone Link update can change the notification's UI and break
  the automation until the mod is updated. Receiving notifications does not
  depend on it.

## Settings

`GTAndroidLink.ini`, beside `GTAndroidLink.asi` (the settings sheet in the app
and the ViceMenu page change the same switches):

| Section | Key | Default | Meaning |
|---|---|---|---|
| general | poll_ms | 1500 | How often to read the notification database |
| general | max_items | 60 | Notifications kept in the app |
| general | popups | 1 | Show the game's text-message card when a notification arrives |
| general | open_phone | 1 | Open the phone on the message, as the game does for an SMS |
| general | badge | 1 | Red dot on the tile |
| general | icon | default | The tile's picture: `default`, `messages`, `camera` or `custom` |
| filter | source | 1 | 0 Phone Link only, 1 Phone Link + WhatsApp/Instagram, 2 all toasts |
| filter | whatsapp | 1 | Show WhatsApp |
| filter | instagram | 1 | Show Instagram |
| filter | other | 1 | Show everything else |
| reply | mode | 0 | 0 auto, 1 toast, 2 clipboard, 3 off |
| debug | dump | 0 | Log the database's columns and a few rows |

The game reads the file again about a second after you save it. The read state
is local to this plugin session: marking a message read updates the in-game
list and tile badge, but does not dismiss the Windows notification or change
Phone Link's read state.

To use the rounded GTAndroid Link tile artwork, install the separate
`GTAndroidLink-1.1.6-phone-icon.zip` with vicerpf (and its mod loader). For
example, from the folder containing the downloaded ZIP:

```bat
vicerpf mod install "D:\Games\GTA6" GTAndroidLink-1.1.6-phone-icon.zip --mods "C:\path\to\your\mods"
```

Replace the game and mods paths with your own. Then set `icon=custom` in this
INI and restart the game. The optional icon package
adds a new phone texture; it does not replace the game's shared placeholder
icon used by other apps.

## Troubleshooting

**The status says "Not connected to Windows Link".** Look at the reason under the
status and at `GTAndroidLink.log`. "Phone Link is not running on Windows" means
`PhoneExperienceHost.exe` is not running: start the Phone Link app. A database
error means the mod could not read
`%LOCALAPPDATA%\Microsoft\Windows\Notifications\wpndatabase.db`; the log has the
exact message.

**The status says "Not connected to the phone".** Phone Link is running, but its
handler is not in the notification database, so no Android phone is linked. Link
the phone in Phone Link, turn on notifications and banners, then send a test
message.

**No notifications, but Phone Link shows them.** Phone Link may be showing them
inside its own window without posting Windows banners. Turn on **Show notification
banners** in Phone Link's settings. Also try `[filter] source=2` to show every
Windows toast: if toasts appear then, Phone Link's app id is not one the filter
expects, and `[debug] dump=1` shows which id it uses in the log.

**The card shows as a corner notice instead of a text message.** The game
sometimes refuses the card while its HUD is busy; the plugin retries a few
times, then falls back. It says which happened in `GTAndroidLink.log`
("the game refused the text-message card"). The message still lands in the app.

**The tile's icon.** The tile uses the game's grey placeholder, which every
build has. `[general] icon=messages` or `camera` uses one of the game's own
pictures; on a build without them the tile comes out blank, which is why the
placeholder is the default.

**Replies do not send.** Check the status line. "No reply box found" means the
app's notification does not support direct reply. "Copied to the clipboard"
means the text is ready to paste.

**Nothing happens when a reply is sent.** The notification has to still be on
screen, or the notification centre has to be open. When neither is there, the
text is copied to the clipboard and the status line says so.

## How it works

1. A worker thread copies Windows' notification database (with its `-wal` and
   `-shm` files, so the newest rows are there) and reads the `Notification` table
   through `winsqlite3.dll`, joined with `NotificationHandler` for the app id and
   the handler type. The toast's text is the XML in `Notification.Payload`; the
   mod reads every `<text>` element of it. Phone Link toasts have the phone app
   as the first line, which becomes the category. It keeps the newest rows and
   remembers which ones it has seen.
2. Each new notification becomes the game's own text-message card
   (`hudTextCard`) with the stock contact picture, and the phone is opened in
   the player's hand on a page with the whole message.
3. The script thread draws the app as a ViceHook layer on the phone's screen.
   The tile is added with `phoneAppAdd` and the red dot with `phoneAppBadge`.
4. A reply runs on its own thread with UI Automation, scoped to the
   notification's own container: its Reply box, then its Send button, nothing
   else.

The plugin reads only the notification database and Windows UI Automation. It
sends nothing anywhere and writes only its own `GTAndroidLink.ini` and
`GTAndroidLink.log`.

## Build

The release zip has a prebuilt `GTAndroidLink.asi`. To build it yourself:

```bat
build.bat
```

That needs CMake and Visual Studio 2022 (x64). Or with Zig on any platform:

```sh
./build.sh
```

CI builds pushes to `main` and pull requests. GitHub Actions publishes the
mod-manager, manual, optional phone-icon and source zips when a new version is
pushed to `main`; pull requests are built and packaged without creating a
release. `tools/get-sdk.sh` fetches the ViceHook SDK, so no Visual Studio is
needed.


## Contributors

- **[ChrissNeo](https://github.com/ChrissNeo)** - project owner, testing,
  requirements and releases.
- **Z.ai's GLM assistant** - original plugin implementation and development
  through **v1.1.2**, including the initial GTAndroid Link release.
- **OpenAI ChatGPT** - the **v1.1.3 maintenance patch**: notification-card
  handoff, mark-as-read behavior, settings and mouse input, refresh threading,
  packaging/metadata and documentation; and the **v1.1.4 Palm asset-selection
  and Windows notification-database fixes**.

## License

MIT. See [LICENSE](LICENSE). ViceHook is MIT too; its SDK headers and import
library are fetched by `tools/get-sdk.sh` from
<https://github.com/0x000NULL/vicehook>.
