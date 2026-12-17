$ErrorActionPreference='Stop'
. "$PSScriptRoot/compiler.ps1"
Push-Location "$PSScriptRoot/.."
try {
    Build-GrassUtility 'Tests/model.cpp' 'model'
    & ./build/model.exe
    if ($LASTEXITCODE) {throw 'Portable test failed.'}
} finally { Pop-Location }
