# Run test_engine.ps1 first. This uses a standalone game in a private offscreen process.
[CmdletBinding()]
param([string]$EngineRoot=$env:UE_59_ROOT)
$ErrorActionPreference='Stop'
$Root=& "$PSScriptRoot/engine.ps1" -Root $EngineRoot
$Project=(Resolve-Path -LiteralPath "$PSScriptRoot/..").Path
$Id=[guid]::NewGuid().ToString('N')
$Folder="$Project/Saved/Screenshots/GrassLab/$Id"
New-Item -ItemType Directory -Path $Folder | Out-Null
$Backend=@('-d3d12','-sm6','-rhivalidation')
$Overrides='-ini:Engine:[DevOptions.Shaders]:bAllowAsynchronousShaderCompiling=False'
& "$Root/Engine/Binaries/Win64/UnrealEditor-Cmd.exe" "$Project/GrassLab.uproject" -game -RenderOffscreen -windowed `
    -ForceRes -ResX=1920 -ResY=1080 -NoTextureStreaming -unattended -nosplash -nosound -NoP4 -NoCrashDialog `
    -NoLiveCoding -seconds=300 "-GrassCapture=$Id" $Overrides `
    @Backend "-AbsLog=$Folder/game.log" *> "$Folder/console.log"
if ($LASTEXITCODE) { throw 'Unreal capture failed. Inspect Saved/Screenshots/GrassLab locally.' }
& python "$PSScriptRoot/check_capture.py" $Folder
if ($LASTEXITCODE) { throw 'Visual regression test failed.' }
"Local captures and private logs in Saved/Screenshots/GrassLab/$Id"
