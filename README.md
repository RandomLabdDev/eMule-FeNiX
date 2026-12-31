# Emule-Fenix 0.70a

Mod de eMule para Windows (x64), basado en eMule 0.70 community, con funciones adaptadas de MorphXT, ScarAngel, Xtreme, Sivka y EastShare/emulEspaña.

## Descargar y usar

El programa compilado está en [`binarios/x64`](binarios/x64). Copia esa carpeta entera donde quieras y abre `emule.exe`. En el primer arranque eMule crea sus propias carpetas de configuración y descargas; aquí no se incluye ninguna.

| Archivo | Para qué sirve |
|---|---|
| `emule.exe` | El programa |
| `lang\es_ES_T.dll` | Idioma español |
| `eMule.tmpl`, `eMule Light.tmpl` | Plantillas del panel web |
| `fenix_dlp_rules.txt` | Reglas del filtro anti-leech |
| `SHA256SUMS.txt` | Huellas para comprobar los archivos |

Las opciones del mod están en **Preferencias > Extended > Emule-Fenix**.

## Compilar

Hace falta Visual Studio con «Desarrollo para el escritorio con C++», MFC, ATL y el SDK de Windows 10/11.

```powershell
powershell -ExecutionPolicy Bypass -File .\build-fenix-release-x64.ps1
```

El resultado queda en `srchybrid\x64\Release`. Las bibliotecas necesarias están incluidas; sus versiones y orígenes están en [DEPENDENCIES.md](DEPENDENCIES.md).

## Licencia

GPL v2 o posterior, como eMule: ver [license.txt](license.txt) y [readme.txt](readme.txt). Cada biblioteca incluida conserva su propia licencia en su carpeta. Este mod no es una versión oficial del proyecto eMule.
