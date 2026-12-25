# What's missing

What the C++ version has and this one doesn't, or does differently, from going through all of its source files, settings,
actions, layout parts, script names and texts. What loses or hides music or data is first, and then what's noticed the
soonest. Something is taken out of here once it's done.

It was found by reading, so look for a thing once more before building it. `NEW` and other names with numbers are from the
lists that were used for that.

## 1. Anything that loses or hides music or data

### 12. Tag reading and writing that differs: text, ratings, counts
- C++: APE tag schemes for MP3 (ID3v2+ID3v1 default, ID3v2, APE+ID3v1, APE); ID3v2.3 values split on ";" by a switch (default on); a preferred fallback encoding (auto or Windows-1251); choosable tag names for text ratings and counts (FMPS_RATING/RATING, FMPS_PLAYCOUNT/PLAYCOUNT by default); a POPM owner kept on rewrite; Opus header modes track, album (default), leave null (src/core/engine/input/taglibparser.cpp, ratingtagpolicy.cpp, tagpolicy.cpp).
- Port: APE and ID3 schemes, the fallback encoding, splitting ID3v2.3 values, names of rating and count tags and whose POPM it is can be chosen (blood/app/advanced.blood, blood/audio/ape.blood).
- Build: Guessing Greek, Hebrew, Arabic, Turkish and KOI8-R text. Timed ID3 titles in streams. APE tags that are there already aren't changed, only ID3 ones.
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

### 21. Playlist tabs and organiser: looks
- C++: Tabs with script titles, their position, close and clear buttons, double click actions and drag order; an organiser with its own scripts and colours, sorting of everything and empty groups (src/gui/playlist/playlisttabs.cpp, organiser/).
- Port: Tabs with menus and closing by the middle button; a playlists page with find, order, lengths and groups that can be renamed, ordered, taken apart and deleted (blood/app/switcher.blood). What's folded is forgotten at the end.
- Build: Tab options, dragging tabs, remembering what's folded.
- Depends on: Nothing.

### 23. Editing in the list: scripts and layouts
- C++: Editors placed by scripts, ratings filled in while pointed at, columns with scripts of their own (src/gui/playlist/playlistview.cpp, scripting/inlinetrackeditors.cpp).
- Port: Columns that show one tag can be changed in place, with F2 or by pressing a selected track; stars and love can be pressed (blood/app/cells.blood). In a layout of one's own the field has to be pressed first.
- Build: Placeholders for editors in scripts; the cursor in layouts.
- Depends on: Nothing.

### 25. Fields of the details and the editor
- C++: Configurable detail fields and editor fields (multi-line, several values, separators, edit on a single click), a list of the tracks beside them, where changes to CUE tracks go for each edit, a preview of filling in (src/gui/dialog/propertiesdialog.cpp, selectioninfo/, plugins/tageditor).
- Port: Which fields there are, with several values or lines, the tracks beside them, and ReplayGain for each track (blood/app/field_lists.blood, blood/app/gain_table.blood).
- Build: Where changes to CUE tracks go for each edit; remembering how wide the window is; copying from the details.
- Depends on: Nothing.

### 27. Artwork: searching, saving, viewing, copying
- C++: Scripts for what is searched, a match threshold to choose, Last.fm among the sources, order and options per source, save method per kind (embed or folder; default %path%, cover/back/artist, format, quality), copy and paste, export to a chosen name, zoom viewer, picture info, remove all, thumbnail cache settings, fade on change, placeholders with theme icons, track choice (src/gui/artwork/).
- Port: Search at four sites by hand, or by itself for what plays without a cover (off by default), embed or save by button, attach by path, extract, remove one kind or all, enlarge (blood/app/covers.blood:149-230, blood/app/artwork.blood:99-120).
- Build: Save-method settings; copy/paste; viewer zoom; source order.
- Depends on: Choosers for export.

## 3. Noticed in regular use

### 30. Filter columns and saved library filters
- C++: A column manager with presets, several filter groups, click actions and a playlist following the choice, a track viewer part, appearance options; saved library filters that narrow every view and can be combined (src/gui/filters, src/core/library/musiclibrary.cpp:32).
- Port: Filter columns with presets, looks, groups that open below, click actions, results in a playlist and groups of filters (blood/app/filters.blood, blood/app/editing.blood); kept searches narrow every view (blood/app/searches.blood). TrackViewer becomes Details.
- Build: A window for all columns at once; several kept searches together.
- Depends on: Nothing.

### 33. Layout editing
- C++: Switching layouts moves the parts there, and what's imported can be chosen (src/gui/layout/layoutdragcontroller.cpp:119).
- Port: Everything about arranging, with notes that say what a drop would do, a page with each layout's options, space around parts, renaming and copies, windows for importing and exporting (blood/app/editing.blood, blood/app/layout_page.blood, blood/app/layout_files.blood). Trees, folder lists, queues and lyrics can be there several times but show the same.
- Build: A state of its own for each of those; fonts that come along with a layout; moving a picture of the old layout and not only a colour.
- Depends on: Nothing.

### 37. Behaviour while stopped, skipping and fades
- C++: crossfade skips the same album by an editable script (default off); mono downmix weighted by channel; mono-to-stereo step; fade and crossfade lengths and curves with preset values (src/core/playback/playbackcursor.cpp:47, playbackordernavigator.cpp:202, src/core/application.cpp:481).
- Port: Lengths, curves, the script for the same album (blood/app/equaliser.blood).
- Build: Fading out first when the player is closed; mixing down by weights for each channel.
- Depends on: Nothing.

### 39. Global shortcuts without a portal
- C++: An X11 backend, preferred keys for the portal, an id column, a choice of what the mouse buttons do (src/gui/settings/shortcuts, src/plugins/globalhotkeys).
- Port: An action table with keys and portal shortcuts (blood/app/keys.blood, blood/desktop/global.blood). The back and forward mouse buttons are fixed to the track before and after.
- Build: Preferred keys; X11 only if wanted.
- Depends on: Nothing.

### 41. Lyrics display
- C++: Progressive fill of word or line, centring of first and last line, margins, fonts per state, scrollbar, automatic scroll of unsynced lyrics, its own window, a script for the current line (src/plugins/lyrics/lyricswidget.cpp:175).
- Port: Fonts for each state, margins, centring, filling and scrolling, for all lyrics parts together (blood/app/lyrics_looks.blood).
- Build: Settings of its own for a second lyrics part.
- Depends on: Per-part settings.

### 42. Lyrics searching and saving
- C++: Save schemes (manual, autosave, after 60 s), save formats and tag names, folder and file name scripts, conflict policy, save all; search rules (skip remaining, skip external if local, skip script), match threshold 75, source order including local, search history, quick search, results marked by timing (src/plugins/lyrics/settings).
- Port: Where lyrics are looked for and saved, in which order and when, and a table of what each site found, with a preview and an order (blood/app/lyrics.blood).
- Build: The searches used before; a threshold to choose.
- Depends on: Nothing.

### 45. Internet radio: stations and lists
- C++: A details view, the directory page, columns for language, votes and clicks, an icon grid with captions, a filter bar with lists of countries, languages, tags, codecs and bit rates, hide broken, import options, renaming kept searches (src/plugins/radiobrowser/radiostationdialog.cpp:54, radiobrowserwidget.cpp).
- Port: Everything of the C++ version: filters, details, trying an address before it's kept, columns, pictures in a grid, import and export (blood/app/radio.blood, blood/app/station_page.blood, blood/app/radio_filters.blood).
- Build: Remembering the last search from one start to the next; station numbers in imported files.
- Depends on: Nothing.

### 46. Fonts, appearance and adaptive colours of themes
- C++: Font choosers, separate presets for fonts and appearance, an appearance editor for every control type (about 40 pages of shapes, borders, gradients, animation), Qt styles, light/dark detection (src/gui/theme/editor/themeappearancedialog.cpp:80, src/gui/settings/guithemespage.cpp).
- Port: Every colour the window has can be mixed, kept as a theme and saved as .fyt (blood/app/paint.blood); font names are typed. Fonts and appearance in theme files are read but not used.
- Build: A font chooser, fonts from theme files, light or dark as the desktop. The appearance editor is about Qt's controls, so most of its pages have nothing here to change; corners, borders and spacing of buttons and panels would be.
- Depends on: Nothing.

### 47. Rating and love symbols and editors
- C++: Own loved and unloved symbols, colours and sizes per star level, symbol fonts, hover-only editors, hover preview, arrow and delete keys, mixed state (src/gui/settings/guitrackdisplaypage.cpp, src/utils/starrating.cpp).
- Port: Own symbols for stars and hearts, with their colours, sizes and fonts (blood/app/texts.blood).
- Build: Editors that only show while pointed at.
- Depends on: Nothing.

### 48. Icons and tooltips
- C++: Icon themes (system, light, dark), application icon choice, icon picker for buttons; tooltips on controls, the seek bar and the volume (src/gui/iconloader.cpp:59, src/gui/widgets/tooltip.cpp).
- Port: The C++ version's icons and tooltips on most buttons (blood/app/icon_pictures.blood, blood/app/tips.blood).
- Build: Icons of the desktop's theme; the menu that opens over the volume button.
- Depends on: Nothing.

### 52. Autoplaylists
- C++: Nested rule groups with and/or/xor, "match any", limit and randomise controls, any-tag field, file created, editing a value list, full preview table, saved queries with overwrite prompt, reset (src/gui/autoplaylist/).
- Port: Rules in groups within groups that fold, about any tag too, mixing at random, a preview beside them, or the search as it's written (blood/app/auto_page.blood, blood/core/playlist/tree.blood).
- Build: Values one by one in a list; the preview's width.
- Depends on: Nothing.

### 53. Scripting: variables and links that give nothing
- C++: %createdtime%, %input_decoder%, the queue's state, %playlist_elapsed%, queue mode; links made by $applink start a program; <i> <u> <s> <font> are drawn (src/core/scripting/scriptregistry.cpp:272).
- Port: All variables and links (blood/core/script). Programs are only started after a question.
- Build: Pictures inside other text.
- Depends on: Nothing.

### 54. Settings that nothing is behind yet
- C++: Each control of its settings pages works (src/gui/settings).
- Port: All pages are there with their controls. Greyed out are another icon of the program, fonts for star and heart symbols, sizes of caches, Qt's styles and what belongs to ALSA and PipeWire. On the advanced page, these can be changed but do nothing: the limit for pictures, compressing tags in memory, trying all readers, and resampling for a device, which the sound server does.
- Build: What's behind each.
- Depends on: Nothing.

### 55. ReplayGain scanning
- C++: Opus header gain dialog (target volume, only louder), set header gain by hand, scan progress with elapsed time, results dialog, preamp range and step (src/plugins/rgscanner/).
- Port: Measure per track, album or by tags, with how long that takes, save or remove, where the gain of Opus files goes, and the window for setting it to a loudness (blood/app/gain.blood, blood/app/opus_page.blood).
- Build: Nothing that's known.
- Depends on: Nothing.

### 56. Converter
- C++: Encoder profiles with encoder choice, a results table per file, own DSP chain and preamp, ask per duplicate, preset import/export, settings reset, parallel count, show converted files, float formats, prevent clipping, choice of folder at start, Convert-last and per-preset actions (src/gui/conversion/).
- Port: The same window: formats, encoders of one's own, places, processing with an own chain, presets that can be exported, asking for files that are there already, up to eight files at a time, and menus that convert at once (blood/app/convert_page.blood, blood/app/convert_file.blood).
- Build: The notes that say why CUE sheets can't be written.
- Depends on: Nothing.

### 57. File operations
- C++: Operation presets as actions, delete the playing file, switches for confirmation and trash, permanent delete of source archives, pending counts (src/plugins/fileops/).
- Port: The same window, which shows at once what would be done, presets in the menus, deleting with a question (blood/app/organise.blood).
- Build: The places used before; pausing halfway.
- Depends on: Keys.

### 58. Metadata lookup
- C++: A change list with old and new values before applying, clear-and-apply (confirmed), write genres and release ids switches, original release date for DATE, date/country/label/catalogue columns, match confidence, drag matching, warnings on doubtful matches, typed release id or TOC, open release page, cancel (src/gui/metadatalookup/metadatalookupdialog.cpp:126).
- Port: The same window with releases, both lists of tracks, options and every change (blood/app/lookup.blood). It hasn't been tried against the real site since it was rebuilt.
- Build: Moving the borders between the lists; progress while files are written.
- Depends on: Nothing.

## 4. Noticed by some users

### 59. projectM
- C++: Chosen preset categories, several preset folders, recursion switch, frame rate (60), mesh width and height, own window and visual-only full screen, random preset now (src/plugins/projectm/).
- Port: Several folders, categories, frame rate, random and full screen (blood/app/scenes.blood).
- Build: A window of its own; kept presets by category.
- Depends on: Multi-window.

### 61. Shared statistics between copies of a track
- C++: Regroup by script with merge and split policies, choose statistics to reset for a group, preview, write to file tags, cancel, progress (src/gui/trackstatisticsdialog.cpp).
- Port: The same window: script, policies, preview and writing to file tags (blood/app/sharing.blood). What's known of tracks that aren't in the library any more is kept, not discarded.
- Build: An error for each step.
- Depends on: Nothing.

### 62. Script editor and reference
- C++: Highlighting with own colours, completion, function hints, parse tree, line numbers, open from any script field; the reference also lists formatting tags, operators, quoted text (src/gui/scripting/scripteditor.cpp).
- Port: The script in its colours, how it's built, everything it can use, hints and settings, and a button for it in every field with a script (blood/app/script_page.blood). It's typed in one line above that.
- Build: Typing right in the coloured text, which Blood's text fields can't show, and with that the marks for brackets and the current line.
- Depends on: Toolkit text editor.

### 64. Library folders and scanning options
- C++: Changes to files watched apart from folders, how many files a scan found, exclusions for one library, reading only what changed (src/gui/settings/library/librarygeneralpage.cpp).
- Port: Watching, for changes inside of files too, looking at the start, types, what a scan came to, and a window for each folder with what's left out (blood/app/folders.blood, blood/app/left_out.blood).
- Build: Exclusions as a choice for each of several libraries of the same folder.
- Depends on: Nothing.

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

### 70. Discord
- C++: Own application id, artwork upload with retention (24 h), source order MusicBrainz/upload, small state icon choice (src/plugins/discord/).
- Port: Fixed id, Cover Art Archive by MusicBrainz id only (blood/app/telling.blood:75-84).
- Build: Upload own covers (needs a decision: sends files to a third party), client id.
- Depends on: Nothing.

### 72. Audio CD
- C++: Refuses mixed-mode discs with a message, drive-in-use reservation, padded frame and corrected/failed read counts, read-speed support message, AccurateRip check while copying with database checksums, editing all fields, reporting (src/plugins/cdda/).
- Port: Play, add, copy, look up names, compare, read offset, secure mode, speed (blood/app/cds.blood).
- Build: How often reading was corrected or failed, and messages for that.
- Depends on: Nothing.

### 74. Quick tags and run services
- C++: More than nine quick buttons in menus, incomplete entries reported; services reorderable, names evaluated as scripts, program chooser, validation (src/plugins/quicktagger, runservices).
- Port: Tags and services edited on their pages, which say what's missing, reordered there, in the menus of tracks, names of services as scripts (blood/app/quick.blood).
- Build: A chooser for programs; keys for more than nine.
- Depends on: Context menus.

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

### 78. About, help and packaging notes
- C++: About dialog with licence, help links, software-centre metadata, Flatpak help text (src/gui/dialog/aboutdialog.cpp:78).
- Port: An About window without the program's icon.
- Build: The icon there, and metainfo.
- Depends on: Nothing.

### 79. Plugins, Qt-only behaviour and internal structure (accepted or nothing to build)
- C++: Plugin loading and pages, Qt styles and image limits, Qt action and menu containers, database wrappers, settings plumbing.
- Port: Out of scope (blood/PORTING.md:53) or done another way.
- Build: Nothing unless the decision changes.
- Depends on: None.
