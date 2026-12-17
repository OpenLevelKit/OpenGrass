# OpenImpostor headers are an optional build-time dependency for artists rebaking the atlas.
param([string]$OpenImpostor="$PSScriptRoot/../../OpenImpostor")
$ErrorActionPreference='Stop'
. "$PSScriptRoot/compiler.ps1"
$headers=(Get-Item -LiteralPath "$OpenImpostor/Plugins/OpenImpostor/Source/OpenImpostor/Public").FullName
Push-Location "$PSScriptRoot/.."
try {
    Build-GrassUtility 'Tools/bake.cpp' 'bake' $headers
    & ./build/bake.exe build/Meadow.bgra
    if ($LASTEXITCODE) {throw 'Atlas generation failed.'}
} finally { Pop-Location }
