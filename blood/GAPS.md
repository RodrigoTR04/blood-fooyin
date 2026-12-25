# What's missing

What the C++ version has and this one doesn't, or does differently, from going through all of its source files, settings,
actions, layout parts, script names and texts. What loses or hides music or data is first, and then what's noticed the
soonest. Something is taken out of here once it's done.

It was found by reading, so look for a thing once more before building it. `NEW` and other names with numbers are from the
lists that were used for that.

## 1. Anything that loses or hides music or data

### 6. What stations played during one listen
- C++: A listen to a station opens to show the titles it had meanwhile (src/gui/dialog/listeninghistorymodel.cpp).
- Port: Keeps how long stations were heard, and the songs they played in a list of their own.
- Build: Show those songs under the listen they belong to.
- Depends on: Nothing.

### 12. Tag reading and writing that differs: text, ratings, counts
- C++: APE tag schemes for MP3 (ID3v2+ID3v1 default, ID3v2, APE+ID3v1, APE); ID3v2.3 values split on ";" by a switch (default on); a preferred fallback encoding (auto or Windows-1251); choosable tag names for text ratings and counts (FMPS_RATING/RATING, FMPS_PLAYCOUNT/PLAYCOUNT by default); a POPM owner kept on rewrite; Opus header modes track, album (default), leave null (src/core/engine/input/taglibparser.cpp, ratingtagpolicy.cpp, tagpolicy.cpp).
- Port: APE and ID3 schemes, the fallback encoding, splitting ID3v2.3 values, names of rating and count tags and whose POPM it is can be chosen (blood/app/advanced.blood, blood/audio/ape.blood).
- Build: Guessing Greek, Hebrew, Arabic, Turkish and KOI8-R text. Timed ID3 titles in streams. APE tags that are there already aren't changed, only ID3 ones.
- Depends on: Nothing.

## 2. Noticed at once

### 18. Toolbars
- C++: Movable, lockable toolbars saved with layouts, and a menu bar that can be moved (src/gui/toolbarmanager.cpp).
- Port: Toolbars around the layout, locked or moved, with a menu bar that can be in one (blood/app/toolbars.blood).
- Build: A toolbar that's dragged out as a window of its own; sort presets and DSP windows as commands.
- Depends on: Nothing.

### 19. Dragging from and to other programs
- C++: Files from a file manager can be dropped on lists and tabs, and tracks dragged out of them; dragging tabs, tree nodes and filters; rubber-band selection (src/gui/playlist/playlistview.cpp).
- Port: Files are dropped on lists, tabs, the queue and for new playlists, on X11 and Wayland, and tracks are dragged out on Wayland (blood/desktop/drops.c, blood/app/drag.blood).
- Build: Dragging tracks out on X11; dropping tree nodes and filters on other programs.
- Depends on: Nothing.

### 20. Presets for the whole playlist view
- C++: Named presets with header, sub-header and row scripts together, "Albums grouped by disc", headers that stay at the top, header artwork and reflections (src/gui/playlist/playlistwidget.cpp:1113, presetregistry.cpp).
- Port: Three header styles with script fields, headers that stay, and presets for headers, columns and orders, each apart (blood/app/heads.blood, blood/app/presets.blood).
- Build: One preset for headers and rows with its columns, what a playlist has changed of it, single-column mode.
- Depends on: Nothing.

### 21. Playlist tabs and organiser: looks
- C++: Tabs with script titles, their position, close and clear buttons, double click actions and drag order; an organiser with its own scripts and colours, sorting of everything and empty groups (src/gui/playlist/playlisttabs.cpp, organiser/).
- Port: Tabs with menus and closing by the middle button; a playlists page with find, order, lengths and groups that can be renamed, ordered, taken apart and deleted (blood/app/switcher.blood). What's folded is forgotten at the end.
- Build: Tab options, dragging tabs, remembering what's folded.
- Depends on: Nothing.

### 22. Saving playlists as files
- C++: Files of removed playlists are deleted or kept, the last state of a deleted one is saved, a format for all of them, saving on exit (src/gui/settings/playlist/playlistsavingpage.cpp, saveplaylistsdialog.cpp).
- Port: Each or all are saved once, or a folder has them all the time as M3U8 or PLS; the files of removed ones go to the trash (blood/app/mirror.blood:69, blood/library/mirror.blood:38).
- Build: The switches for removed playlists.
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

### 28. Library tree
- C++: Grouping manager with several scripts, built-ins that can be changed, row height, icons, artwork, click and middle-click actions, a playlist following the selection, search bar, summary node title, remembered open nodes (src/gui/librarytree).
- Port: Built-in groupings plus kept own ones, double-click plays, "Make a playlist of this" (blood/app/browse.blood:146-255).
- Build: Queue and add actions on nodes; remember expanded nodes; the display choices; editing groupings as a list.
- Depends on: Track commands.

### 29. Folder browser
- C++: Tree or list, back and forward, set as root, icons, a symlink switch, location bar and header that can be hidden, choosable double and middle click, send-to targets (src/gui/dirbrowser/dirbrowser.cpp:183).
- Port: A list with back, up, home, hidden files, play, queue, new playlist and add (blood/app/places.blood:154-175).
- Build: Tree mode, forward, fixed root, click actions, the missing send-to targets.
- Depends on: Track commands.

### 30. Filter columns and saved library filters
- C++: A column manager with presets, several filter groups, click actions and a playlist following the choice, a track viewer part, appearance options; saved library filters that narrow every view and can be combined (src/gui/filters, src/core/library/musiclibrary.cpp:32).
- Port: One definition line beside six presets; one kept search narrows the list and filter columns (blood/app/filters.blood:305-367, blood/app/searches.blood:96). TrackViewer becomes Details.
- Build: Filters that act on every view and combine; column manager; filter groups; track viewer; click actions.
- Depends on: Nothing.

### 31. Expandable album groups in cover grids
- C++: Clicking a cover opens its tracks underneath, with columns, scripts, artwork placement, reflections, animation (src/gui/filters/expansion/). The Gallery layout is built on it.
- Port: Grids and cover flow only (blood/app/tiles.blood:20-32).
- Build: The expanding row; then its options.
- Depends on: Filter columns.

### 32. Cover grid and cover flow appearance
- C++: Caption position and overlay, shape, fit/fill/stretch, gaps and margins, frames, hover, Ctrl+wheel size, a settings dialog for cover flow (src/gui/filters/filterconfigwidget.cpp, coverflowconfigwidget.cpp).
- Port: Cover size 60-400 while arranging; cover flow takes its values from .fyl files only (blood/app/free_draw.blood:497, blood/app/flow.blood:36-52).
- Build: Controls for the flow values already read; caption and scaling choices.
- Depends on: Nothing.

### 33. Layout editing
- C++: Switching layouts moves the parts there, and what's imported can be chosen (src/gui/layout/layoutdragcontroller.cpp:119).
- Port: Everything about arranging, a page with each layout's options, space around parts, renaming and copies, windows for importing and exporting (blood/app/editing.blood, blood/app/layout_page.blood, blood/app/layout_files.blood). Trees, folder lists, queues and lyrics can be there several times but show the same.
- Build: A state of its own for each of those; fonts that come along with a layout; the notes that say what a drop would do; moving a picture of the old layout and not only a colour.
- Depends on: Nothing.

### 34. Settings per widget
- C++: Every visual, list and panel part has its own settings dialog, saved in the layout, with save and reset of defaults (src/gui/dialog/configdialog.cpp:1). Command buttons have icon, style and target.
- Port: Every part has its settings in the layout, over those for all of its kind (blood/app/options.blood).
- Build: The texts of some of those pages, and pages for the smaller parts.
- Depends on: Nothing. Unlocks the LAY rows in visualisations, lyrics and radio.

### 36. Playback controls, A-B repeat, seek and volume
- C++: Choose which transport buttons show and vertical layout; selectors for device, ReplayGain mode and DSP preset in the bar; repeat and shuffle modes set directly (menu); A-B: set A, set B, enable, clear, markers with colour and width, seek on change, from the seek bar; seek steps free (4 s and 30 s), volume step 1% with small 1 and large 5 on the control; mouse wheel over volume and seek bar; rating keys on the stars; "Live" on streams (src/gui/controls, src/gui/widgets/abrepeatcontrols.cpp).
- Port: Buttons for play, stop, next, previous; cycling repeat and shuffle; one A-B button; steps from fixed lists (5% volume); the wheel works over the volume and seek bar (blood/app/icons.blood:99-105, blood/app/habits.blood:164-181).
- Build: Wheel on volume and seek; separate A-B actions and markers; direct mode actions; device and gain drop-downs; free step values.
- Depends on: Nothing.

### 37. Behaviour while stopped, skipping and fades
- C++: crossfade skips the same album by an editable script (default off); mono downmix weighted by channel; mono-to-stereo step; fade and crossfade lengths and curves with preset values (src/core/playback/playbackcursor.cpp:47, playbackordernavigator.cpp:202, src/core/application.cpp:481).
- Port: Same-album is fixed and on by default; fewer lengths (blood/app/equaliser.blood:475-492).
- Build: The album script and default; per-item origin in the queue.
- Depends on: Nothing.

### 38. Queue view
- C++: Settings dialog (icon, artwork, header, scripts, show current, display mode), follow current, dragging in the part of a layout; queue positions can be hidden; each item remembers its playlist and origin and is restored with them (src/gui/queueviewer/).
- Port: The queue as a part has its script, icons, artwork and headings (blood/app/queue_part.blood).
- Build: Where each item came from isn't kept.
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
- Port: Where lyrics are looked for and saved, in which order and when (blood/app/lyrics.blood).
- Build: A table of what each site found, with a match threshold.
- Depends on: Nothing.

### 45. Internet radio: stations and lists
- C++: A details view, the directory page, columns for language, votes and clicks, an icon grid with captions, a filter bar with lists of countries, languages, tags, codecs and bit rates, hide broken, import options, renaming kept searches (src/plugins/radiobrowser/radiostationdialog.cpp:54, radiobrowserwidget.cpp).
- Port: Filters that can be pinned, details, pictures in a grid (blood/app/radio_filters.blood, blood/app/station_page.blood).
- Build: Importing and exporting stations as a window, checking a station's address while it's added, renaming kept searches, more columns, fitting icons to the width.
- Depends on: Nothing.

### 46. Fonts, appearance and adaptive colours of themes
- C++: Font choosers, separate presets for fonts and appearance, an appearance editor for every control type (about 40 pages of shapes, borders, gradients, animation), Qt styles, light/dark detection (src/gui/theme/editor/themeappearancedialog.cpp:80, src/gui/settings/guithemespage.cpp).
- Port: Every colour the window has can be mixed, kept as a theme and saved as .fyt (blood/app/paint.blood); font names are typed. Fonts and appearance in theme files are read but not used.
- Build: A font chooser, fonts from theme files, light or dark as the desktop. The appearance editor is about Qt's controls, so most of its pages have nothing here to change; corners, borders and spacing of buttons and panels would be.
- Depends on: Nothing.

### 47. Rating and love symbols and editors
- C++: Own loved and unloved symbols, colours and sizes per star level, symbol fonts, hover-only editors, hover preview, arrow and delete keys, mixed state (src/gui/settings/guitrackdisplaypage.cpp, src/utils/starrating.cpp).
- Port: Own symbols for stars, colours and sizes (blood/app/texts.blood).
- Build: Fonts of their own for the star and heart symbols.
- Depends on: Nothing.

### 48. Icons and tooltips
- C++: Icon themes (system, light, dark), application icon choice, icon picker for buttons; tooltips on controls, the seek bar and the volume (src/gui/iconloader.cpp:59, src/gui/widgets/tooltip.cpp).
- Port: The C++ version's icons and tooltips on most buttons (blood/app/icon_pictures.blood, blood/app/tips.blood).
- Build: Icons of the desktop's theme; the menu that opens over the volume button.
- Depends on: Nothing.

### 49. Status bar, now-playing text and window title
- C++: Status bar with icon, selection and playlist summaries, own scripts for selection and playlist, double and middle click actions, cancel scan, buffering; now-playing output to clipboard and/or file with independent event flags, any line limit, text when stopped (src/gui/widgets/statuswidget.cpp, settings/widgets/statuswidgetpage.cpp, nowplayingoutput/).
- Port: A status line with an editable script; file output with four cumulative event choices (blood/app/window.blood:216-223, blood/app/texts.blood:186-212).
- Build: Clickable status line, summaries, clipboard output.
- Depends on: Nothing.

### 50. Listening statistics and year in review
- C++: Cards with art, "never played", exporting them as a picture, a range between two dates, the year in review as pages of its own, saved breakdown scripts, listening time by period (src/gui/statistics/chartsdialog.cpp, yearinreviewdialog.cpp, dialog/statisticsdialog.cpp).
- Port: The same cards and tables (blood/app/charts.blood, blood/app/records.blood) without those. Another range is a number of days, and the year is the port's own page.
- Build: Those.
- Depends on: Nothing.

### 51. Listening history devices
- C++: Table with app and last-imported columns, asks which device a Namida backup is from, lists unmatched tracks, clear per device (src/gui/statistics/listeninghistorydevicesdialog.cpp).
- Port: Import by path on the Statistics tab, "Save as" exports; rename, merge, remove (blood/app/window.blood:318-322, blood/app/devices.blood:76-90).
- Build: Those four details.
- Depends on: Nothing.

### 52. Autoplaylists
- C++: Nested rule groups with and/or/xor, "match any", limit and randomise controls, any-tag field, file created, editing a value list, full preview table, saved queries with overwrite prompt, reset (src/gui/autoplaylist/).
- Port: Rules in groups within groups, a preview beside them, or the search as it's written (blood/app/auto_page.blood, blood/core/playlist/tree.blood).
- Build: A rule about any tag by its name, mixing at random, values one by one in a list.
- Depends on: Nothing.

### 53. Scripting: variables and links that give nothing
- C++: %createdtime%, %input_decoder%, the queue's state, %playlist_elapsed%, queue mode; links made by $applink start a program; <i> <u> <s> <font> are drawn (src/core/scripting/scriptregistry.cpp:272).
- Port: All variables and links (blood/core/script). Programs are only started after a question.
- Build: `%createdtime%` and pictures inside other text.
- Depends on: Nothing.

### 54. Settings that nothing is behind yet
- C++: Each control of its settings pages works (src/gui/settings).
- Port: All pages are there with their controls. Greyed out are another icon of the program, fonts for star and heart symbols, sizes of caches, Qt's styles and what belongs to ALSA and PipeWire. On the advanced page, these can be changed but do nothing: the limit for pictures, compressing tags in memory, trying all readers, and resampling for a device, which the sound server does.
- Build: What's behind each.
- Depends on: Nothing.

### 55. ReplayGain scanning
- C++: Opus header gain dialog (target volume, only louder), set header gain by hand, scan progress with elapsed time, results dialog, preamp range and step (src/plugins/rgscanner/).
- Port: Measure per track, album or by tags, save or remove, and where the gain of Opus files goes (blood/app/gain.blood, blood/app/tagging.blood).
- Build: The window for setting the gain in Opus headers to a loudness.
- Depends on: Nothing.

### 56. Converter
- C++: Encoder profiles with encoder choice, a results table per file, own DSP chain and preamp, ask per duplicate, preset import/export, settings reset, parallel count, show converted files, float formats, prevent clipping, choice of folder at start, Convert-last and per-preset actions (src/gui/conversion/).
- Port: The same window: formats, places, processing, presets, up to eight files at a time, and menus that convert at once (blood/app/convert_page.blood).
- Build: Own encoder profiles beside the ready formats, a chain of effects just for converting, asking for each file that's there already, exporting presets.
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

### 60. Internet radio guide
- C++: Browse by country, language, tag and codec; sections and presets can be added and the start entry chosen, including the last search; folding is remembered (src/plugins/radiobrowser/radioguideconfigdialog.cpp).
- Port: Own sections and choices, countries, and what's there at the start (blood/app/guide_page.blood).
- Build: Browsing by language and codec.
- Depends on: Nothing.

### 61. Shared statistics between copies of a track
- C++: Regroup by script with merge and split policies, choose statistics to reset for a group, preview, write to file tags, cancel, progress (src/gui/trackstatisticsdialog.cpp).
- Port: Script, policies and preview; no tag writing, fewer messages (blood/app/sharing.blood:92-125).
- Build: Write results to tags; discard records of removed tracks; per-step errors.
- Depends on: Nothing.

### 62. Script editor and reference
- C++: Highlighting with own colours, completion, function hints, parse tree, line numbers, open from any script field; the reference also lists formatting tags, operators, quoted text (src/gui/scripting/scripteditor.cpp).
- Port: The script in its colours, how it's built, everything it can use, hints and settings (blood/app/script_page.blood). It's typed in one line above that.
- Build: Typing right in the coloured text, which Blood's text fields can't show; "open in editor" from other fields.
- Depends on: Toolkit text editor.

### 64. Library folders and scanning options
- C++: Changes to files watched apart from folders, how many files a scan found, exclusions for one library, reading only what changed (src/gui/settings/library/librarygeneralpage.cpp).
- Port: Watching, looking at the start, types, leaving out files and folders (blood/app/folders.blood).
- Build: What a scan came to, a list of what's left out for each folder, watching only for changes to tags.
- Depends on: Nothing.

### 65. Audio output and decoding settings
- C++: Outputs: PipeWire, ALSA, JACK, SDL, PulseAudio; auto-resample switch, resampler order, decode watermarks, device refresh interval, output bit depth choices, per-device profiles with mark for missing devices, decoder and tag-reader order and switches, FFmpeg options, live VBR bit rate (src/plugins/alsa/alsaoutput.cpp:254, src/gui/settings/playback/outputpage.cpp).
- Port: PulseAudio only, chosen device, per-device bit depth and preset, how often devices are looked for (blood/audio/output.blood).
- Build: Decide whether another backend is wanted; then ALSA. The order of decoders.
- Depends on: Nothing.

### 66. DSP chains
- C++: Any DSP any number of times, separate per-track and master chains, a DSP list selector, effect panels as layout parts, silence skipping with its length and level, conversion of some rates only by a typed list (src/core/engine/dsp/dspchainstore.cpp:123).
- Port: Six effects, once each, orderable, with sound presets; the same ranges for speed and pitch (blood/app/equaliser.blood).
- Build: Length and level for skipping silence; chains only if wanted.
- Depends on: Nothing.

### 68. Network: proxy and streams
- C++: Proxy mode, type, host, port, authentication; read-ahead 2048 kB, decoded buffer 6000 ms, prebuffer, open timeout 8000 ms (1000-120000); HLS variant by bandwidth; cancellation (src/gui/settings/networkpage.cpp:41, src/core/network/).
- Port: Stations are read ahead in a thread of their own, with the C++ version's times and sizes (blood/audio/feed.blood). A proxy over HTTP or SOCKS5 is used for everything that's asked for, and one over HTTP for stations (blood/online/proxy.blood).
- Build: Stations through SOCKS5, which FFmpeg can't do.
- Depends on: Nothing.

### 69. Scrobbling
- C++: Any number of named ListenBrainz servers with test button, delay 0-600 s, album artist as a script, per-service loves, import plays and loves including removals, browser callback login, pending entries keep radio flag (src/plugins/scrobbler/).
- Port: Accounts switched one by one, one extra server, delay from 0/1/5/10 min, "I've allowed it" login (blood/app/scrobble.blood:270-328).
- Build: Free delay, more servers, radio flag.
- Depends on: Nothing.

### 70. Discord
- C++: Own application id, artwork upload with retention (24 h), source order MusicBrainz/upload, small state icon choice (src/plugins/discord/).
- Port: Fixed id, Cover Art Archive by MusicBrainz id only (blood/app/telling.blood:75-84).
- Build: Upload own covers (needs a decision: sends files to a third party), client id.
- Depends on: Nothing.

### 71. Notifications, MPRIS and sleep
- C++: Each notification button chosen (default play/pause and next), largest art size, any timeout to 60 s, portal backend (src/plugins/notify, mpris, sleepinhibitor).
- Port: One switch for buttons, timeouts from a list (blood/app/telling.blood:88-95).
- Build: Per-button switches.
- Depends on: Nothing.

### 72. Audio CD
- C++: Refuses mixed-mode discs with a message, drive-in-use reservation, padded frame and corrected/failed read counts, read-speed support message, AccurateRip check while copying with database checksums, editing all fields, reporting (src/plugins/cdda/).
- Port: Play, add, copy, look up names, compare, read offset, secure mode, speed (blood/app/cds.blood:258-319).
- Build: Read-error counts and messages.
- Depends on: Nothing.

### 73. Verification reports
- C++: Result table, warnings, which AccurateRip version matched, database checksums, incomplete and unsupported states, saved with a chooser (src/gui/verification/verificationcontroller.cpp).
- Port: A text report with good and unmatched counts (blood/app/rip.blood:152-179, blood/app/check.blood:99-116).
- Build: The missing lines and states.
- Depends on: Nothing.

### 74. Quick tags and run services
- C++: More than nine quick buttons in menus, incomplete entries reported; services reorderable, names evaluated as scripts, program chooser, validation (src/plugins/quicktagger, runservices).
- Port: Edited on the Quick page, first nine can have keys (blood/app/quick.blood:272-315).
- Build: Context menu entries, script names, reorder.
- Depends on: Context menus.

### 75. Tracker modules and game music
- C++: Stereo separation in steps of 1 (default 100), other ranges as the pages (src/plugins/openmpt, gme).
- Port: Steps of 10 (blood/app/songs.blood:90).
- Build: Finer steps.
- Depends on: Nothing.

### 76. Messages and progress
- C++: Log with levels, level choice, wrapping, copy; a dismissable banner; progress with elapsed and estimated time (src/gui/logging/logwidget.cpp, widgets/elapsedprogressdialog.cpp).
- Port: A message list with find, save, clear; percentage and stop (blood/app/messages.blood:85-86).
- Build: Levels and elapsed time.
- Depends on: Nothing.

## 5. Rarely noticed, or out of scope

### 77. Translations
- C++: Full catalogues for about 30 languages, system language by default (data/translations/fooyin_de.ts, src/core/translationloader.cpp).
- Port: The same files are offered but cover few of the port's texts; default English; no en_GB or ta (blood/app/language.blood:6-57).
- Build: New catalogues for the port's wording; pick the system language. Do after the texts above are settled.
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
