# Emule-Fenix 0.70a

Mod de eMule para Windows de 64 bits, **basado en eMule 0.70b community** (10 de agosto de 2024), con funciones adaptadas de ScarAngel, Xtreme, MorphXT, Sivka, EastShare y emulEspaña.

**[Descargar la última versión](https://github.com/RandomLabdDev/eMule-FeNiX/releases/latest)** · [Lista completa de cambios](CAMBIOS.md)

![Ventana principal en modo oscuro](capturas/principal-oscuro-grande.png)

## Instalar

1. Descarga `Emule-Fenix-0.70a-x64.zip` y extrae la carpeta entera, por ejemplo en Documentos. No la pongas en «Archivos de programa».
2. Abre `emule.exe` y sigue el asistente.

No necesita instalación. En el primer arranque crea sus carpetas de configuración y descargas junto al programa. El ejecutable no lleva firma digital, así que Windows puede mostrar un aviso la primera vez.

Los mismos archivos están en [`binarios/x64`](binarios/x64), con sus huellas en `SHA256SUMS.txt`.

## Lo más importante

- Modo claro y oscuro, con textos normales o grandes para pantallas de alta resolución.
- Una página de Preferencias para cada mod, con sus funciones activables por separado.
- Sin bloqueos largos al añadir, descargar o cancelar archivos muy grandes.
- Gestión de subida y cola: créditos Xtreme, NAFC, PowerShare, HideOS, SUQWT y PayBackFirst.
- Gestión de fuentes: limpieza automática, SourceSaver, A4AF, QuickStart y modo *endgame*.
- Anti-leecher, filtro IP que se actualiza solo y panel web con HTTPS.
- Bibliotecas actualizadas.

El detalle, por apartados, está en [CAMBIOS.md](CAMBIOS.md).

## Idiomas

Español, inglés, francés, alemán, italiano, portugués (Portugal y Brasil), catalán, gallego y euskera. Se cambian en **Preferencias > General**.

## Capturas

El aspecto se cambia en **Preferencias > Emule-Fenix**.

### Claro y oscuro, con letra pequeña y grande

| | Letra pequeña | Letra grande |
|---|---|---|
| **Claro** | ![](capturas/principal-claro-pequena.png) | ![](capturas/principal-claro-grande.png) |
| **Oscuro** | ![](capturas/principal-oscuro-pequena.png) | ![](capturas/principal-oscuro-grande.png) |

### Menús

| Claro | Oscuro |
|---|---|
| ![](capturas/menu-descargas-claro.png) | ![](capturas/menu-descargas-oscuro.png) |
| ![](capturas/menu-fuentes-claro.png) | ![](capturas/menu-fuentes-oscuro.png) |
| ![](capturas/menu-herramientas-claro.png) | ![](capturas/menu-herramientas-oscuro.png) |

### Preferencias

| | Letra pequeña | Letra grande |
|---|---|---|
| **Claro** | ![](capturas/preferencias-claro-pequena.png) | ![](capturas/preferencias-claro-grande.png) |
| **Oscuro** | ![](capturas/preferencias-oscuro-pequena.png) | ![](capturas/preferencias-oscuro-grande.png) |

| Xtreme | MorphXT |
|---|---|
| ![](capturas/mod-xtreme.png) | ![](capturas/mod-morphxt.png) |
| **ScarAngel** | **Sivka** |
| ![](capturas/mod-scarangel.png) | ![](capturas/mod-sivka.png) |

### Otras ventanas

| Buscar | Compartidos |
|---|---|
| ![](capturas/buscar-oscuro.png) | ![](capturas/compartidos-claro.png) |
| **Estadísticas** | **Kad** |
| ![](capturas/estadisticas-oscuro.png) | ![](capturas/kad-claro.png) |

## Compilar

Hace falta Visual Studio con «Desarrollo para el escritorio con C++», MFC, ATL y el SDK de Windows 10/11.

```powershell
powershell -ExecutionPolicy Bypass -File .\build-fenix-release-x64.ps1
```

El resultado queda en `srchybrid\x64\Release`. Los idiomas se compilan con los proyectos de `srchybrid\lang` (configuración `Dynamic`, `x64`). Las versiones y orígenes de las bibliotecas incluidas están en [DEPENDENCIES.md](DEPENDENCIES.md).

## Licencia

GPL v2 o posterior, como eMule: ver [license.txt](license.txt) y [readme.txt](readme.txt). Cada biblioteca incluida conserva su propia licencia en su carpeta. Este mod no es una versión oficial del proyecto eMule.
