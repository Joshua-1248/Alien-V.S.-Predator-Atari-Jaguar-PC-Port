# RE #37 R117 source reconstruction provenance

All user-supplied original source archives remain unchanged. Runtime ROM and SDK references are **not** included. The complete source tree in this release was assembled as follows:

1. Start from `AVP_RE36_R115_COMPLETE_SOURCE.zip` / `SOURCE/`.
2. Overlay every file in `AVP_RE36_R116_GITHUB_READY_SOURCE.zip` / `GITHUB_READY/`.
3. Restore the user-supplied `native-builds.yml` from `AVP_RE36_R116_RESTORE_CI_WORKFLOWS(1).zip`.
4. Apply R117 bot safe-retreat changes and tests; see included clean-replay unified patch.
5. Bring forward the previously published post-R116 Windows build fixes: jaguar low-memory GCC attribute, Win32 bounded ROM glob, gamepad test variable scope, and Windows executable-only packaging target. The exact historic patches are stored in this directory.
6. Build and test both GCC and Clang native Linux targets with the Jaguar reference engine explicitly enabled.

## Original inputs and SHA-256

- `AVP_RE36_R115_COMPLETE_SOURCE.zip`: `cf5b3bb5871531756b6d28a7a13909e8e85119f7579d1cad1d78dac3e5407389`
- `AVP_RE36_R116_GITHUB_READY_SOURCE.zip`: `fe541c0acc2b7dcab2933dbef0ccc6671f07483b2e9ca183720e10103a3d4b30`
- `AVP_RE36_R116_RESTORE_CI_WORKFLOWS(1).zip`: `36691cf9dfa281921e098239feab308c8dbb59512fa7406be0f07e10d873b2ca`
- `RE37_R116_TO_R117_VERIFIED.patch`: `445b2a12d5e3d342ae6b632143a94edf311ee11731f960972ab638869db7bf38`

## Exact source differences

The two R116-to-R117 gameplay/test modifications are:

- `new/multiplayer/local_mp_bot.c`
- `new/multiplayer/tests/test_local_mp_bot.c`

No original Jaguar physics, title renderer, DSP, gameplay attack, sound file, or original cartridge ROM is modified by this bot correction. Additional carried-forward R116 changes are solely restored Windows build compatibility maintenance.

Note: R116 `GITHUB_READY` is the source of the bot changes in R116. The complete R115 archive retains historical documents not present in the smaller GitHub-ready overlay.
