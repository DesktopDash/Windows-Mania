param([Parameter(Mandatory=$true)][string]$Zig)
$ErrorActionPreference='Stop'
$Zig=(Resolve-Path -LiteralPath $Zig).Path
$buildRoot=Join-Path $PSScriptRoot 'build'
$checkout=Join-Path $buildRoot 'mania'
$artifacts=Join-Path $buildRoot 'artifacts'
New-Item -ItemType Directory -Force $buildRoot,$artifacts | Out-Null
$env:ZIG_GLOBAL_CACHE_DIR=Join-Path $buildRoot 'zig-cache'
$env:ZIG_LOCAL_CACHE_DIR=Join-Path $buildRoot 'zig-local'
function GitChecked([string[]]$Arguments){ & git @Arguments; if($LASTEXITCODE -ne 0){throw 'Git command failed'} }
if(!(Test-Path -LiteralPath $checkout)){
    GitChecked @('clone','https://github.com/RSDKModding/Sonic-Mania-Decompilation',$checkout)
    GitChecked @('-C',$checkout,'checkout','9dc699428420d752af9767bdb13f585ee0881bc0')
    GitChecked @('-C',$checkout,'submodule','update','--init','--recursive')
    GitChecked @('-C',$checkout,'apply',(Join-Path $PSScriptRoot 'mania-desktop.patch'))
    $engine=Join-Path $checkout 'dependencies/RSDKv5'
    GitChecked @('-C',$engine,'apply',(Join-Path $PSScriptRoot 'engine-desktop.patch'))
    Get-ChildItem -LiteralPath $PSScriptRoot -Filter "Desktop*" -File | Where-Object { $_.Extension -in ".c", ".h", ".inc" } | Copy-Item -Destination "$checkout/SonicMania"
    Copy-Item "$PSScriptRoot/DesktopRenderDevice.cpp","$PSScriptRoot/DesktopRenderDevice.hpp" "$engine/RSDKv5/RSDK/Graphics"
    Copy-Item "$PSScriptRoot/DesktopAudioDevice.cpp","$PSScriptRoot/DesktopAudioDevice.hpp" "$engine/RSDKv5/RSDK/Audio"
}
$engine=Join-Path $checkout 'dependencies/RSDKv5'
$gameArgs=@('cc','-target','x86_64-windows-gnu','-shared','-O2','-s','-DSCREEN_XMAX=6400','-DSCREEN_YSIZE=1200','-DRETRO_REVISION=3','-DRETRO_USE_MOD_LOADER=1','-DRETRO_MOD_LOADER_VER=2','-DGAME_INCLUDE_EDITOR=0','-DMANIA_PREPLUS=0','-DMANIA_FIRST_RELEASE=0','-DGAME_VERSION=6',"-I$checkout/SonicMania","-I$checkout/SonicMania/Objects","$checkout/SonicMania/Game.c","$checkout/SonicMania/Objects/All.c","$checkout/SonicMania/Desktop.c",'-luser32','-lcomctl32','-lgdi32','-lshell32','-lwinmm','-lhid','-ldwmapi','-o',"$artifacts/Game.dll")
$gameArgs+=@(("-ffile-prefix-map="+$checkout+"=Source"),("-ffile-prefix-map="+$checkout.Replace('\','/')+"=Source"))
& $Zig @gameArgs
if($LASTEXITCODE -ne 0){throw 'Game build failed'}
& $Zig cc -target x86_64-windows-gnu -O2 -c "$engine/dependencies/all/miniz/miniz.c" -o "$buildRoot/miniz.obj"
if($LASTEXITCODE -ne 0){throw 'miniz build failed'}
$cmake=Get-Content "$engine/CMakeLists.txt" -Raw
$sources=([regex]::Match($cmake,'set\(RETRO_FILES\s+([\s\S]*?)\)').Groups[1].Value.Trim() -split '\s+') | Where-Object {$_ -notmatch 'Video.cpp$|miniz.c$'} | ForEach-Object {"$engine/$_"}
$engineArgs=@('c++','-target','x86_64-windows-gnu','-std=c++17','-O2','-s','-DSCREEN_XMAX=6400','-DSCREEN_YSIZE=1200','-DRSDK_USE_DESKTOP=1','-DRETRO_REVISION=3','-DRETRO_USE_MOD_LOADER=1','-DRETRO_MOD_LOADER_VER=2','-DRETRO_STANDALONE=1','-DRETRO_DISABLE_PLUS=1',"-I$engine/RSDKv5","-I$engine/dependencies/all","-I$engine/dependencies/all/tinyxml2","-I$engine/dependencies/all/iniparser")
$engineArgs+=@(("-ffile-prefix-map="+$checkout+"=Source"),("-ffile-prefix-map="+$checkout.Replace('\','/')+"=Source"))
$engineArgs+=$sources
$engineArgs+=@("$buildRoot/miniz.obj","$PSScriptRoot/desktop-dummy-media.cpp","$PSScriptRoot/desktop-video.cpp","$PSScriptRoot/desktop-editor-engine.cpp","$PSScriptRoot/desktop-background-engine.cpp","$PSScriptRoot/desktop-lifecycle-engine.cpp",'-Wl,--subsystem,windows','-luser32','-lgdi32','-lshell32','-lwinmm','-lcomctl32','-ladvapi32','-lcomdlg32','-lgdiplus','-lole32','-lmfuuid','-luuid','-lshlwapi','-lwininet','-o',"$artifacts/Windows Mania.exe")
& $Zig rc /I "$PSScriptRoot" /fo "$buildRoot/windows-zone-version.res" "$PSScriptRoot/windows-zone-version.rc"
if($LASTEXITCODE -ne 0){throw 'Version resource build failed'}
$engineArgs+="$buildRoot/windows-zone-version.res"
& $Zig @engineArgs
if($LASTEXITCODE -ne 0){throw 'Engine build failed'}
Write-Host "Built executable and DLL in $artifacts"

Copy-Item "$PSScriptRoot/WebView2Loader.dll" $artifacts -Force

# The updater uses the same pinned miniz source as the engine.
& $Zig c++ -target x86_64-windows-gnu -std=c++17 -O2 -s -municode '-Wl,--subsystem,windows' "-I$engine/dependencies/all/miniz" "$PSScriptRoot/windows-mania-updater.cpp" "$buildRoot/miniz.obj" -luser32 -lshell32 -lole32 -lwinhttp -lbcrypt -lcomctl32 -o "$artifacts/Windows Mania Updater.exe"
if($LASTEXITCODE -ne 0){throw 'Updater build failed'}
