# What's missing

What the C++ version has and this one doesn't, or does differently. The first list of these came from going through all of its
source files, settings, actions, layout parts, script names and texts, and all 79 sections of it have been worked through.
Something is taken out of here once it's done.

## Found again when the list was checked

- Artwork from Last.fm (src/gui/artwork/sources/lastfmartwork.cpp). The sites here are the Cover Art Archive, Discogs, Deezer and
  TheAudioDB.
- Keeping everything next to the program, with a file called PORTABLE (src/core/corepaths.cpp).
- How long a track was listened to before the player closed, for one that goes on from there (src/core/engine/enginehandler.cpp).
- Arrow keys, Delete and 0 on the part for ratings (src/gui/controls/ratingcontrol.cpp).

## Not checked one by one

About 1,000 of the 8,478 things that were gone through belong to sections that are done, but weren't looked for again by
themselves. In a sample of 37, about 30 were there. So some more small ones have to be expected, mostly messages and single
options.

## Not for building

- Translations of this version's own wording. About half of its texts are the C++ version's and have its translations, with
  plural forms. The other half, about 1,950, need translators ([Other languages](PORTING.md#other-languages)).
- Loading plugins, Qt's styles and what only concerns Qt's own workings. What the C++ version's plugins do is built in.

What's done in another way, or only in part, is under [Differences from the C++ version](PORTING.md#differences-from-the-c-version).
