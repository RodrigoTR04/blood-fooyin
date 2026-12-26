# What's missing

What the C++ version has and this one doesn't, or does differently. The first list came from going through all of its source
files, settings, actions, layout parts, script names and texts, 8,478 things in all. Each has been looked at: 7,716 are built,
180 are done another way on purpose, and 582 aren't features. That was read and compared by hand and by searching the code, so
a small thing can still have been taken for done. Something is taken out of here once it's done.

## Only tried with stand-ins

These are built, but nobody has used them with the real thing yet:

- Copying from a real CD drive. Images of CDs were used.
- Services on the internet that need an account: scrobbling, and artwork from Last.fm, which also needs a key of one's own.
- Discord, a system tray, and the desktop's portals for files and shortcuts.
- ALSA straight to a sound card, projectM's scenes in the AppImage, and dragging or copying pictures with Wayland.

## Small things that are left

- In a theme file, the spacing and margins between controls (`layout` in its appearance). The settings here are at fixed places.
- The menu bar shows itself as a whole with Alt, instead of as one menu with all of them in it, and Alt with a letter doesn't open
  one of its menus while it's hidden.
- Playlists from the internet are told by their name and what's in them, and not by the type the server says.

## Not for building

- Translations of this version's own wording. About half of its texts are the C++ version's and have its translations, with
  plural forms. The other half needs translators ([Other languages](PORTING.md#other-languages)).
- Loading plugins, Qt's styles and what only concerns Qt's own workings. What the C++ version's plugins do is built in.

What's done in another way, or only in part, is under [Differences from the C++ version](PORTING.md#differences-from-the-c-version).
