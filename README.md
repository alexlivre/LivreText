# LivreText

**LivreText** (`v1.0.0`) is a lightweight native GTK4 text editor focused on effortless session management (**hot exit**) and clean inline **Markdown** styling — keeping drafts and open tabs intact even if you close the app without saving.

> **Unofficial Fork Notice:** LivreText is an independent, unofficial fork maintained by **AlexLivre (Alex Santos)**, based on [GNOME Text Editor](https://gitlab.gnome.org/GNOME/gnome-text-editor). It is **not affiliated with, sponsored by, or endorsed by the GNOME Foundation**.

## Features

- **Hot Exit & Persistent Sessions:** Close windows (`×` / `Alt+F4`) or quit (`Ctrl+Q`) immediately without save prompts — reopen right where you left off with the same tabs, order, active tab, cursor position, syntax language, and unsaved drafts (while individual tab close via `Ctrl+W` still asks to confirm, and `--standalone` / `--ignore-session` / `restore-session=false` stay protected).
- **Minimalist Inline Markdown Styling:** Opening `.md` files applies clean proportional typography, scaled bold headings, bold/italic/strikethrough, inline & fenced code blocks, lists, blockquotes, links, and dimmed syntax markers — while keeping 100% of the raw Markdown (including image syntax like `![alt](img.png)`) editable and untouched on disk. Zero extra toolbars, zero preview panes.
- **No Persistent Copy Leaks:** Drafts are removed as soon as you save the backing file (`Ctrl+S`); undo/redo history stays strictly in memory.
- Syntax highlighting for common programming languages (GtkSourceView 5)
- Search & Replace with PCRE2-based regular expressions
- Inline spell checking (Libspelling)
- Document printing, dark/light recoloring, `.editorconfig`, modelines, and optional Vim keybindings

## Identifiers

- **Version:** `1.0.0`
- **Repository:** `https://github.com/alexlivre/LivreText`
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

Refer to [dev.alexlivre.LivreText.Devel.json](dev.alexlivre.LivreText.Devel.json) for the Flatpak manifest.

## Building

### With Flatpak Builder (recommended)

```bash
flatpak remote-add --user --if-not-exists gnome-nightly https://nightly.gnome.org/gnome-nightly.flatpakrepo
flatpak install --user gnome-nightly org.gnome.Platform//master org.gnome.Sdk//master
flatpak run org.flatpak.Builder --user --install --force-clean --disable-rofiles-fuse build-flatpak dev.alexlivre.LivreText.Devel.json
flatpak run dev.alexlivre.LivreText.Devel
```

### With Meson

```bash
meson setup builddir
meson compile -C builddir
meson test -C builddir
```

## Notes

- Bundled application icons in `data/icons/`, `data/macos/`, `build-aux/win32/`, and `help/C/media/` are currently inherited from upstream; custom LivreText artwork is planned for a future release.

## License & Credits

LivreText is free software distributed under the **GNU General Public License v3.0 or later (GPL-3.0-or-later)**. See [COPYING](COPYING) for full license terms.

### Upstream Credits (GNOME Text Editor)
- Copyright © 2020–2025 Christian Hergert and GNOME Text Editor contributors.
- Developers: Christian Hergert, Christopher Davis, Günther Wagner, Lukáš Tyrychtr, Matthias Clasen, Michael Catanzaro, Nick Richards, scootergrisen, vanadiae, and all translation contributors.
- Designers: Allan Day, Jakub Steiner, Tobias Bernard.
- Documenters: Anders Jonsson, Christian Hergert, Günther Wagner.
- Upstream repository: <https://gitlab.gnome.org/GNOME/gnome-text-editor>

### Fork Maintainer
- Copyright © 2026 Alex Santos (**AlexLivre**) — <https://alexlivre.dev>
- Modifications: rebranded identifiers (`dev.alexlivre.LivreText`), independent versioning (`1.0.0`), hot exit session restore improvements, and minimalist inline Markdown styling (`EditorMarkdownStyler`).

## Trademark Notice

GNOME and the GNOME logo are registered trademarks or trademarks of the GNOME Foundation in the United States and other countries. References to GNOME Text Editor in this repository are purely factual to identify the upstream project from which this fork was derived.
