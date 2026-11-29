# OU Menu

A customized panel application launcher for the [Xfce](https://xfce.org/) desktop, made for OU Linux.

OU Menu is based on **Meow Menu** by Matteo Bonanomi
(https://github.com/matteobonanomi/xfce4-meowmenu-plugin), which is itself a fork
of **Xfce Whisker Menu** by Graeme Gott. This project keeps the upstream
GPL-2.0-or-later license; see [COPYING](COPYING) for the full license text and
copyright notices.

## About OU Linux

OU Menu is developed as the application launcher for **OU Linux (Orang Utan Linux)**,
a Debian 13 based distribution in the Batang (Beta) series. See the
[OU Linux repository](https://github.com/PatrickNoFilter/ou-linux-akar) for the
distribution, ISO details, and screenshots.

![OU Settings on OU Linux](assets/ou-menu-setting.png)

## What is different here

- OU Menu branding: dialog title, plugin name, and OU Linux logo.
- Custom panel button icon using the OU Linux mascot.
- A **System Language Settings** tab in Properties for selecting the session
  language through `~/.xsessionrc`.
- A **Panel Preferences** tab with a panel selector, **+ / -** buttons to add or
  remove panels, and **Display**, **Appearance** and **Items** sub-tabs mirroring
  the native Xfce Panel Preferences dialog. All controls are stored directly in
  xfconf: mode, lock, autohide, reserve space, span monitors, row size, number of
  rows, border width, automatic length, background style and colour, opacity,
  icon size, dark mode, and the panel item list with Add, Configure and Remove
  actions.

![Panel Preferences tab](assets/panel-preferences.png)
- An **OU Setting** entry in the desktop right-click menu, directly below
  *Desktop Settings*.
- A clickable **OU Setting** entry and an **Applications** entry in the
  panel icon's right-click menu; the default *Properties* entry is removed.
- Panel-side remote event support used by `xfce4-popup-meowmenu --settings`.
- An **Opacity** page: panel opacity fades only backgrounds — including the
  tasklist buttons and workspace switcher — while panel icons and fonts stay
  fully opaque. Menu opacity fades only the menu background. A "Restart panel
  to apply" button reloads the panel widgets after a change.
- A **Day / Night mode** choice that applies Adwaita / Adwaita-dark system-wide.
  Desktop right-click menu opacity is always available (no night-mode requirement)
  and also fades desktop icon label backgrounds; a "Restart desktop to apply" button
  reloads xfdesktop so both take effect.
- A **Quick settings opacity** slider that controls the OU Quick Settings popup.
  All opacity controls live only on this page; they were removed from General and
  from Panel Preferences > Appearance.
- The saved opacity is applied automatically once per session. Do not run an
  external watcher that restarts `xfce4-panel` whenever `background-rgba`
  changes: the startup nudge would be seen as a change and cause a restart loop.

- A **Theme** page: choose the GTK and icon theme from installed themes and apply
  it to both XFCE and GNOME settings; **Refresh themes** rescans after a new theme
  is installed. When a theme ships its own desktop and login wallpapers, checkboxes
  apply them together with the theme; those images also appear in the background
  selectors. The same page sets the XFCE desktop background and the LightDM
  login background from installed OU artwork or **Browse...** for any image file.
  Custom images are copied to `/usr/share/backgrounds/ou-custom/` by a
  polkit-authorized root helper so the greeter can render them, and choices are
  remembered in `~/.config/ou-wallpapers`.

![Opacity settings](assets/opacity.png)

## Build

```bash
meson setup build
meson compile -C build
meson install -C build
```

The default Meson prefix is `/usr/local`. Image builders that install into the
conventional panel paths can configure with `meson setup build --prefix=/usr`,
or use `dev/install.sh --prefix=/usr`; the Wallpaper helper and its polkit rule
are installed in both cases. After installation, restart the panel with
`xfce4-panel -r`.

## Documentation

- [Keyboard navigation](docs/keyboard-navigation.md)
- [Support and compatibility](docs/support.md)
- [Known limitations](docs/known-limitations.md)
- [Testing checklist](docs/testing.md)
- [Translation status](docs/translations.md)

Both X11 and Wayland sessions are covered by the documentation.

## Downloads

Releases provide native packages for Ubuntu, Debian and Fedora, plus a source archive with `SHA256SUMS`.
Arch packages are published to the AUR and are not attached to GitHub releases.

MeowMenu was developed with AI assistance; every change is maintainer-reviewed.

## Credits

- [Xfce](https://xfce.org/) — the desktop environment and panel this plugin is built for.
- [Meow Menu](https://github.com/matteobonanomi/xfce4-meowmenu-plugin) — Matteo Bonanomi
- [Xfce Whisker Menu](https://gitlab.xfce.org/panel-plugins/xfce4-whiskermenu-plugin) — Graeme Gott, original Whisker Menu

This project remains licensed under GPL-2.0-or-later.
