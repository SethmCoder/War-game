#!/bin/bash
# Run on a build Mac with Unreal Engine 5.5 and Xcode. No downloads or installs.
set -euo pipefail
cd "$(dirname "$0")"
ue="${UE_ROOT:-/Users/Shared/Epic Games/UE_5.5}"
project="$PWD/LostExpedition.uproject"
editor="$ue/Engine/Binaries/Mac/UnrealEditor.app/Contents/MacOS/UnrealEditor"
scripts="$ue/Engine/Build/BatchFiles"
missing=0
for path in "$scripts/Mac/Build.sh" "$scripts/RunUAT.sh" "$editor" "$project"; do
    if [[ ! -f "$path" ]]; then printf 'Missing %s\n' "$path" >&2; missing=1; fi
done
if ! xcodebuild -version >/dev/null 2>&1; then
    echo 'Full Xcode must be installed and selected on the build Mac.' >&2
    missing=1
fi
if ((missing)); then echo 'Build stopped before making changes. Set UE_ROOT for a custom 5.5 installation.' >&2; exit 1; fi
if [[ "${1:-}" == "--check" ]]; then exit 0; fi
python3 Art/asset_pipeline.py
mkdir -p "$PWD/Saved"
export EXPEDITION_IMPORT_RECEIPT="$PWD/Saved/Import-$(uuidgen).ok"
bash "$scripts/Mac/Build.sh" LostExpeditionEditor Mac Development -Project="$project" -WaitMutex
"$editor" "$project" "-ExecutePythonScript=$PWD/Art/import_expedition.py" -unattended -nosplash -nosound
if [[ ! -s "$EXPEDITION_IMPORT_RECEIPT" ]]; then
    echo "Import validation failed. Review the editor log before cooking." >&2
    exit 1
fi
out="$PWD/Builds/Mac-$(date +%Y%m%d-%H%M%S)"
bash "$scripts/RunUAT.sh" BuildCookRun -project="$project" -platform=Mac -clientconfig=Development \
    -noP4 -build -cook -map=/Engine/Maps/Entry -stage -pak -archive -archivedirectory="$out" -unattended
app="$(find "$out" -name 'LostExpedition*.app' -type d -print -quit)"
if [[ -z "$app" ]]; then echo 'No packaged LostExpedition app found.' >&2; exit 1; fi
printf 'Keep the whole archived Mac folder together. Launch %s\n' "$app"
