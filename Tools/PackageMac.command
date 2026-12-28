#!/bin/zsh
# Default to a clean Development build. Private Nera requires an explicit opt-in.
# Use a separate project so the home world, private packs and saves stay intact.
set -euo pipefail
cd "${0:A:h:h}"
repo="$PWD"
source_content="$repo/Saved/ReviewedNera/Content"
variant="${1:-clean}"
[[ $# -le 1 && ( "$variant" == clean || "$variant" == nera ) ]] || { echo 'Usage: Tools/PackageMac.command [clean|nera]'; exit 2; }
root="${UE_ROOT:-/Users/Shared/Epic Games/UE_5.9}"
export DEVELOPER_DIR="${DEVELOPER_DIR:-/Applications/Xcode.app/Contents/Developer}"
export UE_ROOT="$root"
uat="$root/Engine/Build/BatchFiles/RunUAT.sh"
[[ -x "$uat" ]] || { echo "Missing Unreal AutomationTool at $uat" >&2; exit 1; }
mkdir -p Saved/Packages
work=$(mktemp -d "$PWD/Saved/Packages/Bellwater.XXXXXX")
echo "Package workspace $work"
# Include staged changes for local review before a founder push.
tree=$(git write-tree)
echo "Building Git tree $tree"
git archive "$tree" -- Source Config Content Shardverse.uproject Bellwater.command \
  'Host Bellwater LAN.command' 'Join Bellwater.command' Tools/PlayMac.command Tools/StageNera.py | tar -xf - -C "$work"
cd "$work"
if [[ "$variant" == nera ]]; then
  python3 Tools/StageNera.py "$source_content" "$work"
fi
# Direct Finder launch must enter Bellwater with bounded startup pools,
# even when the graphics wrapper isn't involved.
SHARD_QUALITY=balanced
source Config/ShardGraphics.zsh
sed -i '' -e 's@/Script/Shardverse.HomeMode@/Script/Shardverse.BellMode@' \
 -e 's/^r.DynamicGlobalIlluminationMethod=.*/r.DynamicGlobalIlluminationMethod=0/' \
 -e 's/^r.ReflectionMethod=.*/r.ReflectionMethod=2/' Config/DefaultEngine.ini
cat >>Config/DefaultEngine.ini <<SETTINGS

[/Script/MacTargetPlatform.XcodeProjectSettings]
CodeSigningPrefix=com.darthwares
BundleIdentifier=com.darthwares.Shardverse.Bellwater

[TextureStreaming]
PoolSizeVRAMPercentage=0
[SystemSettings]
r.Streaming.PoolSize=$shard_textures
r.Nanite.Streaming.StreamingPoolSize=$shard_nanite
r.Shadow.Virtual.MaxPhysicalPages=$shard_pages
r.Nanite.MaxNodes=524288
r.Nanite.MaxCandidateClusters=4194304
r.Nanite.MaxVisibleClusters=1048576
rhi.Metal.ResourcePurgeInPool=1
SETTINGS
./Bellwater.command build
"$uat" BuildCookRun "-project=$PWD/Shardverse.uproject" -nop4 -unattended -platform=Mac \
 -clientconfig=Development -target=Shardverse -build -cook -map=/Engine/Maps/Entry \
 -stage -pak -package -skipbuildeditor -utf8output '-ubtargs=-MaxParallelActions=5 -NoUBA'
stage="$work/Play Bellwater"
mkdir "$stage"
cp -cR "$work/Saved/StagedBuilds/Mac/Shardverse.app" "$stage/"
cp "$work/Saved/StagedBuilds/Mac/NOTICES.txt" "$stage/"
[[ -x "$stage/Shardverse.app/Contents/MacOS/Shardverse" ]] || { echo 'No staged game executable' >&2; exit 1; }
mkdir -p "$stage/Config"
cp Config/ShardGraphics.zsh "$stage/Config/"
cp Tools/PlayMac.command "$stage/Bellwater.command"
cp 'Host Bellwater LAN.command' 'Join Bellwater.command' "$stage/"
if [[ "$variant" == nera ]]; then
  echo 'Verifying Nera in the cooked game before accepting the private package.'
  SHARD_QUALITY=balanced BELLWATER_APP="$stage/Shardverse.app" BELLWATER_REQUIRE_NERA=1 "$repo/Tests/SlopeSurvey.command" watch
fi
echo "Local Mac game $stage"
