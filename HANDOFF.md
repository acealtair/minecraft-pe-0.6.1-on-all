# Handoff (2026-12-29)

## Rules from the owner
- Commit straight to `main`; never push to the parent repo. Keep answers short and go easy on context.
- CI builds Android arm64 only (`.github/workflows/build.yml`). `platforms-once.yml` is manual start only.
- App ID `com.mojang.minecraftbe` (Android package ID only).

## Working notes
- New `.cpp` files must be added to `project/android/jni/Android.mk` (iOS, win32, Pi and server lists are separate).
- Android sounds are `.ogg` in `project/android_java/res/raw` plus `SoundPlayer.java`; desktop uses PCM headers.
- Many files are CRLF. Desktop build: CMake at the repo root.
- `Overcooked.h` gates the border; set to false only when the owner says so.

## Not verified on a phone
World Border option (Beta seen on desktop only, Void not seen), lightning damage/fire,
reworked Inventory/Armor/Craft tabs (survival, workbench, stonecutter not checked anywhere), snowy tree undersides outside the wall, Edit World game mode switch keeping items,
anything in multiplayer.

## Platforms (last one-off run)
Server compiles. Windows and Pi stop on missing outside libraries (EGL, png, SDL);
the win32 project also lists a missing NATPunchHandler.cpp. iOS never got a runner.

## Bucket
Live rule sync to guests, Beta/Original mode, world sizes, texture packs,
button art (owner will draw), own sort methods for the All tab, iOS, mods last.
