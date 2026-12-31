# Dependencias integradas

Las bibliotecas siguientes se mantienen como código fuente dentro del árbol para que la compilación sea reproducible y no dependa de un gestor de paquetes externo.

| Biblioteca | Versión | Origen oficial | SHA-256 del archivo importado |
|---|---:|---|---|
| zlib | 1.3.2 | `https://zlib.net/zlib132.zip` | `E8BF55F3017AA181690990CB58A994E77885DA140609FC8F94ABE9B65D2CAE28` |
| libpng | 1.6.58 | `https://github.com/pnggroup/libpng/archive/refs/tags/v1.6.58.zip` | `AD8FC23D75A76F352989BBEC9E905BDFE8F2D2E77B32E4F2070A4BB1849802EE` |
| Crypto++ | 8.9.0 | `https://github.com/weidai11/cryptopp/releases/download/CRYPTOPP_8_9_0/cryptopp890.zip` | `4CC0CCC324625B80B695FCD3DEE63A66F1A460D3E51B71640CDBFC4CD1A3779C` |
| miniUPnPc | 2.3.3 | `https://github.com/miniupnp/miniupnp/archive/refs/tags/miniupnpc_2_3_3.zip` | `F6E7FAD0C42C5A0434EF721228E5EEE6E62BED6ADBB1F785BA16082787C80E5F` |
| Mbed TLS | 3.6.6 | Copia ya presente en el proyecto | Ver `mbedtls/include/mbedtls/build_info.h` |

## Adaptaciones locales

- Crypto++ conserva su proyecto oficial de Visual C++, con salidas en `$(Platform)/$(Configuration)` y objetos en `$(Platform)/obj/$(Configuration)`. Dos llamadas a extensiones `stdext` retiradas por el compilador actual se sustituyeron por algoritmos estándar equivalentes.
- miniUPnPc conserva el nombre de biblioteca esperado por eMule. El adaptador usa las firmas 2.3.3 y el servicio `IGDdatas.first` seleccionado por `UPNP_GetValidIGD`.
- libpng usa `scripts/pnglibconf.h.prebuilt` como `pnglibconf.h` y se compila contra la zlib incluida.

Ejecute `tools/verify-fenix.ps1 -Build` después de actualizar cualquier dependencia.
