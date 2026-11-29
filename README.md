
Important: I did not use manifest mode in this project; instead, I included all headers directly. Please keep this in mind when building the project. I have provided more details below.

It still doesn't work well!!! The T-pose still appears frequently in version 1.7.104.

# Animation Queue Fix NG
— fork with Skyrim AE 1.7.104 support

A fork of [Ershin's AnimationQueueFix](https://github.com/ersh1/AnimationQueueFix) with a vtable-based hook that works on **Skyrim SE, AE (including 1.7.104) and VR** from a single build.

The original mod hooked `Queue + 0x2B` — a hardcoded byte offset that no longer points to `UpdateQueue` on 1.7.104, so the mod silently stopped working. This fork replaces it with `write_vfunc` hooks on `hkbClipGenerator::Activate` (idx `0x4`) and `Update` (idx `0x5`), and drains the animation queue after each call with a 5 ms rate-limit. The queue-drain logic itself is unchanged.

I want to express my sincere gratitude to **Ershin** — both for the original mod and for [OpenAnimationReplacer](https://github.com/ersh1/OpenAnimationReplacer), whose `write_vfunc` pattern this fork follows.

## Requirements

- **Visual Studio Community 2022** — with "Desktop development with C++". *Not* Insiders, *not* VS 2026 — the toolset must match the one vcpkg used to build `fmt`/`spdlog`.
- **PowerShell 7** (`pwsh`) — required by vcpkg to build ports.
  ```
  winget install --id Microsoft.PowerShell --source winget
  ```
- **Vcpkg** — standalone, installed at `D:\vcpkg` (adjust the path below if different).
  ```
  cd D:\
  git clone https://github.com/microsoft/vcpkg.git
  cd D:\vcpkg
  .\bootstrap-vcpkg.bat
  ```
  Do **not** use the vcpkg bundled with Visual Studio — its bundled Ninja fails on `fmt`.
- **CommonLibSSE-NG** — clone separately, e.g. to `D:\Game images\Mods skyrim\CommonLibSSE-NG`.
- **Address Library for SKSE** — version 12 or newer. For 1.7.104 the file `versionlib-1-7-104-0.bin` must be in `Data\SKSE\Plugins\`.

## Dependencies (via vcpkg, classic mode)

The project is built **without** vcpkg manifest mode. Install dependencies once for the `x64-windows-static-md` triplet:

```powershell
cd C:\
& "D:\vcpkg\vcpkg.exe" install spdlog:x64-windows-static-md fmt:x64-windows-static-md
```

If CMake later complains about a missing package, install it the same way: `vcpkg install <name>:x64-windows-static-md`.

## Building

1. Clone the repository and open the project folder.

2. Disable manifest and preset mode (rename, do not delete):
   ```
   vcpkg.json          → vcpkg.json.bak
   CMakePresets.json   → CMakePresets.json.bak
   ```

3. Create `CMakeSettings.json` in the project root:

```json
{
  "configurations": [
    {
      "name": "x64-Release",
      "generator": "Ninja",
      "configurationType": "RelWithDebInfo",
      "buildRoot": "${projectDir}\\out\\build\\${name}",
      "installRoot": "${projectDir}\\out\\install\\${name}",
      "cmakeCommandArgs": "-DVCPKG_TARGET_TRIPLET=x64-windows-static-md -DCommonLibSSEPath=\"D:/Game images/Mods skyrim/CommonLibSSE-NG\" -DCompiledPluginsPath=\"${projectDir}/out/install/${name}\" -DENABLE_SKYRIM_VR=OFF -DCOPY_OUTPUT=OFF",
      "inheritEnvironments": [ "msvc_x64_x64" ],
      "cmakeToolchain": "D:/vcpkg/scripts/buildsystems/vcpkg.cmake"
    }
  ]
}
```

Adjust `-DCommonLibSSEPath=…` and `cmakeToolchain` to match your paths. Set `-DENABLE_SKYRIM_VR=ON` if you need a VR-capable build.

4. In Visual Studio: **File → Open → Folder**, pick the project. Then **Project → Delete Cache and Reconfigure** (required on the first build), then **Build → Build All**.

The `.dll` ends up in:
```
out\build\x64-Release\AnimationQueueFix.dll
```

Copy it to `Data\SKSE\Plugins\` (or into your mod manager's virtual folder).

## Verify

`Documents\My Games\Skyrim Special Edition\SKSE\AnimationQueueFix.log` should contain:

```
[I] AnimationQueueFix v1-0-2-0
[I] Hooking...
[I] [Runtime] 1-7-104-0
[I] [Hook] hkbClipGenerator::Activate hooked (vtable idx 0x4)
[I] [Hook] hkbClipGenerator::Update hooked (vtable idx 0x5)
[I] [Hook] UpdateQueue drains after Activate + Update
[I] ...success
```

In-game, the T-pose glitch (most visible when spamming fast attacks / weapon swaps during combat) should become effectively unnoticeable. If it still slips through occasionally, lower the rate-limit in `DrainQueue` from `5 ms` to `2 ms`; if you see microstutters in heavy combat, raise it to `10 ms`.

## Notes

- **VR.** `CompatibleVersions` declares `SKSE::RUNTIME_VR_1_4_15`, and `Offsets.h` already supplies the VR `REL::VariantID` argument. A single build works on all three runtimes — but you need `-DENABLE_SKYRIM_VR=ON` at CMake configure time to include the VR offset database.
- **Toolset consistency.** If you switch Visual Studio versions, rebuild vcpkg ports with the new toolset (`vcpkg remove` then `vcpkg install` again), otherwise you'll hit `LNK2038 RuntimeLibrary mismatch`.

## Credits

- **Ershin** — original [AnimationQueueFix](https://github.com/ersh1/AnimationQueueFix); the queue-drain logic is theirs.
- **alandtse / CommonLibSSE-NG contributors** — the framework that makes a single cross-version build possible.
- **Ershin / OpenAnimationReplacer** — the `write_vfunc` hooking pattern this fork follows.

## License

[GPL-3.0-or-later](COPYING) WITH [Modding Exception AND GPL-3.0 Linking Exception (with Corresponding Source)](EXCEPTIONS). Specifically, the Modded Code is Skyrim (and its variants) and Modding Libraries include [SKSE](https://skse.silverlock.org/) and Commonlib (and variants).
