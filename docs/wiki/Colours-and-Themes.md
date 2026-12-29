# Colours and themes

VLC Redesign has the two themes of the design, **Dark** and **Light**, and a third choice, **System**, that follows
Windows. On top of the theme, one of **nine accent colours** marks what is selected and active. Both change at once, without
a restart, and both can follow a [player profile](Customize-the-Player#profiles).

<a href="https://github.com/KuchiSofts/vlc-redesign/blob/main/docs/media/demo/theme-accent.mp4"><img src="https://raw.githubusercontent.com/KuchiSofts/vlc-redesign/main/docs/media/demo/theme-accent.webp" alt="Settings, General: the light theme and the blue, green and pink accents applied at once, then the library in light pink" width="960"></a>

<sub>Settings, General: the light theme, then the blue, green and pink accents, each applied at once; the library in light pink. Click for the MP4 · every clip: [Feature tour](Feature-Tour#themes).</sub>

| | Default | Choices |
|---|---|---|
| **Theme** | System | Dark, Light, System |
| **Accent colour** | Orange `#D37918` | Nine colours (below) |
| **Increase text contrast** | Off | On, Off |

![The player in the nine accent colours, dark theme](https://raw.githubusercontent.com/KuchiSofts/vlc-redesign/main/docs/media/accents-dark.png)

## Where to change them

- **Settings → General → Appearance** (<kbd>Ctrl</kbd>+<kbd>P</kbd>): the **Theme** row (Dark / Light / System) and
  the **Accent color** row (the nine swatches). The whole interface shows a change at once; it is kept when the
  window closes. *Reset all settings* (Advanced Options of General) goes back to System and orange. See
  [Settings: General](Settings-General#appearance).
- **The welcome steps.** The second step of the first-run setup, *Select your preferred theme and color.*, shows
  three tiles, **Light**, **Dark** and **System**, and the nine colours as discs under them; the chosen tile has a
  ring in the accent colour, the colours not chosen are dimmed. The setup runs again from **Settings → General →
  Advanced Options → Welcome setup**.
- **Profiles.** A player profile keeps the theme and the accent colour with its other settings, so switching profile
  (**⋯ → Profile**) can change them too: a *Music* profile can be light and green, a *Movies* one dark and orange.
  A built-in profile you have never left keeps the colours in use. See
  [Customize the player](Customize-the-Player#profiles).

## The themes

| Theme | What it does |
|---|---|
| **Dark** | The colours of the design's player and library: near-black backgrounds, light grey text. |
| **Light** | The *Player - Light* frame of the design: light grey backgrounds, dark grey text, the icons recoloured to its greys. |
| **System** (default) | Dark or Light as Windows' app mode says (*Windows Settings → Personalization → Colors*). It follows a change of Windows while VLC runs. |

The whole interface follows the theme: the library, the player, the panels and menus, the Settings window, the
welcome steps, and VLC's classic windows (*Open Media*, *Convert*, *Media Information*…).

| Light theme, library | Light theme, player |
|---|---|
| ![Home in the light theme](images/home-light.jpg) | ![The player in the light theme with a blue accent](images/player-light.jpg) |

## The accent colours

| | Colour | Value |
|---|---|---|
| 1 | Orange (default) | `#D37918` |
| 2 | Red | `#E15033` |
| 3 | Gold | `#C49D24` |
| 4 | Green | `#18A235` |
| 5 | Cyan | `#18AAD3` |
| 6 | Blue | `#185DD4` |
| 7 | Purple | `#8E41FF` |
| 8 | Pink | `#F051B5` |
| 9 | Grey | `#AFAFAF` |

The accent colour marks selections, sliders, the played part of the seek bar, check marks, the current page of the
sidebar and of the Settings window, the ring of the keyboard focus, and the Record button while recording. Two
shades come from it, as the design draws them for orange: a dimmer one (81 % of the colour, `#AB6314` for orange)
and a dark one for the background of selections (26 %, `#371F06` for orange). The images the design draws in
orange are shown as they are with the default accent, and tinted with any other.

### Follow the Windows accent color

New in 0.4.0: a switch under the accent colours, off by default. On, the interface, the classic windows, the
right-click menus and the two-tone icons take the accent colour of Windows, and follow it at once when it changes in
Windows' *Personalization > Colors*. Picking one of the nine colours turns the switch off. A Windows colour too dark
or too light is brought to the range of the built-in accents, so it stays as readable. Outside Windows it follows the
system accent (the desktop's, or orange). Profiles keep the choice.

> [!TIP]
> With *System*, VLC Redesign follows Windows' *Choose your default app mode*, not the Windows
> mode: a Windows with a dark taskbar and light apps gives the light theme.

## Your own theme

New in 0.9.5. Under the Theme row, **Settings → General → Appearance → Colors** chooses the greys the interface is
drawn in:

| Colors | What it does |
|---|---|
| **Original** (default) | The greys of the design. |
| **Slate** | The same greys with a cool blue tint. Every contrast of the design is kept. |
| **Custom** | A theme of your own, made in the theme editor. |

**Edit theme…** opens the theme editor on the side of VLC's window. Everything you change is drawn on VLC at once;
**Apply** keeps it, **Cancel** puts back what was there.

| In the editor | What it does |
|---|---|
| Themes | 17 themes come with VLC (Midnight, Indigo, Neon, Paper…). Click one to start from it. |
| Colors | Background, Panels, Hover, Fields, Lines, the texts, the accent and the logo, each with a colour picker and its hex value. The shades between them follow by themselves, and a badge tells when a text is hard to read on its background. |
| Logo | The icon of the app: twelve designs to start from, a background behind the logo with its colour, its shape (circle, rounded, square or none) and the size of the logo in it, shown at four sizes. New in 0.9.19. From 0.9.20 also **Radius** (the corners of the rounded shape), **Gradient** (a second colour the background runs to, with **Rotate** for its direction) and a frame (**Outline thickness**, and **Outline color**: the logo's colour until you choose one). The four sizes are drawn by the code that draws the real icon, so they show what you get. [Where the icon shows](#where-the-icon-you-make-shows) depends on the system. |
| Pick | Click the pick button, then any element of VLC. Its properties open in the editor: colour, size, corners, opacity, font, its icon. *This element* changes that one element, *All alike* every element of its kind. |
| Code | The theme is CSS, shown under the visual side and changed with it. Type in it and VLC follows. It completes element names, their properties and values, and the elements of the rule under the pointer light up in VLC, as in a browser's inspector. A line it cannot read is listed under the code, and the rest of the theme still applies. |

```css
:root {
    --accent: #6366f1;
    --glass: on;                       /* the side bar translucent, where the system can */
}
@media (prefers-color-scheme: dark) {
  :root {
    --background: #0d0f1a;
    --surface: #15182a;
    --text: #e8eaf6;
  }
}
PlayButton { scale: 1.1; }                                   /* every play button */
Sidebar SideNavigationDelegate:index(2) Label {              /* one label of one row */
    color: #ff5fa2;
    font.pixelSize: 15px;
}
PlayButton:hover { scale: 1.25; }                            /* while the pointer is on it */
SideNavigationDelegate:hover Label { color: #ffffff; }       /* a row's label, the pointer on the row */
```

| In a theme | Meaning |
|---|---|
| `--background`, `--surface`, `--surface-hover`, `--field`, `--border`, `--text`, `--text-secondary`, `--text-muted`, `--text-disabled`, `--accent` | The colours of the interface, by what they are for. |
| `--logo: #6366f1;` | The colour of the logo (new in 0.9.18): in the window, on the taskbar and in the tray, and from 0.9.20 on every logo in the app (Welcome, About, Media information, the video window of its own). On Windows also on the shortcuts and on the files VLC Redesign opens, with the small icon on a video's thumbnail from 0.9.20; an update keeps it. A theme without it keeps the orange one. If VLC Redesign is installed for everyone, Windows asks for an administrator to change the shared shortcuts. `vlc.exe` itself, in its folder, stays orange. |
| `--logo-background: #191919;` `--logo-shape: rounded;` `--logo-size: 76%;` | The icon of the app, in the same places as the colour of the logo: a background behind it, `circle`, `rounded`, `square` or `none`, and the size of the logo in it, 40% to 85% (new in 0.9.19). The logo inside VLC's window has it too. |
| `--logo-radius: 30%;` `--logo-gradient: #8a4fd0;` `--logo-gradient-angle: 135deg;` `--logo-border: #d37918;` `--logo-border-width: 4%;` | More of the icon (new in 0.9.20). The corners of the `rounded` shape, 0% to 50% of the side (22% when left out). A second colour the background runs to, and its direction in degrees as CSS counts them (180, downwards, when left out); `none` takes it away. A frame, 1% to 12% of the side (0%: none), in the logo's colour unless `--logo-border` names one. The logo stays inside the frame: with a frame, its size stops at 94% less twice the frame's width (70% under the widest frame). A theme made in 0.9.19 looks as it did. |
| `--design-191919: #20232a;` | One single colour of the design, by its hex. |
| `--glass: on;` | The side bar translucent. |
| `Type { property: value; }` | A rule for the elements of that type. `A B`: a B inside an A. `A > B`: directly inside. `#name`: by its name. `:nth(2)`: the second of its type there (a list's rows are not counted). `:index(0)`: a row of a list. |
| `Type:hover { property: value; }` | The rule holds while the element is in that state: `:hover` (the pointer on it), `:pressed`, `:focus` (it has the keyboard), `:checked`, `:selected` (a chosen row), `:disabled`. The state is read on the element it is written on, which must be one that reacts (a button, a row, a field). A rule with a state goes before one without. It cannot move an element (`x`, `y`: a list places its rows itself); and a value that ends its own state (a hover that makes the element smaller than the pointer's place) is let go until the state ends, so nothing flickers. |
| Values | A number (`12`, `12px`, `90%`), `true` or `false`, a colour, a font's name, and for an icon `source: icon(play);` or a small PNG written in the theme. |

### Where the icon you make shows

The icon of a theme is drawn the same on every system. Which places show it differs, because each system keeps
the icon of an app somewhere else.

| System | VLC's own window | The system's own places |
|---|---|---|
| Windows (x64 and ARM64) | Title bar, taskbar, tray, every logo in the app | Shortcuts, the taskbar pin and the files VLC Redesign opens. For shortcuts shared by all users Windows asks for an administrator. |
| Linux, installed from the `.deb` or the `.rpm` | Every logo in the app, the tray, and the window's icon where the desktop shows one | The launcher, the dock and the list of applications (new in 0.9.20). The icon is written to your own icon folder, `~/.local/share/icons/hicolor`, under the app's name, and taken away again when the theme goes back to the designer's icon. An icon of that name you put there yourself is left alone. The desktop shows it when it reads its icons again, at the latest after you sign in again. Removing the package while a look of yours is set leaves these files: go back to the designer's icon first, or delete the files named `org.kuchisofts.VLCRedesign` in that folder. |
| Linux, AppImage | The same | Not changed. An AppImage has no entry of its own in the list of applications, and an entry made by another tool has that tool's icon. |
| Linux, Flatpak | The same | Not changed. Flatpak shows the icon the package came with, and keeps the app out of your icon folder. |
| macOS | Every logo in the app, and the Dock while VLC runs | The Finder, Launchpad and the Dock while VLC is closed keep the designer's icon: there the icon is a file inside the app, which a running app does not rewrite. |
| Android and the Samsung TV app | They have no theme editor | The icon is part of the installed package. |

### Sharing a theme

A theme is text. **Copy** puts it on the clipboard: paste it in a post of the
[Discussions](https://github.com/KuchiSofts/vlc-redesign/discussions), between two lines of three backticks, with a
screenshot. To try someone's theme, copy it from the post and press **Paste** in the editor. Nothing is kept until
you press Apply. **Export…** and **Import…** do the same with a `.css` file.

A theme you did not write is safe to try. It can set numbers, colours, fonts and icons, and nothing else: it cannot
run anything, read a file or open an address. It holds at most 512 KB, 300 rules and 48 properties a rule, and an
icon in it is a PNG of 512 × 512 pixels at most.

If a theme hides something you need, <kbd>Ctrl</kbd>+<kbd>Alt</kbd>+<kbd>Shift</kbd>+<kbd>T</kbd> puts the Original
colours back. If VLC did not finish starting with a theme's rules, the next start leaves them off and Settings says
so; the colours stay.

## Increase text contrast

Some texts of the design are dim on purpose (hints, descriptions, watched videos). **Settings → Interface →
Accessibility → Increase text contrast** draws them brighter in the dark theme, darker in the light one, to the
4.5:1 contrast of the WCAG AA guidelines, and gives the (i) icons at least 3:1. Off (the default), the colours of the
design stay as they are. See [Settings: Interface](Settings-Interface#accessibility).

## Artwork and the light theme

![The music player in the dark theme: the cover over its blurred copy](images/music-dark.jpg)

- **The music player** shows the cover over a blurred copy of itself, in both themes. In the dark theme the title
  line measures how bright the artwork is behind it: it keeps the design's grey where that grey reads at 3:1 or
  more, and turns near white or dark, the more readable of the two, over a bright cover. In the light theme the
  title keeps the dark grey of the design. See [The player](The-Player#music).
- **Cover art off.** With *Show cover art in the window when playing audio* off
  ([Settings: Interface](Settings-Interface#advanced-options)), the dark placeholder of the theme takes the place of
  the cover.
- **Videos and covers** keep their own colours: neither the theme nor the accent changes them. The rounded corners
  of the video are drawn in the background colour of the theme.

---

[Settings: General](Settings-General) · [Settings: Interface](Settings-Interface) · [Customize the player](Customize-the-Player) · [Home](Home)
