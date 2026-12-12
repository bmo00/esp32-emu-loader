# WiFi mode and web page

[README](../../README.md) · [Installation](installation.md) · [SD card](sd-card.md) · [Menu](menu.md) · [Controllers](controllers.md) · [Keyboards](keyboards.md) · **WiFi and web page** · [Settings](loader-ini.md) · [Español](../es/wifi.md)

With W the loader restarts in its WiFi mode and serves a web page to manage the card from a phone or
a computer: emulator images, games, updates and settings, without taking the card out.

<img src="../images/wifi.png" width="480" alt="WiFi mode screen">

1. Press **W** in the menu. The first time, choose your network and type its password
   ([Network](#network)).
2. Open **`http://esp32loader.local`** in a browser of the same network, or the address the
   screen shows (some Android phones and networks do not find the name: use the address). Or scan
   the QR code of the screen with the phone: it opens the page; on the own network of the board, it
   joins that network.
3. **ESC** on the board goes back to the menu (also F12 and Ctrl+Alt+Delete).

Keys on the board: **N** networks, **U** versions on GitHub, **X** diagnosis panel, **Print Screen** screenshot.

> **Safety.** The page has no password: anyone on the same network can change the card. Use it on
> your own network, or on the own network of the board. The WiFi password is kept as plain text in
> `loader.ini`.

## The page
It is in the language of the loader. At the top, the state of the board: network, board, the
emulator loaded and the free space. If the board stops answering (it is restarting, or out of
range), a banner says so and the page keeps trying.

### Emulators
<img src="../images/web.png" width="640" alt="Emulators tab">

The images of each emulator, newest first, each one as the [menu](menu.md#what-the-screen-says)
shows it: version, kind, *loaded*, where it comes from and its fingerprint mark.

**Logo**: the one on the card of the menu. *Change logo* takes any image (PNG, JPG...): the page
removes its transparent margins, fits it in 92x28 points of the 64 colours of the menu and saves it
as `/.loader/logos/<folder>.img`. It goes before the logo built in, so it also changes the logo of
ESPectrum, CPCESP or MSPX; *Remove logo* brings that one back. The menu shows it the next time it
starts. Without a logo, the card shows the name of the emulator.

**To add images**: *Upload files*, or drop them anywhere on the page, into the folder chosen.
Before sending a file the page recognises it:

| The file is | What happens |
|---|---|
| a known image | it is sent at once, named with its version |
| an image of another emulator | the page offers to send it to its own tab |
| not known | it waits for *Upload anyway* or *Skip* |

The board checks every file received (that it is an image, and that what is on the card is exactly
what was sent) before it replaces an older one, which it asks first.

**On each image**: *Download*, and under **⋯**:

| Action | What it does |
|---|---|
| Boot it | the board leaves the WiFi mode, flashes the version if needed and starts it, as Enter in the menu. The page stops answering; reset and W bring it back |
| Flash it, stay in WiFi | the board flashes it and comes back to the WiFi mode, in about a minute. The page waits and marks it as loaded |
| Rename or move | a new name, or another folder |
| Delete | asks first. The settings saved for that version stay on the card |

Nobody has to be at the board while it flashes: if the version has no settings yet, it gets those of
the last version of the same emulator.

**Zip files** open as a list of the images inside, which can be downloaded, renamed, deleted or
flashed one by one.

<img src="../images/web-zip.png" width="640" alt="Images inside a zip">

### SD card
<img src="../images/web-sd.png" width="640" alt="Explorer of the SD card">

An explorer of the whole card, for games and programs:

- Click a folder to go in; the path at the top goes back.
- *Upload files here* (or drop them on the page) and *New folder*.
- On each file or folder, *Download* and under **⋯** *Rename or move* and *Delete* (a folder goes
  with everything inside it; it asks first). To move, type a path from the root of the card, such as
  `Games/Spectrum/game.tap`.
- Next to each file, the emulators that read it; *Files each emulator reads* opens
  [the whole table](sd-card.md#games-and-programs).

`/.loader`, the files of the loader, can be looked at but not changed here: its images are managed in
*Emulators*.

### News
<img src="../images/web-versions.png" width="640" alt="Versions on GitHub">

*Look for versions* asks GitHub for the releases of the loader and of the emulators, and the web
installers of the emulators for the version they flash (ESPectrum from 1.5 and CPCESP from 1.0 are
published that way). Each one says whether it is *new*, *on the card*, *installed* or *older*,
with a link to its notes when it has them. *Download*
saves it into the folder of its emulator; *Get the N new ones* takes them all. The tab shows how
many are new.

- **Whether it suits this board**, from the list of known versions ([Fingerprints](technical.md#fingerprints)):
  in amber, *untested*, a version the list does not have (a new one, usually: something may not work);
  in red, *not compatible*, one that needs PSRAM on a board without it, does not read the keyboard of
  an ESPectrum+ on that board, or has the old partitions this loader cannot start. Both can still be
  downloaded: the page and the board say why and ask first. *Get the N new ones* leaves them out.
- It needs a network with Internet (not the own network of the board). Downloads run at about
  100 KB/s and are checked against the SHA-256 GitHub gives.
- Only releases on GitHub and the version of each web installer are found. Test versions, private
  or on Patreon, are uploaded in *Emulators*.
- Test versions are offered with *Offer test versions from GitHub*; the search can also run by
  itself when the WiFi mode starts. Both are in [Settings](loader-ini.md#new-versions), with the repositories and the web installers.

On the board, **U** shows the same list: Enter gets a version, R searches again.

<img src="../images/versions.png" width="480" alt="Versions on GitHub, on the board">

### Loader
<img src="../images/web-loader.png" width="640" alt="Loader tab">

Four parts:
- **Settings**: the [settings](loader-ini.md) marked *web*, applied when the menu starts again.
- **Diagnosis**: when a fault restarted the loader, a line at the top of the page and a box first: where it was, ready to copy into a report, a link to open one on GitHub with it, the debug files of that version (its ELF, to read the addresses) and *Delete*. Then the diagnosis panel of the screen (X), live (once a second), then the log in a box of the page (*Reload*, download it or clear it; it is written with
  *Write the log file* on), and the screenshots taken with Print Screen (a click opens one enlarged over the page; ↓ downloads it, ✕ deletes it).
- **NVS explorer**: what each emulator keeps in its NVS partition, the one of the version loaded on
  the board or the copy saved for each version (and its previous copy). *Show* lists them; *Compare*
  shows only what differs between two. The values of blobs, such as the Bluetooth pairings, are not
  shown: only their size and the start of their SHA-256.
  It is also an editor: the values change in place (a list for `true`/`false`, numbers checked against
  the range of their type), ✕ deletes a key (again to keep it), and the last row adds one (namespace,
  key, type `u8` to `i32` or `str`, value). *Save* writes all the changes at once; *Revert* drops them.
  In the settings of the emulator loaded they are written now, after a copy of the whole partition
  (*Undo the last change* puts it back). In a saved copy they stay pending, in amber, and are written
  when that version is loaded, before the settings the loader writes itself (↶ drops one). Blobs and
  previous copies are not changed.
- **Update**: *Install* the new version found on GitHub, or choose the file `loader-<version>.bin` of
  a release. The board restarts twice and comes back in about a minute; the screen and the page show
  the steps (*step 1 of 2*, *step 2 of 2*). Do not switch it off meanwhile (if the power fails, it
  recovers at the next start). The emulator that was loaded gives its place to the update: it is
  flashed again at the end, with its settings, so it stays loaded.

<img src="../images/web-nvs.png" width="640" alt="Two copies of the settings of ESPectrum compared">

<img src="../images/web-phone.png" width="300" alt="The page on a phone">

## Network
The first time, and with **N**, the board lists the networks around:

- **A network**: Enter, then its password (Tab shows or hides it, F2 changes the keyboard layout).
  Without a keyboard it is written with a joystick or pad on the keyboard of the screen: the D-pad
  moves over it, A writes the character (or does the key: `ABC` capitals, `#+=` symbols, the space,
  `<-` delete, `***` show or hide, `OK`), B deletes the last one (with nothing written, it goes
  back), START accepts and MODE shows or hides the password. The arrows of a keyboard move on it too.

  <img src="../images/osk.png" width="480" alt="Keyboard on the screen">
- **Other network**: for hidden networks; the name is typed too.
- **Own network**: for places without WiFi. The board creates `esp32loader-XXXX`, shows its
  password, and the page is at `http://192.168.4.1`.

<img src="../images/networks.png" width="480" alt="List of networks">

The choice is saved in `loader.ini`. Only 2.4 GHz networks are seen: the ESP32 has no 5 GHz radio.

## Technical notes
- The name `esp32loader.local` is announced with mDNS; Windows 10 and later, macOS, iOS and Linux
  with Avahi find it. `hostname` in `loader.ini` changes it.
- The menu and the WiFi mode are the same program, restarted so that WiFi has all the memory: see
  [Menu and WiFi mode](technical.md#menu-and-wifi-mode) and [Memory](technical.md#memory).
- How a loader update is installed: [Loader updates](technical.md#loader-updates).
- The WiFi mode does not touch the settings of the emulator loaded.
- What the page asks the board: [Web API](technical.md#web-api).
