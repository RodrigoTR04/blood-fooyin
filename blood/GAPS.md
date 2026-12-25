# What's missing

What the C++ version has and this one doesn't, or does differently, from going through all of its source files, settings,
actions, layout parts, script names and texts. What loses or hides music or data is first, and then what's noticed the
soonest. Something is taken out of here once it's done.

It was found by reading, so look for a thing once more before building it. `NEW` and other names with numbers are from the
lists that were used for that.

## 1. Anything that loses or hides music or data

## 2. Noticed at once

## 3. Noticed in regular use

## 4. Noticed by some users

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
