#!/bin/bash
# Mac, Unreal Engine 5.8. UE_ROOT points to the directory containing Engine/.
set -euo pipefail

project_dir="$(cd "$(dirname "$0")/.." && pwd -P)"
project="$project_dir/SkyRift.uproject"
action="${1:-play}"
if [[ $# -gt 0 ]]; then shift; fi

usage() {
    cat <<'HELP'
Tools/unreal.sh [play|build|run|editor|bake|package|check] [additional arguments]
  play      Build SkyRiftEditor and start the standalone UE game (default).
  build     Build SkyRiftEditor without launching UE. Extra arguments go to UBT.
  run       Start the standalone UE game using the existing editor build.
  editor    Build SkyRiftEditor and open the project in Unreal Editor.
  bake      Generate /Game/Rift assets and map through Unreal Python.
  package   Build and stage the native Mac game without an extra archive copy.
  check     Inspect prerequisites without running the build or the editor.
UE_ROOT may point to a custom Unreal Engine 5.8 directory containing Engine/.
Examples
  Tools/unreal.sh play -windowed -ResX=1600 -ResY=900
  Tools/unreal.sh build -MaxParallelActions=4
HELP
}
case "$action" in
    play|build|run|editor|bake|package|check) ;;
    -h|--help|help) usage; exit 0 ;;
    *) usage >&2; exit 2 ;;
esac

if [[ -z "${UE_ROOT:-}" ]]; then
    UE_ROOT="$HOME/UnrealEngine-5.8"
    for candidate in "/Users/Shared/Epic Games/UE_5.8" "$UE_ROOT"; do
        if [[ -x "$candidate/Engine/Binaries/Mac/UnrealEditor.app/Contents/MacOS/UnrealEditor" ]]; then
            UE_ROOT="$candidate"
            break
        fi
    done
fi
engine="$UE_ROOT/Engine"
build="$engine/Build/BatchFiles/Mac/Build.sh"
uat="$engine/Build/BatchFiles/RunUAT.sh"
editor="$engine/Binaries/Mac/UnrealEditor.app/Contents/MacOS/UnrealEditor"

require_file() {
    if [[ ! -s "$1" ]]; then
        printf 'Missing or empty file: %s\n' "$1" >&2
        return 1
    fi
}
require_editor() {
    if [[ ! -x "$editor" ]]; then
        printf 'Unreal Editor executable missing: %s\n' "$editor" >&2
        return 1
    fi
}

check_project() {
    local failed=0 item
    for item in "$project" "$build" "$engine/Build/Build.version" \
        "$project_dir/Source/SkyRift/Private/RiftWorld.cpp" \
        "$project_dir/Source/SkyRift/Private/SkyRiftMode.cpp"; do
        require_file "$item" || failed=1
    done
    if ! grep -Eq '"MajorVersion"[[:space:]]*:[[:space:]]*5[[:space:]]*,' "$engine/Build/Build.version" ||
       ! grep -Eq '"MinorVersion"[[:space:]]*:[[:space:]]*8[[:space:]]*,' "$engine/Build/Build.version"; then
        echo 'Set UE_ROOT to an Unreal Engine 5.8 installation.' >&2
        failed=1
    fi
    if [[ "$action" != build ]]; then
        if ! require_file "$engine/Content/Maps/Entry.umap"; then
            echo 'Engine content is incomplete. Check your UE installation or source dependencies.' >&2
            failed=1
        fi
        for item in sky.jpg planet.jpg; do
            require_file "$project_dir/Content/SkyData/$item" || failed=1
        done
        if [[ "$action" == package || "$action" == run || "$action" == play ]]; then
            require_file "$project_dir/Content/Rift/JadeCourt.umap" || failed=1
        fi
    fi
    if [[ "$action" == package || "$action" == check ]]; then
        require_file "$uat" || failed=1
    fi
    if [[ "$action" == run || "$action" == check ]]; then
        require_editor || failed=1
    fi
    return "$failed"
}

build_editor() {
    set -- SkyRiftEditor Mac Development "-Project=$project" -WaitMutex -NoHotReloadFromIDE "$@"
    if [[ ! -f "$engine/Build/InstalledBuild.txt" ]]; then
        set -- "$@" -buildubt -buildscw
    fi
    /bin/bash "$build" "$@"
    require_editor
}

printf 'SkyRift project: %s\nEngine: %s\n' "$project" "$engine"
check_project
case "$action" in
    check) echo 'Required files present. No build or launch attempted.' ;;
    build) build_editor "$@" ;;
    play|run)
        if [[ "$action" == play ]]; then build_editor; fi
        exec "$editor" "$project" -game -nosplash "$@"
        ;;
    editor)
        build_editor -MaxParallelActions=3
        exec "$editor" "$project" "$@"
        ;;
    bake)
        require_editor
        log="$project_dir/Saved/Logs/RiftBake.log"
        mkdir -p "$(dirname "$log")"
        "$editor" "$project" -run=pythonscript -unattended -NoSound -nosplash -nullrhi -NoSourceControl \
            -NoLiveCoding "-abslog=$log" "-script=$project_dir/Tools/ue_bake.py" "$@"
        grep -q 'RIFT_BAKE_COMPLETE' "$log" && ! grep -q 'RIFT_BAKE_FAILED' "$log" || { tail -65 "$log"; exit 1; }
        ;;
    package)
        exec /bin/bash "$uat" BuildCookRun "-project=$project" -platform=Mac \
            -clientconfig=Development -build -cook -stage -pak -package -NoCodeSign \
            -unattended -nop4 -utf8output "-UbtArgs=-MaxParallelActions=3" "$@"
        ;;
esac
