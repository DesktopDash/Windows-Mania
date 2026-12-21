# Build Sonic Windows Mania

The source package contains the desktop adapters and patches used by version 1.4. Retail Sonic Mania data is required separately to run it.

## Tools

- Windows with PowerShell.
- Git available on PATH.
- Zig **0.13.0** for the supplied Windows build script.
- Network access for the initial upstream checkout and submodules.

## Build

From the repository root:

```powershell
powershell -File .\Source\Build.ps1 -Zig "C:\Tools\zig-0.13.0\zig.exe"
```

Replace the example Zig path with your installed compiler. The script clones
`RSDKModding/Sonic-Mania-Decompilation` and checks out revision
`9dc699428420d752af9767bdb13f585ee0881bc0`, including its pinned submodules.
It applies the game and engine patches, copies the desktop adapters and builds
`Source/build/artifacts/Windows Mania.exe` and `Game.dll`.

The script uses optimized compilation, omits linker debug records, maps diagnostic
source paths to neutral paths and builds with `RETRO_DISABLE_PLUS=1`.
Keep the upstream license's default-DLC restriction intact when redistributing
builds. The creator-supplied icon and release version resource are included.

Use the generated EXE and DLL together with the runtime settings and launcher
from the matching application release. A compiler build does not create a
complete application ZIP, and it does not include retail game data.

The script applies patches and copies adapters only when it creates the initial
checkout. For a new source revision, use a fresh checkout/build folder so old
patches and adapters are not inadvertently reused. Preserve local work before
moving an existing build folder.

The build also produces Windows Mania Updater.exe; keep it beside the game.
Run python Source/Test-Updater.py after building for isolated updater fixtures.
Tests use updater-test-results in the current folder and never a real install.
Delete or rename that test-results folder before repeating the tests.
