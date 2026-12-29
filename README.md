<p align="center">
  <img src="assets/GTAndroidLink-art.png" width="640" alt="GTAndroid Link: Android phone and link symbol against a neon city sunset" />
</p>
<p align="center">
 <sub><b>Work in progress:</b> the 1.2.x line is still being tested. Just in case the game
 crashes with the mod installed, send <code>GTAndroidLink-crash.txt</code>,
 <code>GTAndroidLink.log</code> and <code>ViceHook.log</code>.</sub>
</p>

## GTAndroid Link

Your Android phone's notifications on the in-game phone in GTA 6 (GTA VI), shown
the way the game shows a text message.

GTAndroid Link is a ViceHook plugin that adds a **GTAndroid Link** app to the
in-game phone. It reads the notifications Windows already has (the ones Phone
Link mirrors from your Android phone), lists them in the app, puts a red dot on
the tile while something is unread, posts each new one as the game's own
text-message card, and brings the phone up in the player's hand with the message
on it. Replying from the game is a best effort; see [Replying](#replying).

It is built for the Xbox Series build of GTA VI (1.0.2.1) running under VODKA or
another ViceHook-compatible layer. It changes no game files.

Release notes for every version are in [CHANGELOG.md](CHANGELOG.md). This page
describes how the current version works.

## What it does

- A **GTAndroid Link** tile on the phone's home screen, after the game's own apps.
- Tabs for **All**, **WhatsApp**, **Instagram** and **Other**.
- The inbox shows one latest notification per app and sender, newest first.
  Space opens the conversation, with messages in chronological order and the
  newest at the bottom.
- The game's own **text-message card** when a notification arrives, with the
  phone coming up on the message, as the game does for an SMS.
- A red dot on the tile while there are unread notifications.
- **Mark as read** (`M`, or X / Square on a pad) and **Mark all read**: a read
  card turns darker, loses its stripe and dot and says *Read*.
- A notification **dismissed on the phone leaves the list** in game, because it
  leaves Windows' notification database.
- A **status line** with a coloured dot: Connected (green), No phone (amber) or
  No link (red), with the reason in the app and in `GTAndroidLink.log`.
- A reply box: type in the phone, press Enter, and the mod tries to send it
  through the notification's own Reply box (see [Replying](#replying)).
- **DualSense and Xbox controller support**, with an on-screen keyboard for
  replies, and **mouse** support like the game's own apps.
- A settings sheet in the app (`S`, or R3 on a pad) and a ViceMenu page
  (**ViceMenu > Plugins > GTAndroid Link**) with the same switches.

## Requirements

- GTA VI, Xbox Series build **1.0.2.1**, running under **VODKA** or another
  ViceHook-compatible layer.
- **ViceHook 0.35.0 or newer** in the mods folder. Get it from
  <https://github.com/0x000NULL/vicehook/releases>.
- **Phone Link** on Windows, linked to your Android phone, with notifications and
  banners turned on.
- Windows 10 or 11. The mod reads Windows' notification database
  (`%LOCALAPPDATA%\Microsoft\Windows\Notifications\wpndatabase.db`) through
  `winsqlite3.dll`, which Windows ships. No Android app is needed.

## Download

The [latest release](https://github.com/ChrissNeo/GTAndroid-Link/releases/latest)
carries one file, `GTAndroidLink-<version>.zip`, holding `GTAndroidLink.asi`, the
circular tile picture `GTAndroidLink-tile.png` and `mod.json` at its root and nothing
else. The same archive is also attached as the byte-identical `GTAL-<version>.zip`
for the PortWatch catalogue. Open the latest release page and take
`GTAndroidLink-<version>.zip`; the version in the name is the one the plugin's
log line and file properties state, so a report can say which build it is about.

`tools/make-dist.sh` also writes, for local use and not for the release:
`-vicehook.zip` (the plugin with `vicemod.json` and `asi/` for ViceHook's own
installer), `-manual.zip` (the plugin, the tile picture, its INI files and
`install.bat`), `-phone-icon.zip` (the tile texture as a vicerpf package, for
versions before 1.2.3) and `-source.zip`.

## Install

### With Palm or another mod manager

[Palm](https://github.com/signup098ezxs/Palm) installs a release asset whose
plugin sits at the root of the archive, which is what the release file is, and
keeps a mod up to date when it knows the mod's source. Two ways for it to know
this one:

- **Add the repository as a source**: in Palm, Settings > Mod sources, paste
  `https://github.com/ChrissNeo/GTAndroid-Link`. Install and update then come
  from this repository's releases, with Palm's checks first.
- **Install the ZIP from a local file**: drop `GTAndroidLink-<version>.zip` anywhere
  on Palm. The plugin's file states its version (`ProductVersion`), so the
  tile shows it, and once its **Change source** points at this repository,
  updates are offered the same way.

A listing that makes you download the archive by hand comes from a download
site (GTA6-Mods.io and the like), not from this repository: those sites' files
are for people, so Palm can only open the page for you. Install from the
repository instead, as above, and Palm does the download itself. Palm also
lists repositories GitHub tags as GTA VI mods (`gta6-mods`, `vicehook`);
whether this repository appears that way is decided by the topics on its
GitHub page.

### With VODKA

1. Close the game.
2. Find VODKA's mods folder: the `mods` folder next to `vodka.exe`, or
   `%LOCALAPPDATA%\VODKA\mods`.
3. Make sure `ViceHook.dll` is in it (ViceHook's own `install.bat` puts it there).
4. Copy the files into that mods folder. From the release zip that is
   `GTAndroidLink.asi` and `GTAndroidLink-tile.png`, the picture
   `[general] icon=custom` reads; the plugin writes its INI files beside itself
   on first run. The manual package carries the same files with the INIs and
   `install.bat`; drag its folder onto `install.bat`, or run it and give the
   path:

   ```bat
   install.bat "%LOCALAPPDATA%\VODKA\mods"
   ```

5. Start the game, open the phone and choose **GTAndroid Link**.

### With ViceHook's installer

ViceHook's installer wants a package shaped the way ViceHook describes. Build it
from source with `./tools/make-dist.sh` and install the `-vicehook.zip` it
writes:

```bat
install.bat -Mod C:\path\to\GTAndroidLink-<version>-vicehook.zip
```

The release zip carries `mod.json`, from which Palm reads that the mod needs
ViceHook (0.35.0 or newer) and the game build it is made for, so its check
shows what it is checking against. `GTAndroidLink.ini` and
`GTAndroidLink.manifest.ini` are written by the plugin beside itself on first
run, so a Palm install works without the manual package.

Palm shows a mod's picture from the first picture in this README, which is the
artwork above. A listing in Palm's PortWatch catalogue is a separate submission
through the [PortWatch Mods page](https://portwatch-vi.xyz/mods/); until it is
published, the repository as a source is the way to install.

## Phone Link setup

1. On the phone, install **Link to Windows** from the Play Store and link the
   phone in the Windows **Phone Link** app.
2. In Phone Link on Windows: **Settings > Features > Notifications** and turn
   notifications on. Turn on **Show notification banners** so they also appear as
   Windows toasts.
3. On the phone, **Settings > Notifications > WhatsApp** (and Instagram) and allow
   notifications. In Phone Link's notification settings, make sure the apps are
   not turned off.
4. Turn off **Do not disturb** / Focus assist on your phone while you play and keep it only on silent/vibration mode. This mod is intended to creatively bypass Windows DND in an immersive way to not distract you from the game.

If a notification never appears, send one while the game is closed and check that
it shows in the Windows notification centre. The mod reads the same list.

## Controls

### Keyboard

| Key | Action |
|---|---|
| Up / Down | Select a notification; in a thread, scroll |
| Left / Right or Tab | Change tab |
| PageUp / PageDown | Scroll the list |
| Space | Select / open the conversation |
| M | Mark the selected notification read |
| S | Open the settings sheet |
| Backspace | Back: close the sheet or conversation, then leave the app. In the reply composer it deletes text. |

### Mouse (as the game's own apps take it)

| Input | Action |
|---|---|
| Wheel | Move the selection up and down |
| Left click on a tab or a row | Select it and confirm it |
| Left click on a settings row | Select and activate that setting |
| Right click | Back |

### DualSense and Xbox controller

The app takes the pad while it is up, so the game's own phone navigation does
not also react.

| Button | Action |
|---|---|
| D-pad or left stick | Move the selection; in the reply box, move on the keyboard |
| A / Cross | Open the thread, then the reply box; in it, type the focused key |
| B / Circle | Leave the app; in the reply box, backspace |
| X / Square | Mark the selected notification read; in the reply box, send |
| Y / Triangle | Read the notification database again; in the reply box, a space |
| LB / RB or L1 / R1 | Change tab |
| Right stick click (R3) | Open the settings sheet |

The reply box shows an on-screen keyboard when it was opened with a pad: three
rows of letters and a row with **space**, **backspace**, **send** and **close**.

## The notification card

When a notification arrives the game's own text-message card comes up, the same
card an SMS shows with the game's stock contact picture, and the phone opens in
the player's hand on a page with the whole message (`open_phone=1`). Opening the
card does not silently mark the notification read; use M / X to mark it read. If the game refuses the card
while its HUD is busy, the message is shown as a corner notice instead, and
`GTAndroidLink.log` says which happened.

## The status line

The top of the app shows a coloured dot and one of:

| Status | Meaning |
|---|---|
| **Connected** (green) | Phone Link is linked to a phone and the notification database is read. "all caught up" means nothing is unread. |
| **No phone** (amber) | Phone Link is running, but no Android phone is linked to it. Link the phone and turn its notifications on. |
| **No link** (red) | Phone Link is not running on Windows, or the database could not be read. The reason is shown and written to `GTAndroidLink.log`. |

The log is beside the plugin, in the mods folder (`GTAndroidLink.log`). With
`[debug] dump=1` it also lists the database's columns and a few rows, which helps
when Windows changes the database.

## Replying

Windows has no API that lets one program answer another program's notification.
The mod uses **UI Automation** to find the notification's own Reply box, put the
text in it and press its Send button. It never presses a key on the keyboard to
do this: a keystroke goes to whichever window is in front, which while the game
runs is the game.

The order it tries, in the Auto mode:

1. The toast on screen, while it is still there.
2. The notification centre, if the player has it open.
3. The notification centre, opened by the mod through the taskbar's own
   Notification center button, and closed again after. This is what makes a
   reply possible after the toast has gone, which is most of the time.
4. The clipboard, with a status line saying so.

Whether a reply sends depends on the Windows and Phone Link versions: they decide
what the notification's controls are called and whether a Send button exists at
all. An app whose notifications do not support direct reply cannot be answered,
and the text is copied instead. Each attempt writes what it found to
`GTAndroidLink.log`, so a failure can be read there. Receiving notifications does
not depend on any of this.

`reply.mode` in `GTAndroidLink.ini`:

| Value | Meaning |
|---|---|
| `0` | Auto: toast, then the notification centre (opened if need be), then the clipboard |
| `1` | Toast only |
| `2` | Clipboard only |
| `3` | Off |

## Settings

`GTAndroidLink.ini`, beside `GTAndroidLink.asi`. The settings sheet in the app
and the ViceMenu page change the same switches. The game reads the file again
about a second after you save it.

| Section | Key | Default | Meaning |
|---|---|---|---|
| general | poll_ms | 1500 | How often to read the notification database |
| general | max_items | 60 | Notifications kept in the app |
| general | popups | 1 | Show the game's text-message card when a notification arrives |
| general | open_phone | 1 | Open the phone on the message, as the game does for an SMS |
| general | badge | 1 | Red dot on the tile |
| general | icon | default | The tile's picture: `default`, `messages`, `camera` or `custom` (see [The tile](#the-tile)) |
| filter | source | 0 | 0 social and messaging apps only, 1 every app Phone Link mirrors, 2 every Windows toast |
| filter | whatsapp | 1 | Show WhatsApp |
| filter | instagram | 1 | Show Instagram |
| filter | other | 1 | Show every other app that gets past `source` |
| reply | mode | 0 | 0 auto, 1 toast, 2 clipboard, 3 off |
| debug | dump | 0 | Log the database's columns and a few rows |

`source=0` keeps to the apps a phone's notification shade is for: WhatsApp,
Instagram, Telegram, Messages (SMS and RCS), Messenger, Snapchat, TikTok,
Discord, Signal and the like. Phone Link mirrors every app on the phone, and a
system update or a finished download is noise in a game. Set `source=1` to see
all of them, or `source=2` to see every Windows toast.

Marking a notification read changes what the mod shows, in the list and on the
tile. Windows exposes no way for one program to change another program's
notification read state, so the phone's own shade is not changed by it. A
notification dismissed on the phone, or cleared in Phone Link, leaves the
in-game list because it leaves the database.

## The tile

<p align="center"><img src="assets/GTAndroidLink-icon.svg" width="192" alt="GTAndroid Link circular phone app icon" /></p>

The game has no picture of its own for a plugin's app and shows no name for it.
By default the tile uses the game's grey placeholder, which every build has;
`[general] icon=messages` or `camera` tries one of the game's own pictures, which
can come out blank on some builds. The plugin draws the tile's name label itself,
in the game's UI font and style, so it reads like the labels of the game's apps.

To use the circular Neon City picture, leave `[general] icon=custom`.
The release zip puts `GTAndroidLink-tile.png` beside the plugin. ViceHook tries
a runtime swap into the stock placeholder, but that route is not reliable under
larp/VODKA: the game's texture handles do not behave like an ordinary loaded
texture.

For the reliable in-game tile picture, install the separate
`GTAndroidLink-<version>-phone-icon.zip` with vicerpf. It replaces the real
`app_icon_default.png` texture in `data/ttdb/ui/ttdb_ui.ttpf`. The game only
knows its existing texture names; it cannot add a new
`app_icon_gtandroidlink` texture. The default placeholder is shared by
plugin-added apps that use it, so this replacement can change those tiles too.
It does not replace native GTA app icons.

```bat
vicerpf mod install "D:\Games\GTA6" GTAndroidLink-<version>-phone-icon.zip --mods "C:\path\to\your\mods"
```

**Palm installs the ASI package, not the Vicerpf game-data package.** The
PortWatch listing currently declares only `GTAndroidLink.asi`; install the
phone-icon ZIP separately with vicerpf. Palm's manager artwork and the
in-game tile texture are separate assets and install paths.

## Troubleshooting

**The game crashes.** Since 1.2.4 a crash while the mod runs writes
`GTAndroidLink-crash.txt` beside the plugin: the exception, how far into the
plugin it was, the thread, and what it was doing. The mod cannot fix what it
cannot name, so send that file with `GTAndroidLink.log` and `ViceHook.log`, and
say what you were doing in game. If the crash note names no plugin thread and
an offset of 0, the crash happened outside the plugin's own code, which is also
worth knowing. To check the mod's part in it, take `GTAndroidLink.asi` out of
the mods folder and play again.

**Every notification on the phone shows up, not just the social apps.** Set
`[filter] source=0` (the default since 1.2.3). If your INI was written by an older
version it may still say `source=1`, which now means every app Phone Link mirrors.

**The status says "No link".** Look at the reason under the status and at
`GTAndroidLink.log`. "Phone Link is not running on Windows" means
`PhoneExperienceHost.exe` is not running: start the Phone Link app. A database
error means the mod could not read `wpndatabase.db`; the log has the message.

**The status says "No phone".** Phone Link is running, but its handler is not in
the notification database, so no Android phone is linked. Link the phone, turn on
notifications and banners, then send a test message.

**No notifications, but Phone Link shows them.** Phone Link may be showing them
inside its own window without posting Windows banners. Turn on **Show notification
banners** in Phone Link's settings. Also try `[filter] source=2`: if toasts appear
then, the app is not one `source=0` keeps, and `[debug] dump=1` shows its name in
the log.

**Mark as read looks like nothing happened.** A read card turns darker, loses its
stripe and shows *Read* beside the app name. The tile's red dot goes once nothing
is unread. It does not change the phone's own shade.

**A reply does not send.** Check the status line and `GTAndroidLink.log`.
"Copied to the clipboard" means no reply box was found on a toast or in the
notification centre. The log says whether the centre could be opened and what
was found there.

**The card shows as a corner notice instead of a text message.** The game
sometimes refuses the card while its HUD is busy; the plugin retries a few times,
then falls back, and says which happened in the log.

## How it works

1. A worker thread copies Windows' notification database with its `-wal` and
   `-shm` files, so the newest rows and the newest deletions are there, and reads
   the `Notification` table through `winsqlite3.dll`, joined with
   `NotificationHandler` for the app id. The toast's text is the XML in
   `Notification.Payload`. Phone Link toasts carry the phone app's name as their
   first line, which becomes the app. Expired rows are skipped, and a row that
   leaves the database leaves the list.
2. Each new notification becomes the game's own text-message card, and the phone
   opens in the player's hand on a page with the whole message.
3. The script thread draws the app as a ViceHook layer on the phone's screen. The
   tile is added with `phoneAppAdd` and the red dot with `phoneAppBadge`.
4. A reply runs on its own thread with UI Automation, scoped to the
   notification's own container: its Reply box, then its Send button.

The plugin reads only the notification database and Windows UI Automation. It
sends nothing anywhere and writes only its own files: `GTAndroidLink.ini`,
`GTAndroidLink.log` and, should the game crash while it runs,
`GTAndroidLink-crash.txt`.

## Build

The release has a prebuilt `GTAndroidLink.asi`. To build it yourself with Zig on
any platform:

```sh
./tools/get-sdk.sh   # once: the ViceHook SDK
./build.sh
./tools/make-dist.sh
```

Or with CMake and Visual Studio 2022 (x64) on Windows: `build.bat`. GitHub
Actions builds every push to `main` and every pull request, and publishes a
release when the version in the `VERSION` file at the root has no release yet.

The version lives in that one file. The build puts it in the plugin (its log
line, crash note and file properties), `tools/make-dist.sh` stamps it into
`mod.json`, `vicemod.json`, `portwatch.json` and the plugin manifest, and the
workflow names the release and its zips after it. To ship a fix, change the
line in `VERSION` and add a `## <version>` section to `CHANGELOG.md` (that
section becomes the release notes). A push to `main` without a new `VERSION`
builds but publishes nothing, so a fix that should reach players needs the
bump; `python3 tools/version.py check` reports it when the files disagree.

## Contributors

- **[ChrissNeo](https://github.com/ChrissNeo)** - project owner, testing,
  requirements and releases.
- **Z.ai's GLM assistant** - the original plugin through v1.1.2, the 1.2.3
  layout, filter, read-state and reply fixes, and the 1.2.4 and 1.2.8 crash
  note, version resource and Palm packaging.
- **OpenAI ChatGPT** - the v1.1.3 and v1.1.4 maintenance patches.
- **Perplexity** - the v1.1.6 to v1.2.2 phone redraw, packaging and
  notification-database work.

## License

MIT. See [LICENSE](LICENSE). ViceHook is MIT too; its SDK headers and import
library are fetched by `tools/get-sdk.sh` from
<https://github.com/0x000NULL/vicehook>.
