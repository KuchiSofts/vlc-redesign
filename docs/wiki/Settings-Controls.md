# Settings: Controls

**⋯ → Settings → Controls** (<kbd>Ctrl</kbd>+<kbd>P</kbd>; the header reads *Mouse, Keyboard & Remote Controls*).
Keyboard shortcuts, the lengths of the skip jumps, what the mouse does on the video, and the web remote. All rows
apply when the Settings window closes, without a restart. See
[how the Settings window works](Settings#how-the-window-works).

## Keyboard Shortcuts

| Row | Control | What it does |
|---|---|---|
| **Defaults** | Button **Edit Keyboard Shortcuts** | Opens the Keyboard Shortcuts window (also **⋯ → Keyboard Shortcuts**). |
| **Reset all shortcuts** | Button **Reset** | Opens the Keyboard Shortcuts window and asks *Reset all shortcuts?* (*Local and global shortcuts will return to VLC defaults when you save. Cancel keeps your current settings.*). **Reset all** puts the default keys back once you **Save** the window. |

**The Keyboard Shortcuts window** lists every action of VLC with two columns: **Hotkey** (works while VLC is the
active window) and **Global Hotkey** (works from any application). A search box (*Search Keyboard Shortcuts...*)
has a filter: *All Fields* / *Action* / *Hotkey* / *Global Hotkey*.

- Click a key field and press a key combination to add it; <kbd>Esc</kbd> cancels.
- The mouse's **Back** and **Forward** side buttons can be given to an action too: click the key field, then press
  the side button. It is listed as *Browser Back* or *Browser Forward*, the keys these buttons stand for. In the
  player the button then does that action (a jump backward or forward, for example), also with the player's
  controls hidden (except Live TV's actions, which need the controls, as with their keys). Without one, Back
  leaves the player as before. In the library the two buttons keep moving between the pages. Not for global
  hotkeys.
- The mouse wheel can be given to an action as well: click the key field and turn the wheel up, down, left or
  right, with <kbd>Ctrl</kbd>, <kbd>Alt</kbd> or <kbd>Shift</kbd> held or with no key at all. *Next frame* on
  wheel up and *Previous frame* on wheel down step through a video frame by frame. A plain wheel direction that
  **Scroll wheel** or **Horizontal scroll** uses (the volume, by default) asks first, naming what it does now;
  once an action has it, that direction does the action and the other direction keeps what the row says. Removing
  the key gives the direction back to the row. The interface's zoom takes the wheel up or down with a key held (a plain
  wheel scrolls the lists), and Live TV's actions take no wheel. Not for global hotkeys.
- Keys of multimedia keyboards and remote controls can be assigned when VLC has a name for them: Record, Rewind,
  Forward, Repeat, Shuffle, Subtitle, Audio Track, Time, Select, View, Menu, Zoom In, Zoom Out, Brightness Up and
  Brightness Down, beside the media keys (Play/Pause, Stop, Next, Previous) and the browser keys.
- A key already used by another action asks *This key is assigned to … Replace that assignment?*.
- **Save** keeps the changes; they apply at once, global hotkeys included.

See [Keyboard shortcuts](Keyboard-Shortcuts) for the default keys.

## Skip Amounts

| Option | Choices / default | What it does | VLC option |
|---|---|---|---|
| **Very short skip** | Number field, in seconds. Default: 3 s. | The length of the *very short jump* forward and backward actions. | `extrashort-jump-size` |
| **Short skip** | Number field, in seconds. Default: 10 s. | The *short jump*. Also used by the **Jump forward / Jump backward** menu items, the skip buttons of the audio player, the arrow keys on the seek bar and on the library's mini player. | `short-jump-size` |
| **Medium skip** | Number field, in seconds. Default: 60 s. | The *medium jump*. | `medium-jump-size` |
| **Long skip** | Number field, in seconds. Default: 300 s (5 minutes). | The *long jump*. | `long-jump-size` |

Which keys do each jump is set in **Edit Keyboard Shortcuts** (the *jump* actions).

## Mouse

These rows set what the mouse does on the video (and on the card shown while casting to a TV). See
[Mouse on the video](The-Player#mouse-on-the-video).

| Option | Choices / default | What it does | VLC option |
|---|---|---|---|
| **Single click on the video** | Dropdown: *Play / Pause* / *Nothing*, then every action of VLC. Default: *Play / Pause*. | What a click on the video does. *Nothing*: a click never pauses, handy if you often click the video by accident. An action (*Mute*, *Toggle fullscreen*, *Next frame*...) runs in place of the pause; on the menu of a disc a click still chooses in the menu. It acts when the button is released, and not after a drag. A profile that still has VLC's older value *pause-on-released* shows a third choice, *Play / Pause on release*, which behaves the same. | `mouse-pause-policy` (`auto` / `disabled`); the action: `redesign/click-action` (interface setting, the option of the action, such as `key-vol-mute`) |
| **Double click on the video** | Dropdown: *Nothing* / *Toggle fullscreen*, then every action of VLC. Default: *Toggle fullscreen*. | What a double click does: *Play / pause*, *Mute* or any other action. A double click is two clicks and then its own action, so the single click acts for each of the two: a click that pauses and a double click for fullscreen pause, go fullscreen and play again. With the same action on both (a double click that plays or pauses while a click does too), the pair runs it once. | `redesign/double-click-action` (interface setting: `0`, `1` or the option of the action, such as `key-play-pause`) |
| **Middle click on the video** | Dropdown: *Show interface controls in fullscreen*, then every other action of VLC. Default: *Show interface controls in fullscreen*. | What a click of the middle button (the wheel pressed) does. The default is what it always did: it shows the player's controls when they are hidden. *Toggle fullscreen*, for example. | `redesign/middle-click-action` (interface setting: `0` or the option of the action, such as `key-toggle-fullscreen`) |
| **Scroll wheel** | Dropdown: *Nothing* / *Volume* / *Seek*. Default: *Volume*. | What the vertical mouse wheel does over the video. | `hotkeys-y-wheel-mode` (−1 / 0 / 2) |
| **Horizontal scroll** | Dropdown: *Nothing* / *Volume* / *Seek*. Default: *Seek*. | What a horizontal scroll (a tilting wheel, a touchpad swipe) does over the video. | `hotkeys-x-wheel-mode` (−1 / 0 / 2) |
| **Reverse scroll direction** | Toggle. Default: off. | The wheel works the other way round for all it does in the player: the volume (over the player and over the volume control), seeking and the seek bar, the speed button. A wheel with a key held (<kbd>Ctrl</kbd>+wheel...) is a shortcut and stays as it is, and so does a drag on a touch screen. Until 0.7.0 it reversed only a wheel set to *Seek*; that setting is carried over. | `qt-wheel-reverse` |
| **Change the volume with a pinch** | Toggle. Default: off. | On a trackpad, a pinch while the pointer is over the volume control changes the volume: fingers apart turn it up, fingers together turn it down. Elsewhere in the main view a pinch still changes the size of the interface. Windows gives a pinch as Ctrl + scroll, so with this on Ctrl + scroll over the volume control changes the volume too. | `redesign/volume-pinch` |

The actions in these three dropdowns are the ones of the Keyboard Shortcuts window, in its order, under the names
they have there; each dropdown has a search field. A change applies at once, to the video that is playing too.
They apply to the video inside the main window and to the card shown while casting; a video in its own window
(**Play video inside main window** off) keeps VLC's own mouse: a click pauses unless the row says otherwise, a
double click toggles fullscreen.

## Remotes

| Option | Choices / default | What it does | VLC option |
|---|---|---|---|
| **Web remote control** | Toggle. Default: off. | Lets a web browser on this computer or on another device of your network control VLC through VLC's web interface. It starts or stops when the window closes. While it is on without a password, a warning appears under it: *Set a web remote password in the Advanced Options: the remote stays locked without one.* | `http` in `extraintf` |
| **Port** | Number field. Default: 8080. | The TCP port the web remote listens on: open `http://<address of this computer>:<port>` in a browser. The field is empty while **Web remote control** is off. A new port restarts the web remote on it. Ports below 1025 are usually restricted by the operating system. | `http-port` |
| **Scroll wheel**, **Horizontal scroll**, **Reverse scroll direction** | | The three rows of *Mouse*, shown again here as the design places them. They are the same settings: changing one changes the other. | |

## Advanced Options

| Option | Choices / default | What it does | VLC option |
|---|---|---|---|
| **Handle mouse clicks in the video** | Toggle. Default: on. | Lets VLC's own video window pass the mouse (clicks, movement, the pointer hiding) to the player. It is read by the separate video window used when **Play video inside main window** ([Interface](Settings-Interface#window)) is off; video inside the main window handles the mouse regardless. | `mouse-events` |
| **Web remote password** | Password field. Default: empty. | The password the browser asks for. Until one is set, the web remote only shows a page asking for one. Changing it restarts the web remote. | `http-password` |
| **Web remote address** | Text field. Default: empty (every network interface). | Restricts the web remote to one network interface: an IP address (`192.168.1.20`, `127.0.0.1`, `::1`) or a host name. `localhost` or `127.0.0.1` keeps it on this computer only. | `http-host` |
| **Ignore the volume keys of the keyboard** | Toggle. Default: on. | On: the volume up, volume down and mute keys of your keyboard always change the system volume. Off: they change VLC's volume while VLC is the active window, and the system volume otherwise. Windows only. | `qt-disable-volume-keys` |

## Good to know

- **Setting up the web remote:** turn on **Web remote control**, open Advanced Options and set a **Web remote
  password**, then close Settings. From a phone on the same network, open `http://<PC address>:8080`, leave the
  user name empty and type the password. Windows Firewall may ask to allow VLC the first time.
- **Seeking with the wheel:** set **Scroll wheel** to *Seek*; with a touchpad, **Reverse scroll direction** often
  feels more natural (it turns the volume wheel round too).
- **Accidental pauses** when clicking to focus the window: set **Single click on the video** to *Nothing*.

---

← [Privacy](Settings-Privacy) · [All settings](Settings) · [Playback](Settings-Playback) →
