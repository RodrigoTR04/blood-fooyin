# What's missing

What the C++ version has and this one doesn't, or does differently, from going through all of its source files, settings,
actions, layout parts, script names and texts. What loses or hides music or data is first, and then what's noticed the
soonest. Something is taken out of here once it's done.

It was found by reading, so look for a thing once more before building it. `NEW` and other names with numbers are from the
lists that were used for that.

## 1. Anything that loses or hides music or data

## 2. Noticed at once

### 18. Toolbars
- C++: Movable, lockable toolbars saved with layouts, and a menu bar that can be moved (src/gui/toolbarmanager.cpp).
- Port: Toolbars around the layout, locked or moved, with a menu bar that can be in one (blood/app/toolbars.blood).
- Build: A toolbar that's dragged out as a window of its own.
- Depends on: Nothing.

### 27. Artwork: searching, saving, viewing, copying
- C++: Scripts for what is searched, a match threshold to choose, Last.fm among the sources, order and options per source, save method per kind (embed or folder; default %path%, cover/back/artist, format, quality), copy and paste, export to a chosen name, zoom viewer, picture info, remove all, thumbnail cache settings, fade on change, placeholders with theme icons, track choice (src/gui/artwork/).
- Port: Searching at four sites by hand or by itself, how alike it has to be, saving in files or in a folder by scripts for each kind, formats, own pictures for missing ones, extracting, removing one kind or all, a viewer with zoom, all on the settings page too (blood/app/covers.blood, blood/app/artwork.blood, blood/app/prefs.blood).
- Build: Copying and pasting pictures, since Blood's clipboard only has text; how many files have a picture if they aren't the same; a cache on the disk.
- Depends on: Choosers for export.

## 3. Noticed in regular use

### 46. Fonts, appearance and adaptive colours of themes
- C++: Font choosers, separate presets for fonts and appearance, an appearance editor for every control type (about 40 pages of shapes, borders, gradients, animation), Qt styles, light/dark detection (src/gui/theme/editor/themeappearancedialog.cpp:80, src/gui/settings/guithemespage.cpp).
- Port: Every colour the window has can be mixed, kept as a theme and saved as .fyt (blood/app/paint.blood), or be the desktop's; fonts are chosen in a window for that (blood/app/font_page.blood) and come with theme files. The appearance in theme files is read but not used.
- Build: The appearance editor is about Qt's controls, so most of its pages have nothing here to change; corners, borders and spacing of buttons and panels would be.
- Depends on: Nothing.

### 54. Settings that nothing is behind yet
- C++: Each control of its settings pages works (src/gui/settings).
- Port: All pages are there with their controls. Greyed out are the sizes of caches, how many tracks a list loads at once, Qt's styles, plugins, and what belongs to ALSA and PipeWire. On the advanced page, these can be changed but do nothing: the limit for pictures, compressing tags in memory, trying all readers, and resampling for a device, which the sound server does.
- Build: Nothing for most of these, since there's no such thing here.
- Depends on: Nothing.

## 4. Noticed by some users

### 62. Script editor and reference
- C++: Highlighting with own colours, completion, function hints, parse tree, line numbers, open from any script field; the reference also lists formatting tags, operators, quoted text (src/gui/scripting/scripteditor.cpp).
- Port: The script in its colours, how it's built, everything it can use, hints and settings, and a button for it in every field with a script (blood/app/script_page.blood). It's typed in one line above that.
- Build: Typing right in the coloured text, which Blood's text fields can't show, and with that the marks for brackets and the current line.
- Depends on: Toolkit text editor.

### 65. Audio output and decoding settings
- C++: Outputs: PipeWire, ALSA, JACK, SDL, PulseAudio; auto-resample switch, resampler order, decode watermarks, device refresh interval, output bit depth choices, per-device profiles with mark for missing devices, decoder and tag-reader order and switches, FFmpeg options, live VBR bit rate (src/plugins/alsa/alsaoutput.cpp:254, src/gui/settings/playback/outputpage.cpp).
- Port: PulseAudio only, chosen device, per-device bit depth and preset, how often devices are looked for (blood/audio/output.blood).
- Build: Decide whether another backend is wanted; then ALSA. The order of decoders.
- Depends on: Nothing.

### 68. Network: proxy and streams
- C++: Proxy mode, type, host, port, authentication; read-ahead 2048 kB, decoded buffer 6000 ms, prebuffer, open timeout 8000 ms (1000-120000); HLS variant by bandwidth; cancellation (src/gui/settings/networkpage.cpp:41, src/core/network/).
- Port: Stations are read ahead in a thread of their own, with the C++ version's times and sizes (blood/audio/feed.blood). A proxy over HTTP or SOCKS5 is used for everything that's asked for, and one over HTTP for stations (blood/online/proxy.blood).
- Build: Stations through SOCKS5, which FFmpeg can't do.
- Depends on: Nothing.

## 5. Rarely noticed, or out of scope

### 77. Translations
- C++: Full catalogues for about 30 languages, system language by default (data/translations/fooyin_de.ts, src/core/translationloader.cpp).
- Port: The same files are offered but cover few of the port's texts; the desktop's language is used at first (blood/app/language.blood).
- Build: New catalogues for the port's wording, from translators.
- Depends on: The rest of this list.

### 79. Plugins, Qt-only behaviour and internal structure (accepted or nothing to build)
- C++: Plugin loading and pages, Qt styles and image limits, Qt action and menu containers, database wrappers, settings plumbing.
- Port: Out of scope (blood/PORTING.md:53) or done another way.
- Build: Nothing unless the decision changes.
- Depends on: None.
