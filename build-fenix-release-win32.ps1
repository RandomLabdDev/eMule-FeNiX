param(
    [string]$Configuration = "Release",
    [string]$Platform = "Win32",
    [string]$VCToolsVersion = ""
)

$ErrorActionPreference = "Stop"

$root = Split-Path -Parent $MyInvocation.MyCommand.Path
$solution = Join-Path $root "srchybrid\emule.sln"
$spanishLangProject = Join-Path $root "srchybrid\lang\es_ES_T.vcxproj"
$vswhereCandidates = @(
    "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe",
    "${env:ProgramFiles}\Microsoft Visual Studio\Installer\vswhere.exe"
)

$msbuild = Get-Command msbuild.exe -ErrorAction SilentlyContinue
if (-not $msbuild) {
    foreach ($candidate in $vswhereCandidates) {
        if (Test-Path -LiteralPath $candidate) {
            $path = & $candidate -all -products * -find "MSBuild\**\Bin\MSBuild.exe" | Select-Object -First 1
            if ($path) {
                $msbuild = [PSCustomObject]@{ Source = $path }
                break
            }
        }
    }
}

if (-not $msbuild) {
    $knownMsBuild = "${env:ProgramFiles}\Microsoft Visual Studio\18\Community\MSBuild\Current\Bin\MSBuild.exe"
    if (Test-Path -LiteralPath $knownMsBuild) {
        $msbuild = [PSCustomObject]@{ Source = $knownMsBuild }
    }
}

if (-not $msbuild) {
    throw "No se encontro MSBuild.exe. Instala Visual Studio/Build Tools con Desktop development with C++, MFC y ATL."
}

$vsInstallPath = $null
foreach ($candidate in $vswhereCandidates) {
    if (Test-Path -LiteralPath $candidate) {
        $path = & $candidate -all -products * -property installationPath | Select-Object -First 1
        if ($path) {
            $vsInstallPath = $path
            break
        }
    }
}

if (-not $vsInstallPath) {
    $knownVs = "${env:ProgramFiles}\Microsoft Visual Studio\18\Community"
    if (Test-Path -LiteralPath $knownVs) {
        $vsInstallPath = $knownVs
    }
}

if ($vsInstallPath) {
    $toolsRoot = Join-Path $vsInstallPath "VC\Tools\MSVC"
    $mfcLibPlatform = if ($Platform -eq "Win32") { "x86" } else { $Platform }
    if (-not $VCToolsVersion) {
        $toolset = Get-ChildItem -LiteralPath $toolsRoot -Directory -ErrorAction SilentlyContinue |
            Where-Object {
                (Test-Path -LiteralPath (Join-Path $_.FullName "include\vcruntime.h")) -and
                (Test-Path -LiteralPath (Join-Path $_.FullName "atlmfc\include\afxwin.h")) -and
                (Test-Path -LiteralPath (Join-Path $_.FullName "atlmfc\include\atlbase.h")) -and
                (Test-Path -LiteralPath (Join-Path $_.FullName "atlmfc\lib\$mfcLibPlatform\uafxcw.lib"))
            } |
            Sort-Object Name -Descending |
            Select-Object -First 1

        if ($toolset) {
            $VCToolsVersion = $toolset.Name
        }
    }

    if ($VCToolsVersion) {
        $selectedTools = Join-Path $toolsRoot $VCToolsVersion
        $hasMfcAtl = (Test-Path -LiteralPath (Join-Path $selectedTools "include\vcruntime.h")) -and
            (Test-Path -LiteralPath (Join-Path $selectedTools "atlmfc\include\afxwin.h")) -and
            (Test-Path -LiteralPath (Join-Path $selectedTools "atlmfc\include\atlbase.h")) -and
            (Test-Path -LiteralPath (Join-Path $selectedTools "atlmfc\lib\$mfcLibPlatform\uafxcw.lib"))

        if (-not $hasMfcAtl) {
            throw "La version MSVC $VCToolsVersion no tiene MFC/ATL completo para $Platform. En Visual Studio Installer instala 'MFC de C++ para x64/x86' y 'ATL de C++ para x64/x86'. Los componentes ARM64 no sirven para compilar Win32."
        }
    }
}

if (-not $VCToolsVersion) {
    throw "Falta MFC/ATL para $Platform en Visual Studio. Abre Visual Studio Installer > Modificar > Componentes individuales e instala 'MFC de C++ para x64/x86' y 'ATL de C++ para x64/x86'. Los componentes ARM64 no sirven para compilar Win32."
}

# PowerShell can inherit both Path and PATH. MSBuild's C++ task treats
# that as a duplicate environment key when it starts CL.exe.
$processPath = [Environment]::GetEnvironmentVariable("Path", "Process")
if ($processPath) {
    [Environment]::SetEnvironmentVariable("PATH", $null, "Process")
    [Environment]::SetEnvironmentVariable("Path", $processPath, "Process")
}

Write-Host "Usando MSVC $VCToolsVersion"

& $msbuild.Source $solution /m /p:Configuration=$Configuration /p:Platform=$Platform /p:VCToolsVersion=$VCToolsVersion

if ($LASTEXITCODE -ne 0) {
    throw "La compilacion fallo con codigo $LASTEXITCODE."
}

$outputDir = Join-Path $root "srchybrid\$Platform\$Configuration"

if (Test-Path -LiteralPath $spanishLangProject) {
    & $msbuild.Source $spanishLangProject /m /p:Configuration=Dynamic /p:Platform=$Platform /p:VCToolsVersion=$VCToolsVersion /p:PlatformToolset=v145
    if ($LASTEXITCODE -ne 0) {
        throw "La compilacion del idioma espanol fallo con codigo $LASTEXITCODE."
    }

    $langOutputCandidates = @(
        (Join-Path $root "srchybrid\lang\$Platform\Dynamic\es_ES_T.dll"),
        (Join-Path $root "srchybrid\$Platform\lang\es_ES_T.dll")
    )
    $langSource = $langOutputCandidates | Where-Object { Test-Path -LiteralPath $_ } | Select-Object -First 1
    if ($langSource) {
        $releaseLangDir = Join-Path $outputDir "lang"
        New-Item -ItemType Directory -Path $releaseLangDir -Force | Out-Null
        Copy-Item -LiteralPath $langSource -Destination (Join-Path $releaseLangDir "es_ES_T.dll") -Force
        Write-Host "Copiado idioma espanol: es_ES_T.dll"
    } else {
        Write-Host "No se encontro es_ES_T.dll tras compilar el idioma espanol."
    }
}

$setupDir = Join-Path $root "setup"
$templateNames = @("eMule.tmpl", "eMule Light.tmpl")

foreach ($templateName in $templateNames) {
    $templateSource = Join-Path $setupDir $templateName
    if (Test-Path -LiteralPath $templateSource) {
        Copy-Item -LiteralPath $templateSource -Destination (Join-Path $outputDir $templateName) -Force
        Write-Host "Copiada plantilla web: $templateName"
    }
}

$dlpRulesSource = Join-Path $setupDir "fenix_dlp_rules.txt"
if (Test-Path -LiteralPath $dlpRulesSource) {
    Copy-Item -LiteralPath $dlpRulesSource -Destination (Join-Path $outputDir "fenix_dlp_rules.txt") -Force
    Write-Host "Copiadas reglas DLP Fenix: fenix_dlp_rules.txt"
}

$exe = Join-Path $outputDir "emule.exe"
if (Test-Path -LiteralPath $exe) {
    Write-Host "Compilado: $exe"
} else {
    Write-Host "MSBuild termino, pero no se encontro el ejecutable esperado: $exe"
}
