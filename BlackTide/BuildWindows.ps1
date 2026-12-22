# Run from Windows PowerShell. Defaults to read-only preflight.
param(
    [ValidateSet('Check','Build','Import','Development','Shipping')]
    [string]$Stage = 'Check',
    [string]$Engine = $env:UE_ROOT
)
$ErrorActionPreference = 'Stop'
if (!$Engine) { $Engine = "$env:ProgramFiles\Epic Games\UE_5.5" }
$Project = "$PSScriptRoot\LostExpedition.uproject"
$Batch = "$Engine\Engine\Build\BatchFiles"
$Editor = "$Engine\Engine\Binaries\Win64\UnrealEditor-Cmd.exe"
$Importer = "$PSScriptRoot\Art\import_expedition.py"
$Version = "$Engine\Engine\Build\Build.version"
$VS = "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe"
foreach ($File in @($Project,$Importer,$Editor,$Version,$VS,"$Batch\Build.bat","$Batch\RunUAT.bat")) {
    if (!(Test-Path -LiteralPath $File -PathType Leaf)) { throw "Missing $File" }
}
$Info = Get-Content -Raw $Version | ConvertFrom-Json
if ($Info.MajorVersion -ne 5 -or $Info.MinorVersion -ne 5) { throw 'Select UE 5.5 with -Engine' }
if (!(& $VS -products '*' -version '[17,18)' -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath)) {
    throw 'Install Visual Studio 2022 C++ x64 build tools'
}
$Kits = (Get-ItemProperty 'HKLM:\SOFTWARE\Microsoft\Windows Kits\Installed Roots').KitsRoot10
if (!(Get-ChildItem "$Kits\Include\*\um\Windows.h")) { throw 'Windows SDK headers missing' }
Write-Output 'UE files, VS C++ and SDK headers located. UnrealBuildTool will check tool versions at build time.'
if ($Stage -eq 'Check') { return }
& "$Batch\Build.bat" LostExpeditionEditor Win64 Development "-Project=$Project" -WaitMutex
if ($LASTEXITCODE -ne 0) { throw 'Editor compilation failed' }
if ($Stage -eq 'Build') { return }
$Id = [guid]::NewGuid().ToString('N')
$Previous = $env:EXPEDITION_IMPORT_RECEIPT
try {
    New-Item -ItemType Directory -Force "$PSScriptRoot\Saved" | Out-Null
    $env:EXPEDITION_IMPORT_RECEIPT = "$PSScriptRoot\Saved\Import-$Id.ok"
    & $Editor $Project "-ExecutePythonScript=$Importer" -unattended -nosplash -nosound
    if ($LASTEXITCODE -ne 0 -or !(Test-Path $env:EXPEDITION_IMPORT_RECEIPT) -or
        (Get-Content -Raw $env:EXPEDITION_IMPORT_RECEIPT) -ne 'verified') { throw 'Import failed. Check Saved\Logs' }
} finally { $env:EXPEDITION_IMPORT_RECEIPT = $Previous }
if ($Stage -eq 'Import') { return }
$Out = "$PSScriptRoot\Builds\$Stage-$Id"
& "$Batch\RunUAT.bat" BuildCookRun "-project=$Project" -platform=Win64 "-clientconfig=$Stage" -noP4 -build -cook -map=/Engine/Maps/Entry -stage -pak -archive "-archivedirectory=$Out" -prereqs -unattended
if ($LASTEXITCODE -ne 0) { throw 'Packaging failed' }
$Game = Get-ChildItem $Out -Recurse -File -Filter LostExpedition.exe
if (!$Game) { throw 'Windows executable missing' }
$Game.FullName
