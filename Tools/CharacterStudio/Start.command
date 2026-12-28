#!/bin/zsh
set -eu
cd "${0:A:h}"
root="${UE_ROOT:-/Users/Shared/Epic Games/UE_5.9}"
editor="$root/Engine/Binaries/Mac/UnrealEditor.app/Contents/MacOS/UnrealEditor"
data="$root/Engine/Plugins/MetaHuman/MetaHumanCharacter/Content/Optional"
if [[ ! -x "$editor" || ! -d "$data/BodyTextures" || ! -d "$data/TextureSynthesis" ]]; then
 echo "Install UE 5.9 and MetaHuman Creator Core Data in Epic Games Launcher under Library > UE 5.9 > Options. Restart Unreal after installation."
 exit 1
fi
export DEVELOPER_DIR=${DEVELOPER_DIR:-/Applications/Xcode.app/Contents/Developer}
exec "$editor" "$PWD/CharacterStudio.uproject" "-ExecCmds=py \"$PWD/BeginNera.py\"" -NoLiveCoding
