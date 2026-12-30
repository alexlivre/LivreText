# LivreText

**LivreText** is a simple text editor focused on session management, keeping track of changes and state even if you quit the application — including drafts you have never saved to a file.

> **Unofficial Fork Notice:** LivreText is an independent, unofficial fork maintained by **AlexLivre**, based on [GNOME Text Editor](https://gitlab.gnome.org/GNOME/gnome-text-editor). It is **not affiliated with, sponsored by, or endorsed by the GNOME Foundation**.

## Features

- A simple editor focused on a solid default experience
- Syntax highlighting for common programming languages
- Search & Replace with PCRE2-based regular expressions
- Inline spell checking
- Document printing
- Desktop integration including dark mode and persistent session state
- Support for `.editorconfig` and modelines
- Integrated Vim keybindings

## Identifiers

- **Repository:** `LivreText`
- **App Name:** `LivreText`
- **App ID (release):** `dev.alexlivre.LivreText`
- **App ID (development):** `dev.alexlivre.LivreText.Devel`
- **Binary / gettext domain:** `livretext`

Because the App ID, GSettings schema, D-Bus service, and data directory are separated from upstream, LivreText can be installed alongside GNOME Text Editor without conflicts.

## Dependencies

- GTK 4.25 or newer
- GtkSourceView 5.23 or newer
- Libadwaita 1.10 or newer
- Libspelling 1.0 or newer
- `libeditorconfig` (optional, for `.editorconfig` support)

Refer to [dev.alexlivre.LivreText.Devel.json](dev.alexlivre.LivreText.Devel.json) for Flatpak build details.

## Building with Meson

```bash
meson setup builddir
meson compile -C builddir
meson test -C builddir
```

## Notes for Public Release

- The bundled application icons in `data/icons/`, `data/macos/`, `build-aux/win32/`, and `help/C/media/` are currently inherited from upstream; replacing them with custom LivreText artwork is recommended before distributing publicly.
- The URLs in `meson.build`, `meson_options.txt`, and `data/dev.alexlivre.LivreText.metainfo.xml.in.in` currently point to `https://github.com/alexlivre/LivreText` as a placeholder — update them once the remote repository is published.

## License & Credits

LivreText is free software distributed under the **GNU General Public License v3.0 or later (GPL-3.0-or-later)**. See [COPYING](COPYING) for full license terms.

Original work:
- Copyright © 2020–2025 Christian Hergert and GNOME Text Editor contributors.
- Original upstream repository: <https://gitlab.gnome.org/GNOME/gnome-text-editor>

Fork modifications:
- Rebranded identifiers, metadata, and defaults to LivreText (`dev.alexlivre.LivreText`).

## Trademark Notice

GNOME and the GNOME logo are registered trademarks or trademarks of the GNOME Foundation in the United States and other countries. References to GNOME Text Editor in this repository are purely factual to identify the upstream project from which this fork was derived.
