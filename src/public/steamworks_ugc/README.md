# Steamworks SDK headers for Workshop support

The Steam Workshop code needs a newer `ISteamUGC` than the old Steam headers in `src/public/steam`.
That part is built against the headers of **Steamworks SDK 1.65**. The interfaces themselves are
requested by version through the engine's own steam api (`ISteamClient::GetISteamGenericInterface`),
see the comment at the top of `src/wars_steamugc/wars_steamugc.cpp`.

These headers are not in the repository: the Steamworks SDK Access Agreement only allows
redistributing the `redistributable_bin` folder.

## You only need them to build `wars_steamugc.dll`

The code that uses these headers is in its own dll, `wars_steamugc.dll` (`src/wars_steamugc/`),
which `client.dll` and `server.dll` load at runtime from `lambdawars/bin`. So:

- **Building `lambdawars.sln` (client, server) doesn't need the headers.** The Workshop keeps
  working with the `wars_steamugc.dll` that is already in the game's `lambdawars/bin`.
- **Only rebuild `wars_steamugc.dll` when its code changes:** `src/wars_steamugc/wars_steamugc.cpp`
  or `src/game/shared/lambdawars/wars_steamugc_interface.h`. Then commit the new dll to
  `lambdawars/bin` in the game repo.
- Without the dll, or with a dll of another interface version, the game runs normally and reports
  the Workshop as not available (console: `Workshop: not available: ...`).

## Building `wars_steamugc.dll`

1. Download the Steamworks SDK from https://partner.steamgames.com/downloads/list
   (requires a free Steamworks account and accepting the SDK Access Agreement).
2. Copy these files from `sdk/public/steam/` into this folder:

   - `isteamremotestorage.h`
   - `isteamugc.h`
   - `isteamutils.h`
   - `steam_api_common.h`
   - `steam_api_internal.h`
   - `steamclientpublic.h`
   - `steamtypes.h`
   - `steamuniverse.h`

3. Run `compile_lw_engine.bat --workshop` (installs the dll with the other files), or build
   `src/wars_steamugc/wars_steamugc.vcxproj` (Release, Win32) and copy
   `src/wars_steamugc/Release/wars_steamugc.dll` to the game's `lambdawars/bin`.

Only `wars_steamugc.cpp` may include these headers. They are wrapped in their own namespace there.
When updating to a different SDK version, check that the Steam client still provides the
`STEAMUGC_INTERFACE_VERSION` and `STEAMUTILS_INTERFACE_VERSION` of the new headers.

## Changing the interface between the dlls

`IWarsSteamUGC` in `wars_steamugc_interface.h` is the contract between `wars_steamugc.dll` and
`client.dll` / `server.dll`. When you change it, also change `WARS_STEAMUGC_INTERFACE_VERSION`
(`WarsSteamUGC001` → `WarsSteamUGC002`), and rebuild and commit the dll together with the new
client and server. An old dll then refuses the new version instead of being called the wrong way.
