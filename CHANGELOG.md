## 1.2.10 - the fixes 1.2.9's notes described, and a version in one place

- **The release file now holds the conversation fixes.** The 1.2.9 zip was published before the grouping and phone-control changes were merged, so an install from Palm or PortWatch still had the 1.2.8 screen: one row per notification, no conversation view and no Select on the list. This release carries them. The plugin's log line and file properties say 1.2.10, so a report can name the build it is about.
- **The list holds one row per conversation.** The newest notification from each sender in each app is the row, with the time of that message and, when more than one is waiting, a count of them. Select (Space, Enter or A) opens the conversation with all of that sender's messages, newest at the bottom, as a messaging app shows it; Select again opens the reply box.
- **The game's own text card opens on the conversation too.** When a message arrives and the phone comes up on its card, the page shows the whole conversation rather than the one message, and messages that arrive while the phone is open on it are added.
- **Closing the app no longer leaks the press to the game.** The input block stayed only while the app was up, so the Back press that closed it reached the home screen on the next frame and the game acted on an item there (the Reminders card). The block now lasts until the button or key that closed the app is released, and the press that opened the app is not acted on inside it.
- **Space is Select everywhere**, as in the phone's own apps: in the list it opens a conversation, in a conversation the reply box, and in the settings sheet it changes the row. Enter does the same. Backspace and B step back one screen at a time (reply box, conversation, list, home).
- **Refresh says what it found.** "Refresh now" in the settings and Y on the pad read the database at once and then report how many notifications were read and how many are unread, or why the link is not connected, instead of a message that faded with no result. The unread count and the red dot follow a refresh at once.
- **The screen is drawn like a phone app, not a mock.** A plain dark ground, a header bar, white tabs, conversation rows with a round picture, the sender, the time and the newest message; read rows are darker and greyer. The pink and plum gradients are gone.
- **The version is in one file.** `VERSION` at the root is read by the build (the plugin's log line, crash note and file properties), by the packaging (the four manifests and the release names) and by the GitHub workflow (the release tag). To ship, change that one line and add a section here.

## 1.2.9 - phone navigation, focus tracking and app layout

- Backspace now performs the app-level Back action in the list, detail and settings screens. In the reply composer it remains the text-delete key; Escape still cancels the composer.
- Phone focus is checked against the game's current focused app every frame, so the GTAndroid Link name label is cleared when focus moves to another tile instead of relying only on optional event JSON.
- Showing a newly arrived text-message card no longer silently marks the notification read. M / X now has an unread item to act on.
- Tightened the app's safe area, widened and clipped the expanded message bubble, reduced its line pitch, and moved the footer hint up from the phone's clipped bottom edge.
- Corrected the optional Vicerpf phone-icon package to replace the real `app_icon_default.png` texture. The old package named a new texture the game cannot add. This replacement is shared by plugin tiles that use the default icon; it remains a separate Vicerpf install, not part of Palm's ASI-only package.
- Existing INI files set to `icon=default` are migrated to `custom`; the custom tile is now the default setting.
- Bumped the plugin and package metadata to 1.2.9.

## 1.2.8 - circular Neon City artwork and PortWatch asset consistency

- Replaced the generic Android-and-bell SVG with the supplied Neon City artwork. The repository/manager SVG and the phone-app SVG now use a true circular crop, matching GTA VI's native phone app icons.
- Re-rendered the in-game 128×128 tile with a transparent circular alpha mask. The README and Palm now use the original high-resolution 1024px master artwork directly, rather than a small generated preview.
- Corrected the PortWatch asset mismatch: the canonical `GTAndroidLink-1.2.8.zip` is also published as the byte-identical `GTAL-1.2.8.zip` named by `portwatch.json`. Packaging checks verify that both files match.
- Updated the plugin's displayed/crash-note version, Windows `ProductVersion`, and current install manifests to 1.2.8. No notification or UI behaviour is changed in this release.

## 1.2.6 - Neon City icon refresh and Palm version consistency

- Replaced the previous generic Android artwork with the supplied Neon City artwork.
- The build derives the repository/manager icon and the rounded, transparent-corner in-game tile from the same artwork, keeping the tile in the game's native rounded-square style.
- Bumped the plugin's Windows `ProductVersion`, `mod.json`, `vicemod.json` and PortWatch metadata together to `1.2.6`. Palm can read the installed `.asi` version from its Windows version resource, while the GitHub release tag supplies the update version.

# Changelog

## 1.2.5 - the release file 1.2.4's notes described

- **The zip carries `mod.json`, as the 1.2.4 notes said it did.** The 1.2.4
  release was published before the packaging change had landed, so its zip
  holds the plugin and the tile picture only; nothing in it is wrong - Palm
  reads the ViceHook dependency from the plugin binary itself - but the
  manifest was missing. This release carries it. The plugin's own log line
  and crash note name 1.2.5 now too.

## 1.2.4 - a crash note, and a version Palm can read off the file

- **When the game crashes, it says where.** A crash while the mod runs writes
  `GTAndroidLink-crash.txt` beside the plugin: the exception, its address, how
  far into `GTAndroidLink.asi` it was, the thread, and what that thread was
  doing at that moment. Nothing is hidden and nothing is swallowed - the game
  handles the crash exactly as it would have - but a report can now name the
  part that was running instead of only saying "the game crashed with the mod
  installed". Send that file with `GTAndroidLink.log` and `ViceHook.log`, and
  the fault can be found instead of guessed at.
- **The background reader takes its settings handed over.** The poll thread no
  longer reads the plugin's INI itself: `[debug] dump` is read with the rest of
  the settings, on the game thread, when they change, and passed to the reader
  with everything else it is given.
- **The plugin's file states its version.** `GTAndroidLink.asi` carries a
  version resource now (`ProductVersion 1.2.4`). Palm reads the version a file
  states about itself when it did not install that file, and Windows Explorer
  shows the same in the file's properties, so a copy put in the mods folder by
  hand no longer reads as versionless. The log also names the version when it
  starts, so logs from different updates can be told apart.
- **The release zip carries `mod.json`.** Palm reads it on install and knows
  from it that the mod needs ViceHook (0.35.0 or newer) and names game build
  1.0.2.1, instead of working the file out for itself; the release asset stays
  the one file, with the tile picture beside the plugin.

## 1.2.3 - a screen where nothing overlaps, the social apps only, and a reply after the toast is gone

- **Nothing is drawn on top of anything else.** The 1.2.x screen put the sender
  line and the first line of the message on the same pixels, drew the status
  message over the bottom edge of the last card, cut the status line with the
  header's hairline, and let the title's descenders touch the line under it. In
  the thread view the name and the "app, time" line overlapped the same way.
  Every row now has its own band: app and time, then the sender, then two lines
  of the message that end inside the card; the status message sits below the
  list; the hairline sits below the status text. The mouse hit-test uses the
  row pitch the screen is drawn with, so a click lands on the row it is on.
- **Mark as read shows.** A read card is visibly darker than an unread one, loses
  its accent stripe and dot, and says *Read* beside the app name. Before, read
  and unread differed by a shade of fill, which read as nothing happening.
- **The social and messaging apps only, by default.** Phone Link mirrors every
  app on the phone, and the 1.2.x reader let all of them through, so a system
  update or a finished download came up as a card in the middle of a game. The
  app's name is now taken from the toast's first line, where the phone puts it,
  instead of "Phone Link" for all of them; a toast whose words name one of
  these apps counts as well, so WhatsApp still comes through when the reader
  does not recognise Phone Link's handler on a Windows build; and
  `[filter] source=0` keeps to WhatsApp, Instagram, Telegram, Messages,
  Messenger, Snapchat, TikTok, Discord, Signal and the like. `source=1` shows
  every app Phone Link mirrors and `source=2` every Windows toast.
  **`source` has changed meaning:** an INI from an older version that says
  `source=1` now shows every phone app; set it to 0 for the social apps only.
  With `[debug] dump=1` the log names the apps that were kept off the phone.
- **A reply after the toast is gone.** A toast is on screen for a few seconds,
  and by the time the player has read it on the phone and typed an answer it is
  gone, so the reply ended on the clipboard. In Auto mode the mod now opens the
  notification centre through the taskbar's own Notification center button with
  UI Automation, which needs no keystroke, looks for the notification there, and
  closes the centre again. The log says whether the centre could be opened.
  Reply stays a best effort: whether it sends depends on what the Windows and
  Phone Link versions call the notification's controls.
- **The tile's name reads like the game's own labels.** The game shows no name
  for a plugin's tile, so the plugin draws it; it was a pill with an outline,
  which looked unlike the plain labels under the game's apps. It is plain white
  text in the game's UI font now.
- **The tile can carry the Neon City picture, with no texture mod.** The release
  zip holds `GTAndroidLink.asi` and `GTAndroidLink-tile.png` together; Palm puts
  both in the mods folder. With `[general] icon=custom` the plugin asks ViceHook
  to swap that picture into the phone's stock placeholder icon
  (`textureReplace`), the way the earlier optional vicerpf package did, but from
  the one file Palm installs. The picture is cut from the Neon City artwork
  around its centre with rounded corners, like a phone app icon. Experimental:
  the placeholder picture is shared by every plugin tile, and a build whose
  placeholder is not the picture's size may refuse the swap; the log and
  ViceHook.log say so, and the tile then keeps the placeholder. The optional
  `-phone-icon.zip` for vicerpf is still built.
- **A non-ASCII app name can no longer reach the game's text renderer
  incomplete.** The app badge took the first byte of the app's name, which for
  an accented letter or a Chinese name is half a character. It takes the whole
  character now.
- **The tile icon comes from the Neon City artwork.** `tools/render-icons.sh`
  cuts the phone tile, the repository icon and the banner from
  `assets/GTAndroidLink-neon-city.png` when it is in the tree, cropping a wide
  picture to a square around its centre so nothing is squashed, and falls back
  to the older artwork otherwise.
- **The README says what is true.** It no longer carries release notes for five
  versions, says replies always send or that Palm always installs, or links to a
  1.1.6 download. It describes the current version, links to the latest release,
  and points here for every version's notes. The artwork Palm reads from the
  README is a PNG now; Palm does not take the SVG that was there, which is why it
  showed another picture.

## 1.2.2 - old notifications stay gone, and each one appears once

This version is about where notifications come from, not about how they look.
The previous one guessed; this one follows how Windows actually stores them.

- **A notification is shown once, whatever its row id does.** Windows replaces a
  notification's row in place when an app updates it, which gives the same
  message a new row id. The reader used that id, or the column id when that did
  not read as a number, so one message could arrive again as a second entry. A
  notification is now also identified by what it says and when it arrived, and
  the same words at the same time are never listed twice.
- **What has gone does not come back.** A notification that was dropped because
  it was no longer in the database is remembered for the rest of the session. A
  later read that still happens to hold the row can no longer put it back, which
  is how the list used to refill with the same old ones.
- **An empty read is not proof that everything is gone.** Dismissal is read from
  the notification being absent from the database, and absence now only counts
  when the read actually returned something.
- **A read that could not include the write-ahead log is not used.** The newest
  changes to the database, deletions included, can live in that log beside it.
  When the copy taken for reading did not manage to include it, the older main
  file used to be read instead, which showed notifications that had already been
  dismissed. The database is then read in place, where SQLite applies the log.
- **Expired notifications are skipped.** A toast carries the time it expires;
  Windows keeps expired ones around until it cleans up. Those are exactly the
  messages that were already shown and lost, so they are no longer put on the
  phone.

Sources for how the database behaves: the
[wpndatabase.db schema reference](https://www.windowsnotificationparser.com/en/blog/wpndatabase-schema-tables-explained)
covers the notification table, its columns, replacing a notification in place,
and the fact that a dismissed notification is deleted from it.

## 1.2.1 - text that stays inside the screen, and a message you can open

- **Nothing runs off the right edge any more, and this is the real cause.** The
  game reports text narrower than it draws it, and by more than the eight
  percent margin the last version added. Header labels, card titles and the hint
  line were therefore laid out for a width they did not use, and the phone cut
  the end off. A width used for layout is now the larger of the reported one and
  an estimate from the number of characters, so text is cut and spaced for the
  wider of the two: a character can be lost, but nothing leaves the screen.
- **The header has columns.** The app's name, the link state and what that state
  means now sit in fixed slots. The status text used to start wherever the state
  label was measured to end, which is how "Connected" and "all caught up" ended
  up on top of each other.
- **A notification opens.** Enter on a notification shows it as a thread: who
  sent it, the whole message in a bubble the way the game's own messages app
  shows one, and the reply when there is one. Up and Down scroll a long message,
  Enter replies from there, Esc goes back. The list wraps two lines of the
  message instead of one, and every row carries a round badge with the app's
  letter, so the list reads as an app rather than as rows of text.
- **Cards are taller** to hold the second line of the message.

## 1.2.0 - notifications that leave when the phone drops them, and a screen you can read

- **Dismissing on the phone now clears the notification in game.** This was the
  real bug behind "mark as read does nothing". The list pruned a notification
  only when its id was at or below the newest id still in the database. Dismiss
  the newest notification on the phone and the newest surviving row is older
  than it, so that notification looked like one Windows had not written yet and
  stayed in the list for ever. A notification is now removed when an id the
  database actually handed over stops being there, which is what a dismissal
  looks like from this side. A test notification, and anything the filters keep
  off the list, was never in the database and is never removed this way. When
  the query comes back full at its 200-row limit, the rows at the old end are
  left alone rather than guessed at.
- **The list is readable.** Senders are 0.046 of the screen instead of 0.040,
  message text 0.034 instead of 0.030, and the dim greys behind unread and read
  text are further apart, so an unread notification looks different from a read
  one at phone size rather than only on paper.
- **Nothing runs off the right edge.** Measured text came back a little short of
  what the game draws, and the layout trusted it: the last letters of cards,
  values, timestamps and hints were cut by the phone's own frame. Every
  measurement used for layout now carries an eight percent margin, and the
  content margin grew to 0.062 so the phone's frame has room of its own.
- **Cards are opaque.** The cards were white at twenty percent alpha over the
  gradient, which let the game show through the panel and read as a different
  colour from one row to the next. They are solid colours now.
- **The settings sheet is a sheet.** It was a near-black wash, so the header
  behind it showed through and the title read as two texts on top of each other.
  The header is skipped while the sheet is open, and values are measured and cut
  to the space left of the label instead of being right-aligned into it.
- **The app has a proper icon.** `assets/GTAndroidLink-art.png` is the rounded
  artwork, and `tools/render-icons.sh` cuts the 256-pixel icon and the 128-pixel
  phone tile from it with Pillow, so no librsvg is needed to build any more. The
  release also carries a wide banner in the README, because Palm reads a mod's
  picture from the README and only takes one that is big enough and wide enough
  to be a picture rather than an icon.
- **The mod says what it is.** The catalogue description and the README name
  GTA 6 and GTA VI, so the mod is found by the game it is for.

## 1.1.6 - the look, replies that send, and a package Palm accepts

- **The phone app's screen was redrawn.** A plum gradient with the accent
  glowing in at the top, glass cards with a hairline edge, one hot-pink accent,
  tab pills, and a status pill whose width is measured from its own label. Text
  is measured with `getTextWidthFont` before it is placed, so the header's dot
  and signal bars no longer sat on the status label, the unread dot no longer
  sat on the timestamp, and the status line no longer sat on the composer.
- **Reply no longer presses keys.** `answerInContainer` filled the notification's
  Reply box and then sent `VK_RETURN` with `SendInput`, which goes to the window
  in front - the game - so the reply never left and the key press landed on the
  game instead. It now invokes the notification's own Send button through UI
  Automation, retries while a toast animates in, and only falls back to the
  clipboard when there is no Send button to press.
- **The notification centre is never opened by force.** The Win+N and Esc
  keystrokes are gone; the centre is searched only when the player already has
  it open. The `reply.open_center` setting went with them, as it only existed to
  switch that on.
- **Mark as read is visible, and the badge is prompt.** A read notification
  dims, loses its dot and its accent stripe. Marking one read, or marking all
  read, refreshes the tile's red dot at once instead of on the next poll.
  Windows exposes no way for one program to change another program's
  notification read state, so this changes what the mod shows, not the phone's
  own notification shade.
- **The release is one file, and Palm installs it.** Five ZIPs were published
  and Palm recommends an asset by scoring filenames, so it could pick a manual
  or optional archive; worse, the plugin sat at `asi/GTAndroidLink.asi`, and
  `asi/` is not a folder Palm maps, so what it installed was never loaded.
  `GTAndroidLink-<version>.zip` now holds `GTAndroidLink.asi` at its root,
  which Palm reads as a native mod, and it is the only asset in the release.
  `tools/make-dist.sh` fails the build if that archive holds anything else or if
  the plugin inside is not the one just built. The ViceHook package shape
  (`vicemod.json` plus `asi/`) is still built, as
  `GTAndroidLink-<version>-vicehook.zip`, for ViceHook's own installer.
- **The screen is legible.** The phone draws this layer far below its own
  512 by 1024 size, so 0.03 text arrives only a few pixels high. Type is larger
  across the list, the composer and the settings sheet; cards sit on stronger
  fills; the header's status label has its row to itself; and the selected
  settings row is a filled accent band with dark text rather than dark text on
  dark glass, which could not be read at all until it was selected.
- **A dismissed notification goes away.** `Store::poll` only appended: a
  notification swiped away on the phone, or cleared in Phone Link, stayed in the
  list for good. Anything at or below the newest id in Windows' database that is
  no longer in it is now dropped from the list, from the popups and from the
  remembered set.
- **A click acts on the row under it.** Clicking the list confirmed whatever row
  was selected, which looked like nothing happening when that was a different
  row. A click now selects the tab or the row under the pointer first, and
  clicks that land between rows do nothing.
- **Reply matches more loosely and says what it found.** Text matching folds
  whitespace, so a body the toast wrapped differently still matches; when no
  text matches but the screen holds exactly one reply box, that box is answered
  in rather than the attempt being dropped; and each attempt logs what it found
  to `GTAndroidLink.log`.
- **Every version says 1.1.6.** `GTAndroidLink.manifest.ini` said 1.1.3 and the
  startup log line said 1.1.3 while `vicemod.json`, `mod.json` and
  `portwatch.json` said 1.1.4. This ships as 1.1.6 rather than 1.1.5: a 1.1.5
  release was published and withdrawn within the hour, and this repository's
  releases are immutable, so the tag `v1.1.5` can never be created again.

## 1.1.4 - Palm packaging and notification database fixes

- **Windows notification schema.** The reader checks
  `Notification.Type` for toast records rather than treating
  `NotificationHandler.HandlerType` (for example `app:desktop` or
  `app:immersive`) as a toast flag. Its database join also supports the common
  Windows schema, where `NotificationHandler.SecondaryId` is absent.
- Added a byte-identical `GTAndroidLink-1.1.4-vodka.zip` alias for the
  manager package. Palm ranks GitHub release assets by filename; without a
  runner-specific name, its recommendation can point at the manual or
  optional phone-icon ZIP instead of the manager package.
- Kept `GTAndroidLink-1.1.4.zip` as the canonical mod-manager / ViceHook
  package. The alias exists only to make Palm's automatic GitHub-release
  selection deterministic.
- Added packaging checks for the manager manifest, release metadata,
  optional phone-icon payload and byte-for-byte identity of the Palm alias.

## 1.1.3 - the phone-screen and settings fixes

- Fixed the notification-card handoff. The plugin no longer calls
  `phoneScreenShow(0)` while a ViceHook text card owns the phone screen; that
  call could remove the card page itself. Selecting another phone item or
  closing the phone now returns to the appropriate app screen.
- Opening a notification card marks its matching in-app notification read.
  Manual mark-read actions now show feedback, and the badge is recalculated
  immediately when its setting changes.
- The settings sheet supports mouse-wheel navigation and clicking a row.
- Manual refresh wakes the single database-reader worker instead of starting
  a second SQLite poll on the game's script thread. Store polling and readiness
  state are synchronized.
- Added PortWatch and Palm metadata, the PortWatch listing instructions and
  an optional vicerpf texture package for the in-game phone tile.

## 1.1.2 - the GitHub move

- **The category in the notification.** A card now reads
  `WhatsApp — John: See you at 8?`: the phone app that sent it as the sender,
  and `Sender: message` as the text. Phone Link toasts (WhatsApp, Messages,
  SMS, ...) always have their phone app peeled off as the category, so the
  sender and the message land in the right fields.
- **Like an in-game SMS.** The notification is posted as the game's own
  text-message card with the game's stock contact picture, and the phone is
  opened in the player's hand on a page with the whole message
  (`[general] open_phone=1`). Before, the card could be refused and the message
  ended up as a corner notice in the top right; the plugin now retries the card
  and says in the log which path was taken.
- **The reply goes to the right conversation.** The reply box and its Send
  button are looked for inside the notification's own container only, so no
  other control (the centre's Do-not-disturb tile among them) is touched. In
  the notification centre the notification's Reply button is clicked first to
  open the box, then the text is typed and sent; without a Send button the box
  takes an Enter. Clipboard as the last resort, as before.
- **A modern look.** The app's screen was redrawn: rounded cards, a status bar
  with the signal icon and the coloured dot, tab pills, a scroll bar, and the
  message page the phone opens on.
- **Mark as read.** `M` (or `X` / Square on a pad) marks the selected
  notification read, replying marks it read too, and *Mark all read* stayed on
  the ViceMenu page and joined the settings sheet.
- **Mouse, like the game's apps.** The wheel scrolls, the left button confirms,
  the right button goes back.
- **A settings sheet in the app** (`S`, or R3 on a pad): cards on/off,
  open-the-phone on/off, red dot, notifications from, reply mode, mark all
  read, refresh. The same switches as `GTAndroidLink.ini` and ViceMenu, kept in
  one place because the reasons came up while fixing the rest.
- The tile's icon is the game's grey placeholder again: the Messages picture
  came out blank on some builds. `[general] icon` can still try `messages` or
  `camera`.
- CI moved to GitHub Actions: every push to `main` builds the plugin and
  publishes the three zips to the release page. The earlier GitLab pipeline
  stays in the repository for anyone who forks it there.

## 1.0.1 - the rename (GitLab)

- Renamed to **GTAndroid Link** (new app id, new file names).
- **Fixed the missing notifications.** The reader looked for `Text1..N`
  columns in the `Notification` table; Windows keeps a toast's text in
  `Notification.Payload` (the toast's XML) and its app id in
  `NotificationHandler`. The reader joins the two tables, reads every `<text>`
  element of the payload, and copies the database's `-wal` and `-shm` files so
  the newest rows are there.
- The game's own text-message card when a notification arrives.
- A status line with a signal icon and a coloured dot (Connected, Not
  connected to the phone, Not connected to Windows Link), with the reason in
  the app and in `GTAndroidLink.log`.
- DualSense and Xbox controller support, with an on-screen keyboard for
  replies.

## 1.0.0 - initial GitLab release

- The first release: Windows/Phone Link notifications on the in-game phone, a
  best-effort reply through the toast's own Reply box, tabs for All /
  WhatsApp / Instagram / Other, a red dot on the tile, and a ViceMenu page.
