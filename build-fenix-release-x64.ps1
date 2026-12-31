param(
    [string]$Configuration = "Release",
    [string]$VCToolsVersion = ""
)

$buildScript = Join-Path $PSScriptRoot "build-fenix-release-win32.ps1"
& $buildScript -Configuration $Configuration -Platform x64 -VCToolsVersion $VCToolsVersion
exit $LASTEXITCODE
