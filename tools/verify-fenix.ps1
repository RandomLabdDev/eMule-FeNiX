[CmdletBinding()]
param(
    [switch]$Build,
    [ValidateSet('Debug','Release')]
    [string]$Configuration = 'Release',
    [ValidateSet('Win32','x64')]
    [string]$Platform = 'x64'
)

$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$source = Join-Path $root 'srchybrid'
$failures = [System.Collections.Generic.List[string]]::new()

function Read-Text([string]$RelativePath) {
    return [System.IO.File]::ReadAllText((Join-Path $root $RelativePath), [System.Text.Encoding]::Default)
}

function Require-Match([string]$RelativePath, [string]$Pattern, [string]$Description) {
    $text = Read-Text $RelativePath
    if ($text -notmatch $Pattern) {
        $failures.Add("$Description [$RelativePath]")
    }
}

function Forbid-Match([string]$RelativePath, [string]$Pattern, [string]$Description) {
    $text = Read-Text $RelativePath
    if ($text -match $Pattern) {
        $failures.Add("$Description [$RelativePath]")
    }
}

Require-Match 'zlib\zlib.h' '#define\s+ZLIB_VERSION\s+"1\.3\.2"' 'zlib no está en 1.3.2'
Require-Match 'libpng\png.h' '#define\s+PNG_LIBPNG_VER_STRING\s+"1\.6\.58"' 'libpng no está en 1.6.58'
Require-Match 'cryptopp\config_ver.h' '#define\s+CRYPTOPP_VERSION\s+890' 'Crypto++ no está en 8.9.0'
Require-Match 'miniupnpc\miniupnpcstrings.h' 'MINIUPNPC_VERSION_STRING\s+"2\.3\.3"' 'miniUPnPc no está en 2.3.3'
Require-Match 'mbedtls\include\mbedtls\build_info.h' 'MBEDTLS_VERSION_STRING\s+"3\.6\.6"' 'Mbed TLS no está en 3.6.6'

Require-Match 'srchybrid\resource.h' 'IDS_SEARCH_CLOSE_ALL_WARNING\s+3095' 'Falta el identificador de advertencia de cerrar búsquedas'
Require-Match 'srchybrid\emule.rc' 'IDS_SEARCH_CLOSE_ALL_WARNING' 'Falta el recurso inglés de cerrar búsquedas'
Require-Match 'srchybrid\lang\es_ES_T.rc' 'IDS_SEARCH_CLOSE_ALL_WARNING' 'Falta el recurso español de cerrar búsquedas'
Forbid-Match 'srchybrid\SearchResultsWnd.cpp' 'LANG_SPANISH|Se van a cerrar todas' 'La advertencia de búsqueda vuelve a estar codificada en el código'

Require-Match 'srchybrid\Preferences.cpp' 'pbkdf2-sha256' 'La contraseña web no usa PBKDF2-SHA256'
Require-Match 'srchybrid\Preferences.cpp' 'WEB_PASSWORD_ITERATIONS\s*=\s*210000' 'El coste PBKDF2 esperado no está configurado'
Require-Match 'srchybrid\Preferences.cpp' 'GetBool\(_T\("UseHTTPS"\),\s*true\)' 'HTTPS no está activado por defecto'
Forbid-Match 'srchybrid\WebServer.cpp' 'MD5Sum\(_ParseURL\(Data\.sURL,\s*_T\("p"\)\)\)' 'El login web todavía compara contraseñas con MD5'

Require-Match 'srchybrid\PreferencesDlg.cpp' 'ON_MESSAGE\(WM_THEMECHANGED' 'Preferencias no reacciona al cambio de tema'
Require-Match 'srchybrid\PreferencesDlg.cpp' 'QueueRelayout\(' 'Preferencias no agrupa peticiones de relayout'
Forbid-Match 'srchybrid\PreferencesDlg.cpp' 'PREFERENCES_THEME_RELAYOUT_TIMER' 'Preferencias todavía depende del temporizador de relayout'
Forbid-Match 'srchybrid\PreferencesDlg.h' 'm_iThemeRelayoutPasses' 'Persisten los pases temporizados de relayout'

Require-Match 'srchybrid\res\emulex64.manifest' '<dpiAware[^>]*>true</dpiAware>' 'El manifiesto x64 no declara DPI awareness'
Require-Match 'srchybrid\res\emuleWin32.manifest' '<dpiAware[^>]*>true</dpiAware>' 'El manifiesto Win32 no declara DPI awareness'
Forbid-Match 'srchybrid\emule.vcxproj' '<EnableDpiAwareness>false</EnableDpiAwareness>' 'Alguna configuración desactiva DPI awareness'
Require-Match 'srchybrid\emule.vcxproj' '<IntDir>\$\(Platform\)\\obj\\\$\(Configuration\)\\</IntDir>' 'Los objetos de eMule no están separados de la salida portable'

Forbid-Match 'CxImage\ximapng.cpp' '(png_ptr|info_ptr)->' 'CxImage vuelve a depender de estructuras privadas de libpng'
Forbid-Match 'CxImage\ximapng.h' 'png_ptr->' 'El manejador de errores PNG usa estructuras privadas'
Require-Match 'CxImage\ximapng.cpp' 'png_get_IHDR' 'CxImage no usa la API pública de metadatos PNG'
Require-Match 'id3lib\src\tag_file.cpp' 'SetFilePointerEx' 'id3lib no trunca archivos de forma segura en 64 bits'

foreach ($guid in @(
    '8FEC2660-7F95-4C2E-8747-36176E1FCF82',
    '119FB498-E3AC-49A5-A310-20E8B466B413',
    '3E1649FA-0B0F-460D-9AE4-7B702737B13D',
    'CC763AB0-5EBF-4A3F-884D-F5E2D12E12F3',
    'A5743026-DE7A-4C3D-86EA-46D6B6847F14',
    '5C2D7860-D1EE-4D75-B42B-EE548AD6E9F9'
)) {
    Require-Match 'srchybrid\emule.sln' ([regex]::Escape($guid)) "La solución no referencia el GUID real $guid"
}

foreach ($file in @('DownloadListCtrl.cpp','SharedDirsTreeCtrl.cpp','SharedFilesCtrl.cpp')) {
    Forbid-Match ("srchybrid\" + $file) '\(UINT\)\s*\(UINT_PTR\)\s*[^;]*(GetSubMenu|m_hMenu)' "Conversión insegura de HMENU detectada"
}

if ($failures.Count -gt 0) {
    $failures | ForEach-Object { Write-Error $_ -ErrorAction Continue }
    throw "Fallaron $($failures.Count) comprobaciones de Fenix."
}

Write-Host 'Comprobaciones estáticas de Fenix: OK' -ForegroundColor Green

if ($Build) {
    $msbuild = Get-Command msbuild.exe -ErrorAction SilentlyContinue
    if (-not $msbuild) {
        $known = 'C:\Program Files\Microsoft Visual Studio\18\Community\MSBuild\Current\Bin\MSBuild.exe'
        if (Test-Path -LiteralPath $known) {
            $msbuild = [PSCustomObject]@{ Source = $known }
        }
    }
    if (-not $msbuild) {
        throw 'No se encontró MSBuild. Abra una consola de desarrollador o instale Visual Studio Build Tools.'
    }
    & $msbuild.Source (Join-Path $source 'emule.sln') /m /t:Build "/p:Configuration=$Configuration" "/p:Platform=$Platform" /v:minimal
    if ($LASTEXITCODE -ne 0) {
        throw "La compilación terminó con código $LASTEXITCODE."
    }
    $exe = Join-Path $source "$Platform\$Configuration\emule.exe"
    if (-not (Test-Path -LiteralPath $exe)) {
        throw "No se generó $exe"
    }
    Write-Host "Compilación verificada: $exe" -ForegroundColor Green
}
