# Porting fooyin to Blood

The C++ in `src/` stays the reference until the Blood version of a module replaces it. A module counts as ported once
its tests are ported and it gives the same results as the C++ code on generated input.

The plan is a small working player first, then the remaining features and plugins.

| Module | Status |
| --- | --- |
| Script scanner, script and query parser, script dates | Ported and compared with the C++ code |
| FFmpeg decoder (`audio/decoder.blood`) | Decodes local files exactly as `ffmpeg` does, and addresses |
| Playback (`audio/`) | Works: play, pause, seek, volume, gapless when the format stays the same. A section can be repeated (`app/section.blood`), without a gap. ReplayGain by track, album or play order |
| Tags (`audio/tags.blood`, `audio/write.blood`, `app/editor.blood`) | Reads them, and changes them for one or many tracks. Names from the library are offered while typing (`app/completions.blood`). They can be filled in from file names or from an album at MusicBrainz (`online/musicbrainz.blood`, `app/lookup.blood`), and tracks numbered. An album can be opened by its number or address, and tracks matched by hand. How tags, ratings and play counts are written can be chosen (`audio/id3.blood`, `app/tagging.blood`). Looking for a CD works once it's in a drive. MP3 files can have APE tags too, which change along with the others (`audio/ape.blood`) |
| Library (`library/`, `app/folders.blood`) | Scans folders at startup, remembers them and notices changes while it runs. Folders can be named and removed, and files, folders and types left out |
| Archives (`core/archive.blood`, `audio/archive.blood`) | Music in zip, rar, tar, gz and 7z files is in the library, opens and plays without gaps, with the pictures next to it in there. As in the C++ version, nothing in an archive can be changed |
| CUE sheets (`core/cue.blood`, `library/cue.blood`) | Next to music or in its tags, in the library and in playlists. Tracks join without a gap. Editing a track that shares its file changes the sheet. New ones are made for converted files that have several tracks (`core/cue_write.blood`). Whether the sheet or the files go first, where changes are saved and which fields belong to the album can be chosen (`app/folders.blood`) |
| Window (`app/`) | Tabs for the library, playlists, queue and statistics, an artwork panel, columns and sorting by script, with a page for choosing columns (`app/columns.blood`), headers with covers for albums (`app/albums.blood`) or whatever scripts say, with smaller ones below them such as for discs (`app/heads.blood`), searches, transport, play modes, seek bar and volume. The volume, modes, tab and size are remembered (`app/session.blood`). So is what's playing, if that's turned on. A page for settings (`app/settings.blood`) has what can be on or off, and one for playback (`app/habits.blood`) how playing goes on |
| Script evaluation (`core/script/`) | Every function, and the variables for what's ported so far. A page is for trying them out and looking up what they can use (`core/script/reference.blood`, `app/scripts.blood`). Searches and sorting give the same results as the C++ code on generated input, and scripts do apart from the differences below |
| Playlists (`core/playlist/`) | Several playlists, repeat and shuffle modes, M3U, PLS and CUE files. A page has all of them, to find one, put them in order and bring back deleted ones (`app/switcher.blood`). Changes can be undone, and another page has what can be done to a list, such as mixing it or taking out what's in it twice (`core/playlist/arrange.blood`, `app/arrange.blood`). They can be locked, and kept as files in a folder for other players (`library/mirror.blood`). A page has the choices for them (`app/lists.blood`, `library/lists.blood`). They can be in groups, also inside other groups, and have columns of their own. A line break in a column's script makes each track as high as it needs |
| Autoplaylists (`core/playlist/auto.blood`, `core/playlist/rules.blood`, `app/auto.blood`) | Playlists that fill themselves from a search and keep up with the library, with the C++ version's presets. Rules can be put in groups, be about any tag, and mixed at random (`app/auto_page.blood`), and searches saved as presets. A long search is shown below its field with each rule on a line of its own (`core/playlist/layout.blood`), laid out as the C++ version does it |
| Queue (`core/playlist/queue.blood`) | Comes in between the playlist, or is what plays, if that's chosen in the settings |
| Ratings and play counts | Stars, half stars and love, shared by copies of a track. They can be pressed in the list, in a column for them. Ratings are read from `FMPS_RATING` and `RATING` tags and ID3 `POPM` frames, and written to files if that's turned on in the Files row. So are play counts. Both are in the `POPM` frames of MP3 files too. Which tag ratings are read from, how much it can say and what `POPM` frames mean can be chosen. Those of WMA files are read and written too (`audio/asf.blood`). A script can say which tracks share them, after showing what that changes (`core/regroup.blood`, `library/regroup.blood`, `app/sharing.blood`) |
| Play history (`core/history/`, `library/history.blood`) | Records plays, follows tracks when their tags change, imports and exports fooyin histories and imports Namida backups. The devices that listens came from can be renamed, merged and removed (`app/devices.blood`) |
| Statistics (`app/statistics.blood`) | A tab for the last week, month, year or all time. The report has everything the C++ one does, and the tab shows nearly all of it. Each year has a review in pages, as in the C++ version (`app/review.blood`), which can be saved as pictures. What the library adds up to, whole or divided, and single listens are there too (`core/overview.blood`, `app/records.blood`), and the history can be cleared |
| ReplayGain (`core/gain.blood`, `audio/loudness.blood`, `library/gain.blood`, `app/gain.blood`) | Reads, applies, measures, saves and removes it. Peaks can be looked for between samples, and albums told apart by a script. The gain of Opus files can go in their header, for every player to use (`audio/opus.blood`). FFmpeg's scanner can be used instead (`audio/scanner.blood`) |
| Equaliser (`audio/equaliser.blood`, `app/equaliser.blood`) | The same 18 bands and presets, with exactly the same sound. Settings can be saved as presets of one's own (`app/presets.blood`) |
| Desktop controls (`desktop/`, `app/desktop.blood`) | Media keys and the desktop's player widget, through MPRIS. Showing the window works while it's hidden in the tray. It can have the window fill the screen. The volume there and that of the slider each have the C++ version's five curves to choose from (`app/volume.blood`) |
| Notifications and staying awake (`desktop/services.blood`) | A notification for each track that starts, with buttons, and keeping the computer from sleeping while music plays, and the screen on if that's wanted. What they say, and how long they stay, can be chosen (`app/telling.blood`). Without the usual service for notifications they go through the desktop's portal, which has only been tried with a stand-in. It can stay awake without music too |
| Titles (`app/texts.blood`) | The window's title, the line at the bottom and the stars can be changed, and what's playing written in a file for other programs. The C++ version can also put it in the clipboard |
| Quick tags and pages (`app/quick.blood`) | Buttons for giving the selected tracks a tag or rating, and for opening them on a page or in a program. The first nine can have keyboard shortcuts |
| Details (`core/details.blood`, `app/details.blood`) | A page with everything that's known about the selected tracks, added up if there are several. For one, FFmpeg says which part of its format is used (`audio/facts.blood`). Tracks can be passed over when they'd come up by themselves, or not overlap others, and their plays be forgotten |
| Folders on the disk (`library/places.blood`, `app/places.blood`) | A page for looking around in them and playing what's there, without adding it to the library. It can be a list or a tree |
| Discord status (`desktop/discord.blood`, `app/discord.blood`) | Title, artist, album and time on one's profile, if that's turned on. Only tried with a stand-in for Discord so far. What's shown can be chosen, and hidden while paused. Covers can come from the Cover Art Archive, by the MusicBrainz numbers in tags. One's own can be uploaded to a site for that, if it's turned on |
| System tray (`desktop/tray.blood`, `app/desktop.blood`) | An icon with a menu, if that's turned on. Closing the window then hides it while the music goes on, and it comes back if the tray goes away. Works with trays that know StatusNotifierItem, which GNOME only does with an extension. Only tried with a stand-in for a tray so far |
| Artwork (`audio/image.blood`, `audio/cover.blood`, `library/artwork.blood`, `app/artwork.blood`) | A panel with the front, back or artist picture of the playing or selected track, from files next to it or inside it. Pictures can be put in files, taken out and extracted, and found online (`online/covers.blood`, `app/covers.blood`) at the Cover Art Archive, Discogs, Deezer and TheAudioDB. Discogs has only been tried with made-up answers. Where files are looked for can be chosen, and whether those inside go first. There can be pictures of one's own for when there's none, and those that are found can be turned into JPEG, PNG or WebP files (`audio/image_encode.blood`). It can be a CD or a record that turns while it plays (`audio/warp.blood`, `app/disc.blood`) |
| Lyrics (`core/lyrics.blood`, `library/lyrics.blood`, `online/`, `app/lyrics.blood`) | A tab that follows the playing track by line or word, with clicking to seek, from LRC files, tags and online. They can be saved in a file or in tags, and written, changed and timed while the track plays (`core/words.blood`, `app/words.blood`). LRCLIB, NetEase, QQ Music, Kugou, lyrics.ovh and DarkLyrics (`online/sites.blood`) can be asked, and what they have chosen from. What's found can save itself, and the text be larger or to a side. Which files and tags they're looked for in, which of those go first and the order of sites can be chosen, and a column can show the current line with `%lyrics_line%`. So can the space between lines, how they scroll, and what's shown without any (`app/lyrics_looks.blood`). They can fade at the edges, and what's sung, what was and what comes can have colours of their own. Each state has a font of its own |
| Converting (`core/convert.blood`, `audio/encoder.blood`, `library/convert.blood`, `app/convert.blood`) | FLAC, Apple Lossless, WavPack, WAV, Opus, MP3, AAC and Ogg Vorbis, with the C++ version's settings and exactly the same files. Tags, ratings and pictures come along, and the volume can be made even. Tracks can be joined into one file for each name or all together, with a CUE sheet next to it or inside, and new files checked by decoding them again. Other files in the old folders can come along. When dither is added can be chosen, and only the first part of tracks converted to try the settings out. The equaliser and effects can be used on the files (`audio/shaper.blood`). Settings can be saved as presets |
| Internet radio (`audio/stream.blood`, `online/radio.blood`, `app/radio.blood`) | A tab for finding stations at radio-browser.info by name, tag, country, language or format, saving them and playing them, with what they say they're playing. Addresses can be added, also those of playlist files, and be in playlists and the queue. Searches can be kept, and stations moved between computers as an M3U file, also from and to the C++ version. There's a guide by genre, era, kind of talk and country (`app/guide.blood`), and stations have their pictures (`online/icons.blood`), or their initials without one. The guide's own entries can't be changed; searches can be kept instead |
| Library tree (`core/tree.blood`, `app/browse.blood`) | A panel for browsing by artist, album or folder, which narrows the library's list. Groupings of one's own can be used and given names, and what's chosen made into a playlist. Its rows can have small covers (`app/list_pictures.blood`) |
| Filter columns (`core/filter.blood`, `app/filters.blood`) | Lists of genres, artists, albums or any script above the library, each narrowed by the ones before it. They go with searches and the browse panel. A list can have several columns, each with scripts of its own for sorting and grouping. Their scripts can have `%trackcount%` and other totals of each row's tracks. Their rows can have small covers too. Searches can be kept as tabs above the library (`app/searches.blood`). In a layout, one can be a grid of covers (`app/tiles.blood`) or a flow of them, with the C++ version's settings from layout files (`app/flow.blood`) |
| Waveform seek bar (`audio/waveform.blood`, `library/waveform.blood`, `app/wave.blood`) | Shows a track's peaks and loudness for each channel, measured exactly as in the C++ version and remembered in the cache folder. It fills in once the whole track has been measured. It can be one shape for all channels, in bars, as high as there's room for or in decibels, and clicking the length shows how much is left. Each piece can be as loud as the average in it, smoothed or not. The played part can have a colour of its own. Its other colours aren't ported |
| Spectrum, spectrogram, meters and oscilloscope (`audio/analyse.blood`, `app/visual.blood`) | A strip at the bottom that moves with the music, chosen in the settings. The spectrum has exactly the C++ version's bars, by frequency or note, with most of its settings, labels below and beside it, and lines and piano keys behind (`app/spectrum.blood`). The spectrogram (`audio/spectrogram.blood`, `app/gram.blood`) can move with what's playing or be of the whole track, which can be pressed to go somewhere in it. It has the C++ version's settings for channels, scale and analysis, and exactly its levels, with frequencies next to it. The strip has three heights. They can have a colour of their own, with fewer choices than in the C++ version. projectM's scenes are drawn by a program of their own (`scenes/`, `app/scenes.blood`), see "projectM". The meters and the oscilloscope have most of theirs too (`app/meters.blood`) |
| Keyboard shortcuts (`app/keys.blood`, `desktop/global.blood`) | A page for changing them, by pressing the new keys. An action can have several. Those that aren't about what's selected can work while another program has the keyboard, through the desktop's portal. Only tried with a stand-in for that so far |
| Scrobbling (`online/scrobble.blood`, `online/scrobbler.blood`, `app/scrobble.blood`) | Last.fm, Libre.fm, ListenBrainz and any number of servers that work like it (`app/services_page.blood`), with what's playing now. Plays are kept until the service has them. Only tried with a stand-in for the services so far. Loves are sent to Libre.fm and ListenBrainz if that's turned on, and songs from the radio. What's left out is a search, and the fields that are sent are scripts. Plays and loves can be taken from the services when a track starts, and what was heard sent later |
| Fading, speed and other effects (`audio/effects.blood`, `audio/speed.blood`, `app/equaliser.blood`) | Tracks can overlap when one ends or another is chosen, with the C++ version's curves. Skipping silence, mono, surround as stereo, swapping channels, and choosing the device to play through (which needs `pactl`). Pausing, stopping and seeking can fade as well, and so can one track after another. Each fade has its own lengths and shape, effects go in any order (`audio/chain.blood`), and each device can have its own bits and preset. The speed can be changed with or without the pitch, and everything played at one sample rate. So can the pitch. How exact that is can be chosen, with exactly the C++ version's sound, and which rates stay as they are. All of it can be saved as a preset. |
| File operations (`library/organise.blood`, `app/organise.blood`) | Renaming, moving and copying files by their tags after a preview, with everything else in their folders if wanted, putting them in the trash and deleting them for good, and taking files out of archives. Playlists, play counts and the library follow. Settings can be saved as presets |
| Checking files (`audio/check.blood`, `library/check.blood`, `app/check.blood`) | Decodes the selected tracks strictly and shows which are damaged, with checksums of their sound and a report. FLAC files are also compared with their own checksum. Damage that FFmpeg's decoders for MP3, Ogg and others don't notice isn't found. A whole ripped CD can be compared with what others got, through AccurateRip (`core/rip.blood`, `app/rip.blood`), also for other pressings. Its sums are the C++ version's, but the site itself hasn't been asked yet |
| Tracker modules and game music (`core/songs.blood`, `audio/songs.blood`) | Through libopenmpt and Game_Music_Emu, with the C++ version's settings (`app/songs.blood`) and exactly the same sound. Files with several songs show each one, in archives too, with names from a list next to them. Repeating a track plays its song on and on |
| Themes (`app/look.blood`) | The C++ version's colour themes, two of the port's own, and one's own background, text and accent colours. The accent, or all of it, can take its colour from the artwork (`audio/tint.blood`). There can be another font for everything and for lyrics. Theme files of the C++ version (`app/theme_files.blood`) can be opened, and any theme saved as one that it can open. Parts of a layout can have fonts and sizes of their own (`app/part_looks.blood`). The artwork can be behind everything, sharp or blurred (`app/behind.blood`) |
| Layouts (`core/share.blood`, `core/layout.blood`, `app/free.blood`, `app/free_draw.blood`, `app/editing.blood`) | The window is a layout, as in the C++ version, whose eight are there and whose files can be opened and saved. In the editing mode every part has a menu for splitting, replacing, moving, locking and removing it, parts are dragged to another place or out of a list of all of them, and changes can be undone. Most parts can be there any number of times, but those with a place of their own to scroll to all show the same. Search bars can be connected to other parts (`app/search_bar.blood`), and the tag editor follows what's selected. Each part can have its own font, size and picture behind it (`app/part_looks.blood`), and a layout can bring the window's size and colours along (`core/qt_theme.blood`) |
| How it looks (`app/look.blood`, `app/desktop_look.blood`, `app/icon_pictures.blood`, `app/bar.blood`, `app/menu.blood`) | It's meant to look like the C++ version: the same menus, icons, tabs, tree lines, headers and distances, with the desktop's own colours and font unless a theme is chosen. The settings window is drawn from a description of the C++ version's pages (`app/pages_table.blood`), which was taken from the running program, so each control is where it is there. Those that nothing is behind yet are greyed out. Properties (`app/properties.blood`), the Playlist Manager, the statistics (`app/charts.blood`, `app/records.blood`), searching and the radio guide follow it too. What are windows of their own there are inside the one window here |
| Menus and the mouse (`app/menu.blood`, `app/bar.blood`, `app/drag.blood`, `app/menu_page.blood`, `desktop/pointer.c`) | Menus for the right mouse button on tracks, tabs, the tree, filters, columns, the queue and the artwork, whose entries can be hidden, and a menu bar that F10 shows. Tracks are dragged in a list and to tabs, new playlists and the queue. The wheel works over the volume and seek bar, and the side buttons go to the track before and after. |
| Choosing files (`desktop/chooser.blood`, `app/choose.blood`) | The desktop's own window for files and folders wherever a path can be typed, through its portal. |
| Changing tags in the list, making themes (`app/cells.blood`, `app/paint.blood`) | F2 or pressing a selected track changes what a column shows. Every colour of the window can be mixed and kept as a theme. |
| Audio CDs (`core/disc.blood`, `audio/cd.blood`, `app/cds.blood`) | Playing them without gaps, and copying them through the converter, with exactly the samples that are on them. Names come from the CD itself or from MusicBrainz, which knows CDs by where their tracks are. A drive that reads too early or late is corrected, by hand or by what AccurateRip knows of it, its speed can be limited, and damaged CDs are read with libcdio's paranoia library. CDs and files can be compared with what others got. Sheets for a CD in one file have the gaps between tracks. Only tried with images of CDs, see "Audio CDs" |
| Other operating systems | Not started |
| Plugins | Features are built in instead. Loading plugins isn't ported |

## Not there yet

See [GAPS.md](GAPS.md).

## Other languages

Settings has the languages in `translations/`, which has to be next to the program, or in `~/.local/share/fooyin-blood/`. The
files are like the C++ version's, so Qt Linguist opens them. They start with what that has translated already, which is at most
1,951 of 3,949 texts, as the settings and menus have the same words. Texts about a number have the plural forms of each language.
The rest is in English. The window is in the desktop's
language unless another one is chosen. `python3 tools/translations.py de` puts everything that can be translated in that language's file, and
without a language it brings all of them up to date after texts changed.

## Audio CDs

They're on the page "Audio CD", in the settings or under "Look around". A CD is one long sound to the player, with an address
such as `cdda:///49HHV7Eb8UKF3aQiNmu1GR8vKTY-`, and its tracks are parts of that. That's how gaps, converting, ReplayGain and
AccurateRip work without anything of their own for CDs.

There was no drive to try it with. Everything was tested with images of CDs, which libcdio reads as if they were in one, and the
logic was compared with the C++ version's. To use an image, start the player with `FOOYIN_CD=/path/to/image.cue`. What only a
real drive can show is how it does with scratches, how fast it is, and whether it can tell where gaps are.

What's said about corrections while a damaged CD is read doesn't come through, and a CD isn't compared with AccurateRip while
it's copied, but before or after.

## projectM

Its scenes are one of the visuals, also in layouts. `fooyin-projectm` draws them and has to be next to the player, which works
without it too. If a scene brings it down, the music goes on. It needs projectM 4 with its playlist library, EGL and OpenGL 3.3:

```sh
blood build scenes.main -o fooyin-projectm
```

The scenes themselves aren't part of projectM's library. They're looked for in `~/.local/share/projectM/presets`,
`~/.projectM/presets` and `/usr/share/projectM/presets`, or in the folder that's chosen. There can be
favourites, and a list to choose from. It draws 30 pictures a second, where the C++ version can do more.

## Building the player

Needs the FFmpeg (with `libswscale` and `libavfilter`), SoXR, PulseAudio, TagLib, libebur128, libarchive, libopenmpt, libgme, libcdio, libcdio-paranoia and D-Bus development packages, and what Blood's `ui` package needs on Linux.

```sh
sh tools/fetch-wgpu.sh                      # once
blood build fooyin.main -o fooyin           # or add --dev for a faster build
./fooyin ~/Music                            # adds the folder; later starts remember it
python3 tools/install.py                    # optional: puts it in ~/.local with its menu entry and icons
```

`pkg/` holds Blood 0.0.19's `ui` packages without their tests, plus the library folder for wgpu. See "Building the
interface" below for why.

## Differences from the C++ version

- One visual moves at a time, also if there are several in a layout.
- Properties, settings and what else is a window of its own in the C++ version is a panel over the one window.
- A search bar looks as soon as its delay is over, but not on another thread, so a large library can hold up typing.

- Overlaps can have any shape. The C++ version always uses its sine for them.
- Sound is sent as 32-bit floats unless something else is chosen, where the C++ version goes by the file. 24 bits are really
  24, where the C++ version sends 32.
- Fading out again from silence stays silent. The C++ version jumps to full volume first.
- A track only fades out at its end if another one follows.
- FFmpeg's scanner also measures Ogg files, and albums with several formats. The C++ version gives them 52 dB. Silence gets no
  gain.
- SoXR is only used without FFmpeg when one of its finer settings is changed.
- When other tracks share their statistics, what's kept for tracks that aren't in the library stays, where the C++ version
  forgets it. How tracks are passed over is shared as well. Tracks in playlists that aren't in the library follow after a restart.
- A search that's kept narrows the list and the filters, but not the panel for browsing.
- Tracks that overlap are mixed before any effect. Those for each track go before those for all of them, so it only differs
  from the C++ version while two tracks overlap, for effects such as speed that aren't the same before and after mixing.
- Icons are the C++ version's own, drawn in the theme's colours, or the desktop's if that's chosen.
- F11 is handled by the window library, which doesn't pass it on. The desktop only knows of full screen that it or another
  shortcut turned on.
- Mixing surround sound down to stereo always comes before the other effects, and isn't done for files that are converted.
- One filter at a time can be a flow of covers. Frames, and names on or above the covers, aren't drawn there.
- A picture behind a part always fills it, and is either sharp or blurred.
- Tags aren't compressed in memory, lists aren't loaded in parts, and there are no styles of Qt and no plugins to switch off, so the
  settings for those are greyed out.
- When the queue is what plays, selecting a track doesn't make it come next.
- Playlists that are kept as files are written a few seconds after a change. A file with the same name that isn't from the
  player is left alone, which the C++ version writes over.
- What another program opens goes in a new playlist, or the one that's open, and plays. The C++ version puts it in one called
  "Default" in place of what was there.
- An open quote after `<` in a function's arguments, as in `$if(<"x`, is a parse error. The C++ parser never returns.
- `ß` is `ss` for every search. In the C++ version it isn't for some in quotes, so `"se"` finds `Straße` only here.
- `ɷ`, `ɼ`, `ꭋ` and `ꭌ` have capitals, since Blood's Unicode data is newer than Qt's.
- Functions added by plugins aren't recognised yet, only the built-in ones.
- With a file called `PORTABLE` next to the program everything is kept there, in `data` and `cache`.
- Tags and pictures of the file that plays are written once another one plays or the player closes, so that it isn't disturbed.
- What isn't loved any more on Last.fm or ListenBrainz stays loved here. Only new ones are taken over.
- The presets for the equaliser that come along can't be changed or deleted, so there's nothing to restore.
- Tempo, pitch and playback rate as parts of a layout change the first of these effects, and not a chosen copy. Tempo and rate
  are the same setting, once with the pitch as it was and once without, so one takes the place of the other.
- Artwork from Last.fm can be chosen. The C++ version has the code for it, but doesn't offer it.
- Days and times in the statistics are written as in the United States there, and as 2026-12-25 and 16:05 everywhere else.
- The library is in `~/.local/share/fooyin-blood/`, apart from the C++ version's, so neither can damage the other's.
- A few small parts are in C, since Blood's window code or its calls of C can't do that. `desktop/pointer.c` stands between it
  and the system's libraries, passes everything on as it was, and notes other mouse buttons than the left one.
  `desktop/drops.c` is for dragging files, `desktop/pictures.c` for pictures on the clipboard and `desktop/xkeys.c` for keys
  that work everywhere on X11. `audio/careful.c` counts what libcdio says about a CD, and holds the limit for big pictures.
- A folder that another program opens goes in a playlist, as in the C++ version, but the first one of all makes the library.
- Tracks whose files are gone leave the library, but what's known about them stays, also for playlists. The C++ version
  forgets those that no playlist has at the next start, and with them when they were added.
- Tags are saved, tracks rated and files opened while folders are looked through. Listening histories wait for that, since
  they're matched to the library.
- The encoding of old texts is guessed from fewer languages than ICU knows, with a guess of its own.
- Links made by `$applink` can't be pressed, since they'd start a program and a file's tags could have one too.
- Seeking in MP3 and raw AAC files is exact. FFmpeg only estimates it for variable bitrates, so the port reads through
  the packets instead. WMA is exact to a millisecond, which is all its timestamps allow.
- FFmpeg's structs are read at fixed offsets, which hold for FFmpeg 6 to 8. Other versions are refused, so check the
  offsets in `audio/ffmpeg.blood` before allowing a new one.
- `$timems()` without an argument gives nothing. It crashes the C++ version, as does `$mod` by zero, and `$progress2`
  with a total of 0 makes it draw billions of characters.
- `$longest` gives the longest text. The C++ version gives the last one alphabetically.
- Searching for `strasse` finds `Straße`.
- Headers in lists are all as high as the first one needs, unless a height is set. A list with everything of a track in one column
  is made with a single column whose script says it all.
- `SORT BY` and `LIMIT` also work along with plain words. The C++ version forgets them then.
- The window can't start maximised, since Blood's `ui` package has no way to. The A and B of a repeated section are in the
  accent colour, and moving them never jumps.
- Functions count characters, where the C++ version counts an emoji as two.
- Without a date, `%<year>%` is empty and not `-1`. A negative width in `$num` and `$hex` doesn't add zeros at the end,
  and `$applink` encodes text that's already encoded once more, so it comes back as it was.
- Sorting follows fooyin's order for Latin text without using ICU. Other scripts sort by character.
- The spectrogram that moves is drawn again up to 30 times a second and in whole pixels, so it moves less smoothly than the
  C++ version's.
- Of what a theme file can say about how controls look, about half is drawn. What isn't is only kept, and only in the window
  for it if that's asked for: outlines for the keyboard's focus, reliefs, halos, tapered sliders, borders that change their width under the pointer,
  icons in another colour, dock widgets, and buttons with two parts.
- FFmpeg can't use a proxy over SOCKS5, so stations go through one of the program's own then, which only this computer can
  reach and only with a key that's new each time (`online/relay.blood`).
- ALSA's devices and the sound server's are the outputs. PipeWire and JACK are reached through the sound server.
- FFmpeg decodes most files here. The page for decoders has the C++ version's names all the same: a kind of file can be played as
  long as one of those that are for it is on.
- Saving the gain of an Opus file only changes its tags unless something else is chosen. The C++ version puts the album's
  in the header.
- Pictures are turned into other kinds by FFmpeg and not by Qt, so the files aren't the same as the C++ version's.
- Pictures of stations are never fetched from the computer's own network, as anyone can enter an address in the station
  directory. SVG pictures aren't shown. The pictures can be turned off.
- A station that's paused is connected to again when it goes on, so it plays what's on then.
- What comes after a file on the internet, or a file on the internet that comes next, starts with a gap, since it's only
  opened then. Nothing that's played from there counts in the history, but
  what stations said they played is in a list of its own on the Statistics tab.
- Music in an archive is unpacked to a file in `$TMPDIR` or `/tmp` that's removed as soon as it's open. The next track is
  unpacked bit by bit while the current one plays. Archives that need a password can't be read, as in the C++ version.
- `%filename_ext%` of a file that's in no folder of its archive is its name, without the archive's before it.
- Converting uses the equaliser and effects as they're set for playing, all of them or none. In the C++ version there's a
  separate list of them for converting.
- A converted file never replaces the one it's made from, which the C++ version allows. If its volume was made even it has
  no ReplayGain tags, since those would change it once more.
- 32-bit sound becomes 24-bit in FLAC and Apple Lossless files, since FFmpeg's encoders do that, as in the C++ version.
  Checking new files says so.
- What the services know of a track only adds plays and loves here. In the C++ version a service that doesn't know of a love
  takes it away.
- Logging in to Last.fm goes on after pressing a button, where the C++ version notices by itself. The keys to the accounts
  are in `~/.local/share/fooyin-blood/scrobbles`, which only the user can read, but they aren't encrypted.
- Blood's web client puts its own name before the player's when it asks a site for something.
- Fades for pausing, stopping and seeking start after what the sound server already has, which is 150 ms unless more is kept ready
  on the Sound page.
- A file that a CUE sheet is about is only moved with its whole folder, and keeps its name. Then the sheet still fits.
- An archive only goes in the trash after extracting if everything in it is there. The C++ version doesn't mind files whose
  names it finds unsafe.
- Everything in a list is selected with Ctrl+Shift+A, since Ctrl+A is for text here. For the same reason, tracks are copied, cut and
  pasted with Ctrl+Alt, which only works inside the player.
- A shortcut needs Ctrl or Alt or one of F1 to F12, since it comes before typing. So play and pause is Ctrl+P and not the
  space bar, and going half a minute back or forward is with Alt+Shift and an arrow, not with Ctrl.
- Shortcuts that work everywhere need a desktop with the portal for them. The C++ version can do without one on X11.
- Holding a shortcut that works everywhere only repeats seeking and the volume, not things like play and pause.
- The MD5 and CRC32 of 24-bit sound are of three bytes for each sample, so that they're what FLAC files have. The C++
  version takes the four it keeps them in.
- Only the Cover Art Archive and Deezer are asked for pictures unless others are chosen, and only the first three albums at
  Discogs are looked at.
- Pictures from the Cover Art Archive are at most 1200 pixels wide or high. The C++ version gets the originals.
- Seeking in tracker modules is exact. The C++ version goes to the next row.
- Changed settings for tracker modules are heard at once, and a module that starts over is shown as long as it plays. When
  lengths change, games' files are read again. In the C++ version that waits until a song is played.
- Playing faster or slower at the same pitch is worked out here instead of by SoundTouch, which can't be called from Blood,
  so it sounds a little different.
- An M3U title can contain ` - `. The C++ version drops everything after a second one.
- Repeating an album goes through its own tracks, even when other tracks are mixed in between them.

- The format of a file, how many bits it has and whether it's lossless are what TagLib says (`audio/kinds.blood`). For kinds
  of files that it doesn't read, they go by the file's name, where the C++ version asks FFmpeg.
- When two tracks tie for the most days in a row, the one with the lowest hash is shown. The C++ version picks either.
- A phone in a Namida backup is always called "Namida" when it's new, since there's nowhere to give it a name yet.

- JPEG, PNG, GIF, WebP and BMP pictures can be shown. The C++ version shows whatever Qt has plugins for, such as SVG.
- Pictures are only read from inside files that TagLib supports, where the C++ version also asks FFmpeg.
- A `[` in the name of an artist or folder is only that when looking for pictures. In the C++ version it starts a set of
  characters, so `Artist [UK].jpg` isn't found.
- Saving tags only touches the ones that changed, where the C++ version writes all of them again. If a file can't hold a
  change, or another tag would change along with it, nothing is saved and the player says why.
- Custom tags, performers and totals are kept in WMA files, under their own names. The C++ version leaves them out without
  saying so. Names with a `/` are refused, and so are several artists, which TagLib joins into one.
- `%tool%` is only known for MP3 files. The C++ version also has it for kinds that it reads through FFmpeg. `%tagtype%` says
  nothing for WavPack, MP4 and WMA files, as in the C++ version.
- `%output_channel_mask%` goes by the number of channels, `%output_buffer_length%` is the length that was asked for, and
  `%output_dsp_preset%` is the saved preset that the sound settings are the same as.
- `%frontcover%`, `%backcover%` and `%artistpicture%` show pictures in columns that have nothing else.
- Tracks in playlists and the queue whose files are gone are always marked when the player starts. The C++ version has a setting
  for it, which is off at first. Nothing is marked in a library folder that isn't there or is empty.
- Ratings in MP3 files go in an `FMPS_RATING` tag and a `POPM` frame. The C++ version leaves the first out if it writes the
  second. A frame is only added if there's room for it in the tag, which there is after TagLib has saved it.
- A `RATING` tag only comes along with `FMPS_RATING`, since a 1 could be one star or all of them.
- An MP3 file with a tag that ID3v2.3 has no place for, such as a mood or the day of an original date, keeps ID3v2.4. The
  C++ version loses such tags without saying so. An MP3 file that only has ID3v1 gets ID3v2 as well.
- A CUE sheet in an ID3v2.3 tag isn't cut up at its semicolons, which the C++ version does.
- MP3, AIFF, WAV and MP4 files can't have a total without a number, and MP4 files only take plain numbers. The C++ version
  puts others in custom tags that most players don't read.
- Several values in a WMA file keep their order, and a rating can be taken out of an MP4 file. In the C++ version the
  first changes with each save and the second doesn't work.
- Taking the front picture out of a file also takes the ones marked as "other", since those are shown as the front too.
  In the C++ version they stay, so the picture can seem not to have gone.
- Extracting a picture never writes over one that's already in the folder. The C++ version does.
- MP4 files don't take WebP pictures, which the C++ version turns into JPEG first. WavPack, APE and Musepack files don't
  take artist pictures, since TagLib's C interface has none there.
- Adding a folder that has library folders inside it puts it in their place. The C++ version keeps them side by side.
- Stations are read ahead in a thread of their own (`audio/feed.blood`), and only heard once a quarter of that is there. If the
  connection stops, that's heard to its end first.
- A lookup of tags works on its own copy of the tracks, so what's typed in the tag editor meanwhile isn't changed by it.
- The desktop is told that the window can't be raised, since Blood's `ui` package can't do that on Linux.
- A second player, such as the C++ version, gets a name of its own from the desktop. In the C++ version it gets none.
- What's left out applies to the whole library, not to one folder of it.
- Chapters need FFmpeg 7 or newer, and titles of Matroska files FFmpeg 8. The tags of a chapter can't be changed.
- DTS in FLAC files is written to a temporary file while it plays. The C++ version decodes it as it goes.
- Music in a library folder twice, once through a link, is known by where it really is. The C++ version takes the first by name.
- Clearing the listening history only clears what's shown: plays that count, everything that was heard, or songs of stations.
  The C++ version's command is about the second of these.
- Watching folders is on unless it's turned off on the page for library folders. In the C++ version it's off at first, and noticing
  changes to the files themselves is a second setting.
- A file that's moved or renamed keeps its place in playlists and the queue, whether or not the player was running.
- If a library folder is suddenly empty, its tracks are kept, since that's how the folder of an unplugged drive looks. The
  player looks again every ten seconds, so they're brought up to date when the drive is back.
- Colours from the artwork are worked out in a simpler way than the C++ version's, so they can differ a little. They need the
  artwork panel to be open.
- With nothing playing, the artwork of the selected track is shown. The C++ version keeps the last one that played.

- When two CUE sheets are about the same file, the first by name counts. In the C++ version it's whichever is read last.
- A track that starts somewhere else after its sheet is edited keeps its place in playlists, like one whose file moves.
- Ratings of a track that has a file of its own go in that file even if changes are saved in sheets, which can't hold them.
- Files that a CUE sheet names but that aren't there are left out. The C++ version has a setting for that.
- Tracks of a sheet in a file's tags don't have the sheet itself as a tag, so it isn't offered for editing.
- Turning the equaliser off plays what was still in it. The C++ version drops up to a tenth of a second.
- While music plays, only sleeping is prevented. The C++ version prevents logging out too, which GNOME then asks about.
- Going on from where you left off can wait for play to be pressed. The C++ version then starts the track again, and here it goes on in the middle.
- Autoplaylists follow plays, ratings and loves within a second. In the C++ version those only show after something else
  changes in the library.
- A random order in an autoplaylist stays the same until the player closes. In the C++ version it's another one each time
  anything changes.
- Searches with a number and then another condition without `AND`, such as `year < 5 album PRESENT`, work. They end the
  C++ version with an exception.
- Lyrics are only looked for online when the button is pressed, or for every track without any if "By itself" is on. It's
  off at first, as in the C++ version. What isn't found is remembered until the player closes, not for good.
- Lyrics that save themselves never replace others, and only do so for tracks that had none.
- The button always looks online. The C++ version doesn't if there are lyrics in a file or in tags already.
- Only LRCLIB and lyrics.ovh are asked for lyrics unless others are chosen. In the C++ version it's all but DarkLyrics.
- Lyrics from NetEase that have times for words are used even if some lines are about who made the song. The C++ version
  goes back to times for lines then.
- Saving lyrics asks before it replaces others. The C++ version replaces them.
- Lyrics files are read as UTF-8, UTF-16 with a byte order mark, or else Windows-1252. The C++ version guesses other
  encodings too, such as those of older Chinese files.
- Times in lyrics can only have the digits 0 to 9. Names with a `İ` are compared whole when checking lyrics from online,
  where the C++ version cuts them short.

## Moving a listening history over

The port can't read the C++ version's database. Export the listening history there, then open the file here: type its
path in the Files row and press Open. This brings the listens and statistics, but not ratings or play counts, which
aren't in that file. "Save as" on the Statistics tab writes one that the C++ version can import.

## Comparing with the C++ version

`parity/` runs the port on a file of inputs. `parity/cpp/` has the matching C++ programs, which link to
`libfooyin_core`, and the `compare_*.py` scripts in `parity/` generate inputs and compare the results.
`compare_eval.py` compares evaluation, searches and sorting. `compare_history.py` compares track hashes, statistics,
imports, exports and finding a phone's files. `compare_gain.py` compares ReplayGain, `compare_lyrics.py` reading lyrics, `compare_cue.py` reading and changing CUE
sheets, `compare_auto.py` autoplaylists, `compare_qt_theme.py` themes in layouts, `compare_disc.py` artwork as discs, `compare_formatting.py` marks in text, `compare_regroup.py` which tracks share statistics, `compare_sound.py` fades, effects and bits, `compare_loud.py` FFmpeg's scanner, `compare_stereo.py` mixing surround down, `compare_share.py` how layouts share out room and their files, `compare_tree.py` the library tree, `compare_filter.py` filter columns, `compare_wave.py` waveforms, `compare_spectrum.py` the spectrum's bars, `compare_songs.py` tracker modules and game music (against their libraries), `compare_check.py` finding damage (against `ffmpeg`), `compare_equaliser.py` the equaliser's sound,
`compare_convert.py` converted files, and
`compare_kinds.py` which format files are in, and
`compare_tags.py` has each version change the same
files, and compares what both then read. `compare_cover.py` compares pictures and where they're
found, and `compare_put_cover.py` putting them in files. `compare_decode.py` and `compare_seek.py` check a folder of music against `ffmpeg` instead.

## Building the interface

Blood's `ui` package can't be used as an external dependency on Linux here: Blood blocks the inline assembly it needs
and headers from outside the package. It works as a workspace member with `allow_ffi: true` and `wgpu-native` 29 in its
own `linux/` folder.

`pkg/ui/linux/` has four changes of ours. Keep them when updating the package:

- Clicks carry the modifiers that are held, for Ctrl and Shift selection.
- The backup font is one with stars, hearts, Chinese, Japanese and Korean, if there is one. The package only uses one
  backup font, so characters that neither it nor the main font has, such as many emoji, still show as boxes.
- `Window.pixel_size` and `Window.read_pixels` also work for a window, from the frame after the first time they're asked, for the
  picture of the old layout while another one comes.
- `Window.font` can also change the four weights of the main font, for drawing (`text_linux.c`) and measuring
  (`wgpu_linux.c`).
