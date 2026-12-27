# Changelog

## 1.1.5 - the look, replies that send, and a package Palm accepts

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
- **The manager ZIP is a ViceHook package.** It held `mod.json` and
  `portwatch.json` beside `vicemod.json`; ViceHook's package format allows
  `vicemod.json` and its `asi/`, `scripts/<id>/` and `data/` folders and nothing
  else. It now holds exactly `vicemod.json` and `asi/GTAndroidLink.asi`, with no
  `./` entries, and `tools/make-dist.sh` fails the build if anything else
  appears, if the plugin inside is not the one just built, or if the repository
  metadata disagrees with the package.
- **Every version says 1.1.5.** `GTAndroidLink.manifest.ini` said 1.1.3 and the
  startup log line said 1.1.3 while `vicemod.json`, `mod.json` and
  `portwatch.json` said 1.1.4.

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
