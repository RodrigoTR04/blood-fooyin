# Porting fooyin to Blood

The C++ in `src/` stays the reference until the Blood version of a module replaces it. A module counts as ported once
its tests are ported and it gives the same results as the C++ code on generated input.

The plan is a small working player first, then the remaining features and plugins.

| Module | Status |
| --- | --- |
| Script scanner, script and query parser, script dates | Ported and compared with the C++ code |
| FFmpeg decoder (`audio/decoder.blood`) | Decodes local files exactly as `ffmpeg` does. Network streams aren't ported |
| Playback (`audio/`) | Works: play, pause, seek, volume, gapless when the format stays the same |
| Tags (`audio/tags.blood`) | Reads the common ones. Writing isn't ported |
| Library (`library/`) | Scans folders at startup and remembers them. Watching for changes isn't ported |
| Window (`app/`) | Tabs for the library, playlists and queue, columns and sorting by script, searches, transport, play modes, seek bar and volume |
| Script evaluation (`core/script/`) | Every function, and the variables for what's ported so far. Searches and sorting give the same results as the C++ code on generated input, and scripts do apart from the differences below |
| Playlists (`core/playlist/`) | Several playlists, repeat and shuffle modes, M3U and PLS files. CUE sheets, autoplaylists and locking aren't ported |
| Queue (`core/playlist/queue.blood`) | Works as "playlist with overrides". Using the queue as the playback source isn't ported |
| Ratings, play history, statistics, artwork | Not started |
| Layouts, themes, settings, plugins | Not started |

## Building the player

Needs the FFmpeg, PulseAudio and TagLib development packages, and what Blood's `ui` package needs on Linux.

```sh
sh tools/fetch-wgpu.sh                      # once
blood build fooyin.main -o fooyin           # or add --dev for a faster build
./fooyin ~/Music                            # adds the folder; later starts remember it
```

`pkg/` holds Blood 0.0.19's `ui` packages without their tests, plus the library folder for wgpu. See "Building the
interface" below for why.

## Differences from the C++ version

- An open quote after `<` in a function's arguments, as in `$if(<"x`, is a parse error. The C++ parser never returns.
- `ɷ`, `ɼ`, `ꭋ` and `ꭌ` have capitals, since Blood's Unicode data is newer than Qt's.
- Functions added by plugins aren't recognised yet, only the built-in ones.
- The library is in `~/.local/share/fooyin-blood/`, apart from the C++ version's, so neither can damage the other's.
- Seeking in MP3 and raw AAC files is exact. FFmpeg only estimates it for variable bitrates, so the port reads through
  the packets instead. WMA is exact to a millisecond, which is all its timestamps allow.
- FFmpeg's structs are read at fixed offsets, which hold for FFmpeg 6 to 8. Other versions are refused, so check the
  offsets in `audio/ffmpeg.blood` before allowing a new one.
- `$timems()` without an argument gives nothing. It crashes the C++ version, as does `$mod` by zero, and `$progress2`
  with a total of 0 makes it draw billions of characters.
- `$longest` gives the longest text. The C++ version gives the last one alphabetically.
- Searching for `strasse` finds `Straße`.
- Functions count characters, where the C++ version counts an emoji as two.
- Without a date, `%<year>%` is empty and not `-1`. A negative width in `$num` and `$hex` doesn't add zeros at the end,
  and `$applink` encodes text that's already encoded once more, so it comes back as it was.
- Sorting follows fooyin's order for Latin text without using ICU. Other scripts sort by character.
- Opening a playlist file leaves out addresses, since streams can't be played yet, and CUE sheets.
- An M3U title can contain ` - `. The C++ version drops everything after a second one.
- Repeating an album goes through its own tracks, even when other tracks are mixed in between them.

## Comparing with the C++ version

`parity/` runs the port on a file of inputs. `parity/cpp/` has the matching C++ programs, which link to
`libfooyin_core`, and the `compare_*.py` scripts in `parity/` generate inputs and compare the results.
`compare_eval.py` compares evaluation, searches and sorting. `compare_decode.py` and `compare_seek.py` check a folder of music against `ffmpeg` instead.

## Building the interface

Blood's `ui` package can't be used as an external dependency on Linux here: Blood blocks the inline assembly it needs
and headers from outside the package. It works as a workspace member with `allow_ffi: true` and `wgpu-native` 29 in its
own `linux/` folder.

`pkg/ui/linux/` has one change of ours: clicks carry the modifiers that are held, for Ctrl and Shift selection. Keep it
when updating the package.
