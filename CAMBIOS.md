# Cambios de Emule-Fenix 0.70a

## Versión base

**eMule 0.70b community**, del 10 de agosto de 2024. Encima se han añadido:

- Funciones adaptadas de **ScarAngel 4.2**, **Xtreme 8.1**, **MorphXT 12.6**, **Sivka 19b1**, **EastShare** y **emulEspaña**.
- Algunas correcciones de seguridad, red y descargas de **eMule 0.72a community**. No es una versión 0.72a.

«0.70a» es el número propio de Emule-Fenix, no el de la versión de eMule en que se basa.

Casi todas las funciones se activan o desactivan en **Preferencias**, donde cada mod tiene su página.

## Idiomas

Español, inglés, francés, alemán, italiano, portugués (Portugal y Brasil), catalán, gallego y euskera. Las opciones, los menús y los avisos del mod también están traducidos. Los mensajes técnicos del registro detallado siguen en español o inglés.

## Aspecto

- Modo oscuro y modo claro en toda la interfaz, incluidos menús, listas y Preferencias.
- «Textos y filas grandes» para pantallas de alta resolución.
- Iconos nuevos, barra principal con iconos grandes o pequeños y barra lateral de descargas que se adapta a la escala de la pantalla.
- Estilo visual MorphXT opcional: colores, texto seminegrita y pestañas compactas.
- Panel de parámetros de búsqueda ampliable.

## Subida y cola

- **Créditos Xtreme** y clases de cola de subida.
- **NAFC**: ajusta la subida según el tráfico real del adaptador de red, cuando hay un límite de subida.
- **PowerShare** y opciones avanzadas por archivo, también en descargas sin terminar.
- **HideOS**: oculta las partes ya muy repartidas, solo si otro cliente las tiene.
- **STN** (compartir solo lo necesario) y **PayBackFirst** (devolver primero a quien más ha dado).
- **MorphShare** y bonus de 12 horas para archivos Release.
- **SUQWT**: conserva el tiempo de espera en cola entre sesiones.
- Mínimo y máximo de slots de subida.
- Cola de subida sin límite (desactivada de fábrica).

## Descargas y fuentes

- **QuickStart**: más conexiones durante los 10 primeros minutos.
- Guardado de fuentes entre sesiones y caché de fuentes sobrantes.
- Limpieza automática de fuentes sin partes útiles, con la cola llena o con un puesto muy alto, también por archivo.
- **A4AF** más activo y configurable por categoría.
- Modo *endgame*: libera las fuentes muy lentas en los últimos bloques.
- Límite global de fuentes y reparto de las preguntas en el tiempo.
- AutoCat con máscaras avanzadas y por rango de tamaño; filtro de vista por número de fuentes.
- **FTM**: renombra con el nombre que usa la mayoría (desactivado de fábrica).
- **LanCast**: comparte con otros eMule de la red local (desactivado de fábrica).

## Seguridad

- **DLP** anti-leecher con reglas editables en `fenix_dlp_rules.txt`.
- Anti-leech por comportamiento: robo de nick y bloqueo de slots.
- Analizador de clientes que abusan del intercambio de fuentes.
- Actualización automática del filtro IP cada 7 días. Comprueba que la descarga sea una lista de IP y guarda copia de la anterior.
- Panel web con HTTPS, contraseñas PBKDF2, sesiones no adivinables y límite de intentos.
- Copia de seguridad automática y doble de la configuración (opcional).

## Rendimiento y estabilidad

- Sin bloqueos largos al añadir, descargar o cancelar archivos muy grandes: las descargas de más de 64 MB se crean como archivos dispersos.
- Búsquedas grandes más rápidas (5.000 resultados: de 2,85 s a 0,65 s en las pruebas).
- Corregido un cierre inesperado al borrar una descarga con escrituras pendientes.
- MediaInfo lee archivos AVI de más de 2 GB.

## Bibliotecas

Crypto++ 8.9.0, zlib 1.3.2, libpng 1.6.58, miniUPnPc 2.3.3 y Mbed TLS 3.6.6. Se compila con Visual Studio y el toolset v145.
