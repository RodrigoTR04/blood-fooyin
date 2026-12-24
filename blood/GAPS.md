# What's missing

What the C++ version has and this one doesn't, or does differently, from going through all of its source files, settings,
actions, layout parts, script names and texts. What loses or hides music or data is first, and then what's noticed the
soonest. Something is taken out of here once it's done.

It was found by reading, so look for a thing once more before building it. `NEW` and other names with numbers are from the
lists that were used for that.

## 1. Anything that loses or hides music or data

### 1. Symlinked folders in a library are skipped
- C++: Follows linked folders, remembering visited ones so loops end (src/core/library/libraryfileenumerator.cpp:125).
- Port: Collects only entries of kind Dir; a link is FileKind.Symlink and is silently skipped (blood/library/scan.blood:224).
- Build: In the walker, resolve Symlink entries to their target, enter folders, keep a set of canonical paths already visited. Same in the watcher and in "open a folder".
- Depends on: Nothing.

### 2. Files that are not recognised at all
- C++: Also scans raw CD images (.bin, 16-bit 44.1 kHz stereo) and libsndfile types .snd .sph .voc .w64 .wavex .wve (src/plugins/rawaudio/rawaudioinput.cpp, src/plugins/sndfile/sndfileinput.cpp).
- Port: Not in the extension list (blood/library/scan.blood:190-192). TAK is listed but may show without tags (NEW0013, unsure).
- Build: Add the extensions, check FFmpeg opens each, add a raw-PCM input for .bin with a .cue. Settle NEW0013 first.
- Depends on: Nothing.

### 3. Chaptered files are one track
- C++: M4B audiobooks and chaptered Matroska/Ogg become one track per chapter with title, number and times (src/core/engine/input/ffmpeg/ffmpeginput.cpp:2026, :2122).
- Port: One track per file.
- Build: Read chapters in the FFmpeg reader, make virtual tracks (the port already has them for CUE sheets and module subsongs), and play the window.
- Depends on: The subsong handling in playlist files (see "M3U loses the subsong").

### 4. DTS inside 16-bit stereo plays as noise
- C++: Detects a DTS stream in WAV/FLAC and decodes it (src/core/engine/input/carrierdecoder.cpp:47, wrapped at audioloader.cpp:550).
- Port: No detection.
- Build: Probe the first frames for the DTS sync words and route through FFmpeg's dca decoder.
- Depends on: Nothing.

### 5. "Clear the history" deletes more than in C++
- C++: Clears only PlaybackSources and the listening-time summary; PlayHistory, including imported devices, stays (src/core/database/playbackhistorydatabase.cpp:347).
- Port: Deletes PlayHistory (blood/library/scan.blood:911). Play counts and ratings stay.
- Build: Decide what the command means before porting anything on top of it: keep the listens (as C++) or say in the confirmation exactly what goes, with the count. Also resetting chosen statistics (counts, dates, ratings, loved) for a selection or the library, each chosen separately, which C++ has and the port does not.
- Depends on: Listening history of every play (next item).

### 6. Listening time of skipped plays and radio is not recorded
- C++: Records listening time for every play, partial ones and radio included, with stream titles kept as expandable sessions (src/core/database/playbackhistorydatabase.cpp:359, src/gui/dialog/listeninghistorymodel.cpp).
- Port: One row per listen that passes the threshold (blood/core/history/tracker.blood:47); history can be switched off but has no "totals only" (C++ default: full).
- Build: A table of play sessions with start, seconds heard, source and stream title; show sessions in the list; the three history modes. Cannot be reconstructed later, so do it early.
- Depends on: Database migration.

### 7. Data kept for files that are not there
- C++: Playlist and queue entries are stored whole and vanished library tracks are only marked unavailable, so tags, date added and statistics survive (src/core/database/playlistdatabase.cpp:116). A step "remove unavailable tracks" is the user's choice.
- Port: Entries are stored as keys and vanished files are dropped as noticed (NEW0011). Playlist entries can be kept by a switch worded "keep entries whose files aren't there".
- Build: Keep the track row and mark it unavailable (C++ marks on playback by default off, on startup by default off); offer "remove unavailable" for library and playlist.
- Depends on: Database migration. Do before more data is written.

### 8. One database error can end all saving (unsure)
- C++: Reports the failed operation and goes on, with rollback (src/utils/database).
- Port: The library thread ends on the first error from most jobs (blood/library/scan.blood:1246), after which plays, ratings and playlists are no longer saved (NEW0009, experiment in extra.tsv). Failures that are reported use one message.
- Build: Run the experiment; if confirmed, catch per job, report it and keep the loop.
- Depends on: Nothing.

### 9. Writes collide with playback and wait behind scans
- C++: Tag, rating, play count and cover writes to the playing file are held until another file plays (src/core/library/librarythreadhandler.cpp:1451); a scan is paused for urgent work (:366, :393) and can be cancelled.
- Port: Writes go at once (NEW0015); one job at a time, so opening, rating and saving wait for a scan to end (NEW0016). Scans cannot be cancelled.
- Build: A pending-writes queue for the playing path, flushed on track change and quit; make the scanner yield between files to a priority queue, and accept a cancel.
- Depends on: Nothing.

### 10. A lost output device runs through the list marking tracks broken
- C++: Reopens the output or stays paused on the same track; shows an error with continue or stop (src/gui/guiapplication.cpp:2338, "always continue" box; SkipUnavailable default false).
- Port: Treats it as a broken track: marks it unplayable for the session and tries the next (NEW0012, blood/audio/engine.blood:926). "Can't play" only, no dialog.
- Build: Separate device errors from file errors; pause and reopen on device errors; offer Continue or Stop for unreadable files.
- Depends on: Nothing.

### 11. M3U and PLS lose which subsong was meant
- C++: Writes #N after the path and reads it back (src/core/playlist/parsers/m3uparser.cpp:227, playlistparserutils.cpp). Detects the text encoding of playlist files.
- Port: Writes the bare path (NEW0003, blood/core/playlist/files.blood:130).
- Build: Append and parse #N for module, game and embedded-CUE tracks; detect encodings as for .lrc files.
- Depends on: Nothing.

### 12. Tag reading and writing that differs: text, ratings, counts
- C++: APE tag schemes for MP3 (ID3v2+ID3v1 default, ID3v2, APE+ID3v1, APE); ID3v2.3 values split on ";" by a switch (default on); a preferred fallback encoding (auto or Windows-1251); choosable tag names for text ratings and counts (FMPS_RATING/RATING, FMPS_PLAYCOUNT/PLAYCOUNT by default); a POPM owner kept on rewrite; Opus header modes track, album (default), leave null (src/core/engine/input/taglibparser.cpp, ratingtagpolicy.cpp, tagpolicy.cpp).
- Port: ID3 only for MP3, always splits, UTF-8/UTF-16/Windows-1252 only, fixed tag names, no POPM owner, POPM written in addition to text rather than instead (blood/app/tagging.blood:103-120, blood/audio/id3.blood:9-22). MP4 "rate" may not be read (NEW0014, unsure).
- Build: The owner field and keeping the existing owner; the fallback-encoding choice; tag-name choices; APE schemes; ratings in the MP4 rate atom if the experiment confirms it. Timed ID3 titles in streams.
- Depends on: Settle NEW0014.

## 2. Noticed at once

### 13. No right-click menus
- C++: Menus on tracks, playlists, the tree, filters, folder browser, queue, radio stations and layout parts; every entry can be hidden or reordered on settings pages (src/gui/trackselectioncontroller.cpp:136, src/gui/settings/context).
- Port: Only left clicks are handled (blood/app/window.blood:154); commands are buttons above the list, pages and keys.
- Build: A context menu primitive, then one menu per view built from the existing action table; the configuration pages come last.
- Depends on: Track commands below, so the menus have them.

### 14. One action on a selection: stop after it, replace, append, queue next, love
- C++: On any selection from any view: add/replace/send to current, active (playing) or new playlist and to the queue (replace, next, add); stop after this track; separate Love and Unlove; "append and play if stopped"; playlist named from the selection's tags; playing actions from tree, folders and queue (src/gui/trackselectioncontroller.cpp:136).
- Port: Add to a chosen list, new list, queue and play-next exist (blood/app/arrange.blood, blood/app/window.blood:294-309). No replace, no "playing list" target, no stop-after-chosen, love is a toggle, no queue actions on tree nodes.
- Build: The missing commands in the action table with keys; then expose them in every view and in the menus.
- Depends on: Nothing.

### 15. No file or folder choosers
- C++: Every add, import, export and browse uses a chooser with type filters (src/gui/menubar/filemenu.cpp).
- Port: Paths are typed (NEW0006, blood/app/folders.blood:216, blood/app/window.blood:318).
- Build: A chooser: the portal (xdg-desktop-portal FileChooser) with the existing Places page as fallback. One component used by all these places.
- Depends on: D-Bus code already in blood/desktop.

### 16. A second start is a second player; no command line
- C++: Single instance: files and commands go to the running player. Options for play/pause/stop/next/previous, seek, volume, playlist actions, help, version, skip single instance (src/app/main.cpp:249, src/app/commandline.cpp:172). Portable mode.
- Port: Every argument is a path (blood/app/main.blood:987); two players share one database (NEW0001). The .desktop entry and MIME types are not there.
- Build: A lock plus socket (or MPRIS name) hand-off; parse options and send them; desktop file with MIME types; "open" settings (replace or append, target playlist "Default", sort by %filepath%).
- Depends on: Nothing.

### 17. Opening files from outside: target and order
- C++: Opened files go to a playlist named "Default" (settable), replacing it by default, sorted by a script (%filepath%) (src/gui/settings/shellintegrationpage.cpp:117-120).
- Port: Play or not and open the whole folder are switches (blood/app/lists.blood:71-72); no target, replace/append or sort choice.
- Build: The three settings.
- Depends on: Single instance.

### 18. No menu bar or toolbars
- C++: File, Edit, View, Playback, Library and Help menus, hideable; movable, lockable toolbars saved with layouts (src/gui/menubar/mainmenubar.cpp:34, src/gui/toolbarmanager.cpp).
- Port: A Menu button shows rows of buttons (blood/app/free_draw.blood:233).
- Build: A menu bar generated from the action table; toolbars only if wanted.
- Depends on: Context menu primitive.

### 19. No drag and drop
- C++: Drag rows to reorder, between views and playlists, from and to other programs, onto tabs; rubber-band selection (src/gui/playlist/playlistview.cpp).
- Port: Rows move by Up/Down and keys; only edges are dragged (blood/app/free.blood:101).
- Build: Row dragging within a list and queue first, then onto lists and tabs, then from a file manager.
- Depends on: Window toolkit drag support.

### 20. Playlist view: headers, columns and presets
- C++: Named presets with header, sub-header and row scripts, "Albums grouped by disc", sticky headers, header artwork and reflections, per-column alignment, a Playing column, custom column registry, header menu, per-playlist scroll and selection, sort presets; click actions choosable (src/gui/playlist/playlistwidget.cpp:1113, presetregistry.cpp).
- Port: Three header styles and script fields, column-set presets, sort by a script or a column (blood/app/heads.blood:294-318, blood/app/columns.blood:36-42). Double-click always plays.
- Build: Preset objects covering headers and rows; the Playing column; alignment; sticky headers; remembered position per list; named sort presets.
- Depends on: Nothing.

### 21. Playlist tabs, manager and organiser
- C++: Tabs with script titles, position, close and clear buttons, middle and double click actions, drag order; a manager with sizes and durations; an organiser tree with groups that can be renamed, removed, sorted, played, with its own scripts and colours (src/gui/playlist/playlisttabs.cpp, organiser/).
- Port: Tabs that switch, a playlists page with find, order, groups by name and restore (blood/app/switcher.blood:192-242).
- Build: Group operations (rename, remove, empty group, fold state), tab options, durations.
- Depends on: Context menus.

### 22. Saving playlists as files
- C++: Export and keep in step in a chosen format, save once all playlists, delete or keep the files of removed playlists, save the last state of a deleted one; save on exit options (src/gui/settings/playlist/playlistsavingpage.cpp, saveplaylistsdialog.cpp).
- Port: A mirrored folder in M3U8 or PLS; removed ones go to the trash (blood/app/mirror.blood:69, blood/library/mirror.blood:38). No "save all" once.
- Build: A save-all command and the remove/save-before-remove switches.
- Depends on: Nothing.

### 23. No editing inside the list
- C++: Edit tags, ratings and custom columns in cells (off by default, 600 ms delay), script-placed editors, pre-filled stars (src/gui/playlist/playlistview.cpp, scripting/inlinetrackeditors.cpp).
- Port: Stars and love can be pressed; everything else goes through Edit tags (blood/app/editor.blood:275).
- Build: A cell editor writing through the existing tag writer; script editor placeholders.
- Depends on: The write queue above.

### 24. Search: dialog, quick search, results playlists, several bars
- C++: A search window and a popup, typing delay, results sent to a "Search results" playlist, find-in-playlist with next and previous, search bars tied to chosen parts, match modes, error colours, last-search memory (src/gui/search/searchwidget.cpp:54, settings/searchpage.cpp).
- Port: One field that filters the shown list as typed; start-of-words or anywhere; an editable search script (blood/app/window.blood:588, blood/app/settings.blood:286-289).
- Build: Find-in-list with matches and next/previous; results into a playlist; connecting a bar to parts; the remaining modes.
- Depends on: Nothing.

### 25. Properties window: ReplayGain editing, track sidebar, field setup
- C++: One tabbed dialog with Details, ReplayGain (editable track and album gain and peak), tag editor; a track sidebar and previous/next; apply or discard on leaving; configurable detail fields and editor fields (multi-line, multi-value, separators, edit on single click), CUE save target (src/gui/dialog/propertiesdialog.cpp, replaygain/, selectioninfo/, plugins/tageditor).
- Port: Separate Details and Edit tags pages; fixed fields; ";" separator; gain can be scanned and removed but not typed (blood/core/details.blood:146-184, blood/app/editor.blood:275-306).
- Build: Editable gain and peak fields; previous/next on both pages; unsaved-changes prompt; field configuration; rating row in the editor; copy and paste of fields.
- Depends on: Nothing.

### 26. Fill from file name and capitalise
- C++: A dialog with a script or file-name source, a preview table per track, history of patterns, capitalisation and automatic fill (src/plugins/tageditor/tagfilldialog.cpp).
- Port: A pattern field, numbering and a capitalise button (blood/app/editor.blood:288-306).
- Build: Preview table, script source, remembered patterns.
- Depends on: Editor.

### 27. Artwork: searching, saving, viewing, copying
- C++: Automatic search for missing artwork (off by default; title/artist/album scripts; match threshold 40), Last.fm among the sources, order and options per source, save method per kind (embed or folder; default %path%, cover/back/artist, format, quality), copy and paste, export to a chosen name, zoom viewer, picture info, remove all, thumbnail cache settings, fade on change, placeholders with theme icons, track choice (src/gui/artwork/).
- Port: Manual search at four sites, embed or save by button, attach by path, extract, remove one kind, enlarge (blood/app/covers.blood:149-230, blood/app/artwork.blood:99-120).
- Build: Auto-search; save-method settings; remove all; copy/paste; viewer zoom; source order.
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
- C++: Drag parts from a palette with drop zones, insert before/after, move in four directions and to the ends, copy and paste parts, lock width or height, margins, splitter handle size and visibility, turn splitters, tab position, animated switching, an introduction, quick setup, import options, reorder and rename layouts, restore built-ins, save fonts and size with a layout (src/gui/layout/layoutdragcontroller.cpp:119).
- Port: Arranging rows with put left/right/above/below, another part, tabs, swap, size kept, undo/redo; layouts kept, opened and saved by path (blood/app/free_draw.blood:441-600, blood/app/free.blood:360-380).
- Build: Copy/paste and move commands, margins, handle size, tab position, rename and reorder of kept layouts, new empty layout, confirmation on forget, import options.
- Depends on: Context menus help.

### 34. Settings per widget
- C++: Every visual, list and panel part has its own settings dialog, saved in the layout, with save and reset of defaults (src/gui/dialog/configdialog.cpp:1). Command buttons have icon, style and target.
- Port: One set of settings per kind for the whole window; on a part only title, script, column, font, background (blood/app/free_draw.blood:406-490). Many layout keys are read and ignored.
- Build: Per-part settings stored in the part's config, falling back to the global ones; then read the ignored .fyl keys.
- Depends on: Nothing. Unlocks the LAY rows in visualisations, lyrics and radio.

### 35. Backgrounds behind parts and the window
- C++: Per part: none, artwork (front, back, artist) or own image; scaling, position, maximum size, blur amount, opacity, fade, which track; a shared background (src/gui/widgets/backgroundconfigwidget.cpp).
- Port: None, artwork or a picture by path, set while arranging; blur and strength only from layout files (blood/app/part_looks.blood:75-81, blood/app/behind.blood).
- Build: Controls for blur and strength, then scaling, position, fade and picture kind.
- Depends on: Per-part settings.

### 36. Playback controls, A-B repeat, seek and volume
- C++: Choose which transport buttons show and vertical layout; selectors for device, ReplayGain mode and DSP preset in the bar; repeat and shuffle modes set directly (menu); A-B: set A, set B, enable, clear, markers with colour and width, seek on change, from the seek bar; seek steps free (4 s and 30 s), volume step 1% with small 1 and large 5 on the control; mouse wheel over volume and seek bar; rating keys on the stars; "Live" on streams (src/gui/controls, src/gui/widgets/abrepeatcontrols.cpp).
- Port: Buttons for play, stop, next, previous; cycling repeat and shuffle; one A-B button; steps from fixed lists (5% volume); no wheel (NEW0021) (blood/app/icons.blood:99-105, blood/app/habits.blood:164-181).
- Build: Wheel on volume and seek; separate A-B actions and markers; direct mode actions; device and gain drop-downs; free step values.
- Depends on: Nothing.

### 37. Behaviour while stopped, skipping and fades
- C++: Play or Next after the end starts again, Previous at the start goes to the end, Next/Previous work while stopped; restart-current command; continue past unavailable tracks; crossfade skips the same album by an editable script (default off); fade on quit; mono downmix weighted by channel; mono-to-stereo step; fade and crossfade lengths and curves with preset values (src/core/playback/playbackcursor.cpp:47, playbackordernavigator.cpp:202, src/core/application.cpp:481).
- Port: Next/Previous need a playing track (NEW0017); stop at once on quit (NEW0008); same-album is fixed and on by default; fewer lengths (blood/app/equaliser.blood:475-492).
- Build: The transport-while-stopped rules; stop fade before quit; the album script and default; per-item origin in the queue.
- Depends on: Nothing.

### 38. Queue view
- C++: Settings dialog (icon, artwork, header, scripts, show current, display mode), follow current, clear, move to front, randomise, reverse, sort, stop after here, drag; queue positions can be hidden; each item remembers its playlist and origin and is restored with them (src/gui/queueviewer/).
- Port: Rows with play, remove and reorder; select all and remove clears (blood/app/free_draw.blood:68-100).
- Build: Clear, sort, randomise, stop-after-here; row script and artwork; store origin with each item.
- Depends on: Nothing.

### 39. Keys, global shortcuts and mouse buttons
- C++: Every action can have keys, including the ones listed here as buttons only; shortcuts can target the playing track; a filter for the list and an id column; X11 grab backend and portal with preferred trigger; back/forward mouse buttons; show/hide window action (src/gui/settings/shortcuts, src/plugins/globalhotkeys).
- Port: An action table with keys and portal shortcuts (blood/app/keys.blood:52-136, blood/desktop/global.blood). No X11 backend, no mouse buttons (NEW0020).
- Build: Add the unbindable actions (NEW0023), mouse buttons, preferred triggers; X11 only if wanted.
- Depends on: Track commands.

### 40. Command names that command buttons and links accept
- C++: Command buttons and $cmdlink accept names such as play, playpause, volup, seekforward, preferences, rescan, loaded and saved playlists, clear, quit (src/gui/scripting/scriptcommandhandler.cpp).
- Port: The same actions exist but these names are not accepted (blood/app/keys.blood:142-152 maps only C++ action ids).
- Build: A table of aliases onto the existing actions; the few missing actions.
- Depends on: Keys.

### 41. Lyrics display
- C++: Progressive fill of word or line, centring of first and last line, margins, fonts per state, scrollbar, automatic scroll of unsynced lyrics, its own window, a script for the current line (src/plugins/lyrics/lyricswidget.cpp:175).
- Port: Alignment, four colours, one font, edge fade, follow, press to seek; line spacing 8 where C++ is 5 (blood/app/lyrics_looks.blood:73-97).
- Build: Fill, margins, per-state fonts, unsynced scrolling, spacing default.
- Depends on: Per-part settings.

### 42. Lyrics searching and saving
- C++: Save schemes (manual, autosave, after 60 s), save formats and tag names, folder and file name scripts, conflict policy, save all; search rules (skip remaining, skip external if local, skip script), match threshold 75, source order including local, search history, quick search, results marked by timing (src/plugins/lyrics/settings).
- Port: Off, to file or to tag; automatic on or off; six sites chosen and ordered (blood/app/lyrics.blood:620-665).
- Build: The save and search policies as settings.
- Depends on: Nothing.

### 43. Spectrum, meters, oscilloscope
- C++: Per widget: gradients and peak colours, grid lines in both directions and octaves, axis fonts, tooltips, FFT size or duration, refresh rate, clear when paused, meter gradients, bar and legend sizes, channel mode; each can open in its own window (src/plugins/spectrum/spectrumconfigwidget.cpp:144, vumeter, oscilloscope).
- Port: One set of each, fewer colours, no separate window; some defaults differ (bottom labels off, grid off, zero line on) (blood/app/spectrum.blood:111-170, blood/app/meters.blood:40-60).
- Build: Match defaults first (cheap), then colours, FFT sizing, refresh and pause settings, own window.
- Depends on: Per-part settings; multi-window.

### 44. Spectrogram and waveform seek bar
- C++: Spectrogram: gradients, overlay colours, cursors, labels on all sides, channel spacing, front/back modes. Waveform: bar width and gap, supersampling, centre gap, channel scale, max scale, choose peaks or RMS, colours for every state, threshold marker, sample count 2048/4096/8192, track actions to regenerate or remove data, progress (src/plugins/spectrogram, wavebar).
- Port: Own pages with fewer choices; bars on/off at 3 px, 2048 only, peaks and RMS both drawn (blood/app/gram.blood:89-107, blood/app/wave.blood:61-64, blood/audio/waveform.blood:196-204).
- Build: Regenerate/remove actions and generating indication; colours; bar options.
- Depends on: Nothing.

### 45. Internet radio: stations and lists
- C++: Add and edit own stations with validation, details view, copy address, homepage and directory page, sortable and hideable columns including language, votes, clicks, icon grid with captions, filter bar with country, language, tag, codec and bit-rate lists, hide broken, click and middle-click actions, reorder saved stations, import options (src/plugins/radiobrowser/radiostationdialog.cpp:54, radiobrowserwidget.cpp).
- Port: Search typed as name, tag:, country:, language:, codec:; add by address; save, remove, popular, top voted (blood/app/radio.blood:296-325). Listening is always reported to the directory, where C++ has a switch (default on).
- Build: The station dialog and details; copy and open links; the click-report switch; filter lists; rename of kept searches.
- Depends on: Nothing.

### 46. Theme editing, colours and fonts
- C++: An appearance editor for every control type (about 40 pages of shapes, borders, gradients, animation), palette roles, colour and brush pickers with recent colours, font choosers, separate colour, font and appearance presets, Qt styles, adaptive artwork colours, light/dark detection (src/gui/theme/editor/themeappearancedialog.cpp:80, src/gui/settings/guithemespage.cpp).
- Port: Built-in and .fyt themes, three own colours, typed font names, accent or full tint from artwork (blood/app/settings.blood:242-305, blood/app/theme_files.blood:19-78). Fonts and appearance in theme files are ignored.
- Build: First: every palette role editable and a colour picker; font chooser and fonts from theme files; adaptive mode. The per-control appearance editor assumes Qt widgets; decide whether it is wanted at all (about 600 of these rows).
- Depends on: Toolkit support for gradients.

### 47. Rating and love symbols and editors
- C++: Own loved and unloved symbols, colours and sizes per star level, symbol fonts, hover-only editors, hover preview, arrow and delete keys, mixed state (src/gui/settings/guitrackdisplaypage.cpp, src/utils/starrating.cpp).
- Port: Own star symbols; heart fixed; accent colour (blood/app/texts.blood:193-195).
- Build: Colours, sizes, heart symbols, hover preview, keys.
- Depends on: Nothing.

### 48. Icons and tooltips
- C++: Icon themes (system, light, dark), application icon choice, icon picker for buttons, hover menus; tooltips on controls, cut-off cells, seek bar and volume (src/gui/iconloader.cpp:59, src/gui/widgets/tooltip.cpp).
- Port: Own icons on playback buttons; no tooltips at all (NEW0007, blood/app/icons.blood).
- Build: A tooltip primitive and tooltips for cut-off text, seek and volume first.
- Depends on: Toolkit hover support.

### 49. Status bar, now-playing text and window title
- C++: Status bar with icon, selection and playlist summaries, own scripts for selection and playlist, double and middle click actions, cancel scan, buffering; now-playing output to clipboard and/or file with independent event flags, any line limit, text when stopped (src/gui/widgets/statuswidget.cpp, settings/widgets/statuswidgetpage.cpp, nowplayingoutput/).
- Port: A status line with an editable script; file output with four cumulative event choices (blood/app/window.blood:216-223, blood/app/texts.blood:186-212).
- Build: Clickable status line, summaries, clipboard output.
- Depends on: Nothing.

### 50. Listening statistics and year in review
- C++: Periods 7/30 days, custom and every year, comparison with the period before, clickable charts, lossless share, library reach, "not listened since", longest session, image export of charts and year review, show more and less, art in cards, saved breakdown scripts (src/gui/statistics/chartsdialog.cpp:681, dialog/statisticsdialog.cpp).
- Port: Fixed periods, highlights as sentences, hover descriptions, show more, breakdown by a typed script (blood/app/statistics.blood:108-126, blood/app/records.blood:141-189).
- Build: Missing figures and highlights, comparison, saved breakdowns, image export.
- Depends on: Every-play history for some figures.

### 51. Listening history devices
- C++: Table with app and last-imported columns, asks which device a Namida backup is from, lists unmatched tracks, clear per device (src/gui/statistics/listeninghistorydevicesdialog.cpp).
- Port: Import by path on the Statistics tab, "Save as" exports; rename, merge, remove (blood/app/window.blood:318-322, blood/app/devices.blood:76-90).
- Build: Those four details.
- Depends on: Nothing.

### 52. Autoplaylists
- C++: Nested rule groups with and/or/xor, "match any", limit and randomise controls, any-tag field, bit depth and file created, negated comparisons, editing a value list, full preview table, saved queries with overwrite prompt, reset (src/gui/autoplaylist/).
- Port: One level of and/or, the common fields and comparisons, count and a few examples; the rest can be typed as a query (blood/app/auto.blood:278-330, blood/core/playlist/rules.blood:15-50).
- Build: Negated comparisons, limit/random controls, any-tag field, nested groups.
- Depends on: Nothing.

### 53. Scripting: variables and links that give nothing
- C++: %subsong%, %createdtime%, %isvirtual%, %islivestream%, %input_decoder%, queue-state and playing-icon variables, grouping depth, %playlist_elapsed%, queue mode; links made by $doclink, $cmdlink, $applink run when pressed; <i> <u> <s> <font> are drawn (src/core/scripting/scriptregistry.cpp:272).
- Port: Names accepted but empty or constant (blood/core/script/variables.blood:390-396); links drawn but cannot be pressed (blood/core/formatting.blood:165).
- Build: Fill in the variables, make links clickable, draw the remaining styles.
- Depends on: Command aliases for $cmdlink.

### 54. Settings window, startup and folders
- C++: A searchable category tree with apply, reset page and reset all, remembered size and page; an advanced page; open maximised, hidden or as last time (default); wait for tracks before showing; tray on close separate from the tray icon; buttons opening the program's folders (src/utils/settings/settingsdialog.cpp:264, src/gui/settings/generalpage.cpp).
- Port: Separate pages reached by buttons, changes at once; size remembered, start hidden; export and import of settings (blood/app/settings.blood:176-305).
- Build: Reset to defaults first; position/maximised memory; separate close-to-tray; open-folder buttons.
- Depends on: Nothing.

### 55. ReplayGain scanning
- C++: Opus header gain dialog (target volume, only louder), set header gain by hand, scan progress with elapsed time, results dialog, preamp range and step (src/plugins/rgscanner/).
- Port: Measure per track, album or by tags, save or remove (blood/app/gain.blood:218-267).
- Build: The Opus header actions and timing.
- Depends on: Nothing.

### 56. Converter
- C++: Encoder profiles with encoder choice, a results table per file, own DSP chain and preamp, ask per duplicate, preset import/export, settings reset, parallel count, show converted files, float formats, prevent clipping, choice of folder at start, Convert-last and per-preset actions (src/gui/conversion/).
- Port: Fixed formats with options and saved presets, four at a time (blood/app/convert.blood:224-354).
- Build: Per-file results, ask-on-existing, preamp and clipping switch, float, one-step conversion actions.
- Depends on: Nothing.

### 57. File operations
- C++: Operation presets as actions, delete the playing file, switches for confirmation and trash, permanent delete of source archives, pending counts (src/plugins/fileops/).
- Port: Rename, move, copy, extract, trash and delete with a second press (blood/app/organise.blood:161-207).
- Build: Delete-playing action; preset actions.
- Depends on: Keys.

### 58. Metadata lookup
- C++: A change list with old and new values before applying, clear-and-apply (confirmed), write genres and release ids switches, original release date for DATE, date/country/label/catalogue columns, match confidence, drag matching, warnings on doubtful matches, typed release id or TOC, open release page, cancel (src/gui/metadatalookup/metadatalookupdialog.cpp:126).
- Port: Search, choose release, match with arrows, fill empty or all, review in the tag editor (blood/app/lookup.blood:207-241).
- Build: Change preview, release details columns, the option switches, warning on doubtful matches.
- Depends on: Nothing.

## 4. Noticed by some users

### 59. projectM
- C++: Chosen preset categories, several preset folders, recursion switch, frame rate (60), mesh width and height, own window and visual-only full screen, random preset now (src/plugins/projectm/).
- Port: One folder, fixed 30 fps, window full screen only (blood/app/scenes.blood:405-450).
- Build: Frame rate, folders, categories, random-now, own window.
- Depends on: Multi-window.

### 60. Internet radio guide
- C++: Browse by country, language, tag and codec; sections and presets can be added and the start entry chosen, including the last search; folding is remembered (src/plugins/radiobrowser/radioguideconfigdialog.cpp).
- Port: The same fixed selections, genres, eras, talk and countries (blood/app/guide.blood:44-48).
- Build: Language and codec browsing, latest search, editing the guide.
- Depends on: Nothing.

### 61. Shared statistics between copies of a track
- C++: Regroup by script with merge and split policies, choose statistics to reset for a group, preview, write to file tags, cancel, progress (src/gui/trackstatisticsdialog.cpp).
- Port: Script, policies and preview; no tag writing, fewer messages (blood/app/sharing.blood:92-125).
- Build: Write results to tags; discard records of removed tracks; per-step errors.
- Depends on: Nothing.

### 62. Script editor and reference
- C++: Highlighting with own colours, completion, function hints, parse tree, line numbers, open from any script field; the reference also lists formatting tags, operators, quoted text (src/gui/scripting/scripteditor.cpp).
- Port: A page to try a script with a searchable list of variables and functions (blood/app/scripts.blood:123-132).
- Build: Reference sections first (cheap), then "open in editor" from fields, then editor aids.
- Depends on: Toolkit text editor.

### 63. Script text part
- C++: Background, link colour, scrollbar, track choice, show stopped track, vertical text, alignment controls, copy text (src/gui/scriptdisplay/).
- Port: Script, font, colour and alignment from layout files (blood/app/free_draw.blood:262-280).
- Build: Alignment and track-choice controls, copy.
- Depends on: Per-part settings.

### 64. Library folders and scanning options
- C++: Refresh at startup (off), watch folders (off) and files separately, restrict to listed types, a separate exclude list for opened files, scan counts, exclude from a selection, exclusions per library, reread only changed, choosable scan statuses (src/gui/settings/library/librarygeneralpage.cpp).
- Port: Watching on by default, excluded types and paths, rescan and tidy (blood/app/folders.blood:189-262).
- Build: Startup-refresh and restrict-to settings, default of watching, scan summary.
- Depends on: Nothing.

### 65. Audio output and decoding settings
- C++: Outputs: PipeWire, ALSA, JACK, SDL, PulseAudio; auto-resample switch, resampler order, decode watermarks, device refresh interval, output bit depth choices, per-device profiles with mark for missing devices, decoder and tag-reader order and switches, FFmpeg options, live VBR bit rate (src/plugins/alsa/alsaoutput.cpp:254, src/gui/settings/playback/outputpage.cpp).
- Port: PulseAudio only, chosen device, per-device bit depth and preset, fixed readers (blood/audio/output.blood:30, blood/app/equaliser.blood:557-610).
- Build: Decide whether another backend is wanted; then ALSA. Buffer and device options are small.
- Depends on: Nothing.

### 66. DSP chains
- C++: Any DSP any number of times, separate per-track and master chains, named chain presets, a DSP list selector, effect panels as layout parts, ReplayGain processing remembered; rate filtering with a typed list and any target rate; skip silence with duration and threshold; SoundTouch ranges 0.25-4x and 24 semitones (src/core/engine/dsp/dspchainstore.cpp:123).
- Port: Six effects, once each, orderable, sound presets; 0.5-2x, 12 semitones, five fixed rates (blood/app/equaliser.blood:495-553).
- Build: Wider ranges, any target rate and typed rate list, skip-silence options (cheap); chains only if wanted.
- Depends on: Nothing.

### 67. Equaliser presets
- C++: Import and export .feq files, auto level, restore built-ins (src/plugins/equaliser/equalisersettingswidget.cpp).
- Port: Built-in and own presets (blood/audio/equaliser.blood:270-277).
- Build: The .feq import/export and auto level.
- Depends on: Nothing.

### 68. Network: proxy and streams
- C++: Proxy mode, type, host, port, authentication; read-ahead 2048 kB, decoded buffer 6000 ms, prebuffer, open timeout 8000 ms (1000-120000); HLS variant by bandwidth; cancellation (src/gui/settings/networkpage.cpp:41, src/core/network/).
- Port: Direct connections, fixed 10 s timeout, no prebuffer (blood/audio/stream.blood:108).
- Build: Timeout and buffer settings, then proxy.
- Depends on: Nothing.

### 69. Scrobbling
- C++: Global on/off and toggle action, any number of named ListenBrainz servers with test button, delay 0-600 s, album artist as a script, per-service loves, import plays and loves including removals, browser callback login, pending entries keep radio flag (src/plugins/scrobbler/).
- Port: Accounts switched one by one, one extra server, delay from 0/1/5/10 min, "I've allowed it" login (blood/app/scrobble.blood:270-328).
- Build: Toggle action, free delay, more servers, radio flag.
- Depends on: Nothing.

### 70. Discord
- C++: Own application id, artwork upload with retention (24 h), source order MusicBrainz/upload, small state icon choice (src/plugins/discord/).
- Port: Fixed id, Cover Art Archive by MusicBrainz id only (blood/app/telling.blood:75-84).
- Build: Upload own covers (needs a decision: sends files to a third party), client id.
- Depends on: Nothing.

### 71. Notifications, MPRIS and sleep
- C++: Each notification button chosen (default play/pause and next), largest art size, any timeout to 60 s, portal backend; MPRIS can be switched off and carries xesam fields (src/plugins/notify, mpris, sleepinhibitor).
- Port: One switch for buttons, timeouts from a list, MPRIS always on (blood/app/telling.blood:88-95).
- Build: Per-button switches and MPRIS switch.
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
- Port: None.
- Build: An About page and metainfo.
- Depends on: Nothing.

### 79. Plugins, Qt-only behaviour and internal structure (accepted or nothing to build)
- C++: Plugin loading and pages, Qt styles and image limits, Qt action and menu containers, database wrappers, settings plumbing.
- Port: Out of scope (blood/PORTING.md:53) or done another way.
- Build: Nothing unless the decision changes.
- Depends on: None.
