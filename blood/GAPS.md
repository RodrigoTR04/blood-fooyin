# What's missing

What the C++ version has and this one doesn't, or does differently, from going through all of its source files, settings,
actions, layout parts, script names and texts. What loses or hides music or data is first, and then what's noticed the
soonest. Something is taken out of here once it's done.

It was found by reading, so look for a thing once more before building it. `NEW` and other names with numbers are from the
lists that were used for that.

## 1. Anything that loses or hides music or data

### 12. Tag reading and writing that differs: text, ratings, counts
- C++: APE tag schemes for MP3 (ID3v2+ID3v1 default, ID3v2, APE+ID3v1, APE); ID3v2.3 values split on ";" by a switch (default on); a preferred fallback encoding (auto or Windows-1251); choosable tag names for text ratings and counts (FMPS_RATING/RATING, FMPS_PLAYCOUNT/PLAYCOUNT by default); a POPM owner kept on rewrite; Opus header modes track, album (default), leave null (src/core/engine/input/taglibparser.cpp, ratingtagpolicy.cpp, tagpolicy.cpp).
- Port: APE and ID3 schemes, with those that are there changed together, the fallback encoding and guessing the usual ones, splitting ID3v2.3 values, names of rating and count tags and whose POPM it is can be chosen (blood/app/advanced.blood, blood/audio/ape.blood, blood/audio/encoding.blood).
- Build: Timed ID3 titles in streams.
- Depends on: Nothing.

## 2. Noticed at once

### 18. Toolbars
- C++: Movable, lockable toolbars saved with layouts, and a menu bar that can be moved (src/gui/toolbarmanager.cpp).
- Port: Toolbars around the layout, locked or moved, with a menu bar that can be in one (blood/app/toolbars.blood).
- Build: A toolbar that's dragged out as a window of its own.
- Depends on: Nothing.

### 19. Dragging from and to other programs
- C++: Files from a file manager can be dropped on lists and tabs, and tracks dragged out of them; dragging tabs, tree nodes and filters; rubber-band selection (src/gui/playlist/playlistview.cpp).
- Port: Files are dropped on lists, tabs, the queue and for new playlists, on X11 and Wayland, and tracks are dragged out on Wayland (blood/desktop/drops.c, blood/app/drag.blood).
- Build: Dragging tracks out on X11; dropping tree nodes and filters on other programs.
- Depends on: Nothing.

### 27. Artwork: searching, saving, viewing, copying
- C++: Scripts for what is searched, a match threshold to choose, Last.fm among the sources, order and options per source, save method per kind (embed or folder; default %path%, cover/back/artist, format, quality), copy and paste, export to a chosen name, zoom viewer, picture info, remove all, thumbnail cache settings, fade on change, placeholders with theme icons, track choice (src/gui/artwork/).
- Port: Searching at four sites by hand or by itself, how alike it has to be, saving in files or in a folder by scripts for each kind, formats, own pictures for missing ones, extracting, removing one kind or all, a viewer with zoom, all on the settings page too (blood/app/covers.blood, blood/app/artwork.blood, blood/app/prefs.blood).
- Build: Copying and pasting pictures, since Blood's clipboard only has text; how many files have a picture if they aren't the same; a cache on the disk.
- Depends on: Choosers for export.

## 3. Noticed in regular use

### 30. Filter columns and saved library filters
- C++: A column manager with presets, several filter groups, click actions and a playlist following the choice, a track viewer part, appearance options; saved library filters that narrow every view and can be combined (src/gui/filters, src/core/library/musiclibrary.cpp:32).
- Port: Filter columns with presets, looks, groups that open below, click actions, results in a playlist, groups of filters and a list of what they've left (blood/app/filters.blood, blood/app/editing.blood, blood/app/track_viewer.blood); kept searches as tabs or in a box, which narrow every view (blood/app/searches.blood).
- Build: A window for all columns at once; own columns in the track viewer.
- Depends on: Nothing.

### 33. Layout editing
- C++: Switching layouts moves the parts there, and what's imported can be chosen (src/gui/layout/layoutdragcontroller.cpp:119).
- Port: Everything about arranging, with notes that say what a drop would do, a page with each layout's options, space around parts, renaming and copies, windows for importing and exporting (blood/app/editing.blood, blood/app/layout_page.blood, blood/app/layout_files.blood). Trees, folder lists, queues and lyrics can be there several times but show the same.
- Build: A state of its own for each of those; fonts that come along with a layout; moving a picture of the old layout and not only a colour.
- Depends on: Nothing.

### 39. Global shortcuts without a portal
- C++: An X11 backend, preferred keys for the portal, an id column, a choice of what the mouse buttons do (src/gui/settings/shortcuts, src/plugins/globalhotkeys).
- Port: An action table with keys and portal shortcuts, which suggests the keys to the desktop (blood/app/keys.blood, blood/desktop/global.blood). The back and forward mouse buttons go to the track before and after, as in the C++ version.
- Build: Keys that work everywhere on X11 without the portal.
- Depends on: Nothing.

### 41. Lyrics display
- C++: Progressive fill of word or line, centring of first and last line, margins, fonts per state, scrollbar, automatic scroll of unsynced lyrics, its own window, a script for the current line (src/plugins/lyrics/lyricswidget.cpp:175).
- Port: Fonts for each state, margins, centring, filling and scrolling, for all lyrics parts together (blood/app/lyrics_looks.blood).
- Build: Settings of its own for a second lyrics part.
- Depends on: Per-part settings.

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

### 59. projectM
- C++: Chosen preset categories, several preset folders, recursion switch, frame rate (60), mesh width and height, own window and visual-only full screen, random preset now (src/plugins/projectm/).
- Port: The same settings: several folders, categories, frame rate, mesh, cuts, random and full screen, in a window of its own too (blood/app/scenes.blood).
- Build: Kept presets by category.
- Depends on: Multi-window.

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

### 66. DSP chains
- C++: Any DSP any number of times, separate per-track and master chains, a DSP list selector, effect panels as layout parts, silence skipping with its length and level, conversion of some rates only by a typed list (src/core/engine/dsp/dspchainstore.cpp:123).
- Port: Six effects, once each, in any order, with sound presets on the page for them, how long and how quiet a silence is that's skipped, any rates that aren't converted, and the same ranges for speed and pitch (blood/app/equaliser.blood).
- Build: Effects more than once, and those after mixing.
- Depends on: Nothing.

### 68. Network: proxy and streams
- C++: Proxy mode, type, host, port, authentication; read-ahead 2048 kB, decoded buffer 6000 ms, prebuffer, open timeout 8000 ms (1000-120000); HLS variant by bandwidth; cancellation (src/gui/settings/networkpage.cpp:41, src/core/network/).
- Port: Stations are read ahead in a thread of their own, with the C++ version's times and sizes (blood/audio/feed.blood). A proxy over HTTP or SOCKS5 is used for everything that's asked for, and one over HTTP for stations (blood/online/proxy.blood).
- Build: Stations through SOCKS5, which FFmpeg can't do.
- Depends on: Nothing.

### 69. Scrobbling
- C++: Any number of named ListenBrainz servers with test button, delay 0-600 s, album artist as a script, per-service loves, import plays and loves including removals, browser callback login, pending entries keep radio flag (src/plugins/scrobbler/).
- Port: Accounts and any number of own servers, tried before they're kept, with loves and plays chosen for each (blood/app/services_page.blood). Logging in is confirmed with "I've allowed it".
- Build: Logging in without that button.
- Depends on: Nothing.

### 72. Audio CD
- C++: Refuses mixed-mode discs with a message, drive-in-use reservation, padded frame and corrected/failed read counts, read-speed support message, AccurateRip check while copying with database checksums, editing all fields, reporting (src/plugins/cdda/).
- Port: Play, add, copy, look up names, compare, read offset, secure mode, speed (blood/app/cds.blood).
- Build: How often reading was corrected or failed, and messages for that.
- Depends on: Nothing.

### 76. Messages and progress
- C++: Log with levels, level choice, wrapping, copy; a dismissable banner; progress with elapsed and estimated time (src/gui/logging/logwidget.cpp, widgets/elapsedprogressdialog.cpp).
- Port: A list with levels, a level to choose, wrapping, copying, find and save (blood/app/messages.blood), and how long jobs have taken and will take (blood/app/timing.blood).
- Build: A banner over the window for errors.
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
