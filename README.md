# Poket Reader

Your library in your pocket.

Poket Reader es un proyecto de lector EPUB para Nintendo 3DS. La versión 0.0.1 incluye una pantalla gráfica de bienvenida y una biblioteca inicial vacía.

## Compilar en Windows

Abre la terminal MSYS2 de devkitPro con devkitARM, libctru, Citro2D, Citro3D, GNU Make y las herramientas de empaquetado de Nintendo 3DS instalados. Instala el paquete `3ds-zlib` si aún no lo tienes. Incluye zlib y minizip estáticos para ARM.

```sh
pacman -S --needed 3ds-zlib
cd /c/Users/andre/OneDrive/Escritorio/Dev/poket-reader
make
```

Si clonaste el proyecto en otro lugar, usa la ruta de tu copia. `make` genera `poket-reader.3dsx` en la raíz y `make clean` elimina los archivos de compilación.

El Makefile usa las reglas oficiales de devkitPro, C++17 y la arquitectura ARMv6K de la familia Nintendo 3DS.

## Núcleo de la aplicación

- La vista usa un destino Citro2D por pantalla, la fuente del sistema y una paleta centralizada en crema, sepia y oliva. Reutiliza un búfer de texto y libera los recursos gráficos al salir.
- La aplicación redibuja al cambiar de vista o foco y cuando libctru notifica la reanudación. En reposo espera al siguiente refresco sin dibujar otro cuadro.
- El gestor de entrada traduce los botones recién pulsados a acciones. Las asignaciones actuales se definen en `ButtonBindings`.
- Al arrancar, el módulo de archivos verifica o crea `sdmc:/3ds/poket-reader`. Si falla, el menú sigue disponible, muestra el código de error y envía el detalle al canal de depuración de libctru.

## Motor EPUB

`poket::epub::Book` abre EPUB 2 y EPUB 3 reajustables sin DRM. Expone los metadatos, la portada, el manifiesto, el orden de lectura y el índice NCX o EPUB Navigation Document. `readChapter()` procesa un capítulo bajo demanda y entrega bloques con encabezados, texto UTF-8, estilos de negrita y cursiva, saltos, anclas y referencias a imágenes. La biblioteca gráfica incorporará este motor en fases posteriores.

El subconjunto XHTML admite párrafos, encabezados `h1` a `h6`, contenedores de bloque básicos, `b`, `strong`, `i`, `em`, `br` e `img`. Las entidades XML predefinidas y numéricas se resuelven sin cargar DTD. CSS, scripts, SVG, MathML, recursos remotos, `xml:base` y capítulos con distribución fija quedan fuera del alcance. `readImage()` devuelve los bytes de un PNG o JPEG del manifiesto para una futura etapa de decodificación y validación de dimensiones.

El lector trabaja dentro del ZIP, con comprobación CRC y límites de 4.096 entradas, 512 KiB por documento XML, 48 niveles y 12.000 nodos XML, y 2 MiB por imagen. Resuelve las rutas dentro del archivo y rechaza referencias que salgan de su raíz. Los EPUB con recursos cifrados u ofuscados se rechazan.

El paquete [3ds-zlib de devkitPro](https://github.com/devkitPro/pacman-packages/blob/master/3ds/zlib/PKGBUILD) proporciona minizip bajo la licencia zlib. El proyecto compila [pugixml 1.15](https://github.com/zeux/pugixml/releases/tag/v1.15) desde `vendor/pugixml` con su licencia MIT incluida y con XPath deshabilitado.

## Prueba de escritorio

En un entorno POSIX con C++17, Python 3, zlib y minizip para escritorio, ejecuta desde la raíz:

```sh
python3 tests/fixtures/generate_epubs.py build/epub-fixtures
c++ -std=c++17 -Wall -Wextra -DPUGIXML_NO_XPATH -Iinclude -Ivendor/pugixml \
    source/epub/*.cpp vendor/pugixml/pugixml.cpp tests/unit/epub_test.cpp \
    -lminizip -lz -o build/epub-test
./build/epub-test build/epub-fixtures
```

Las pruebas cubren EPUB 2 y 3, metadatos, portadas, orden de lectura, índices, XHTML, rutas, ZIP inválido y límites de descompresión. Para probar también el módulo de archivos:

```sh
mkdir -p build
c++ -std=c++17 -Wall -Wextra -Iinclude \
    source/core/filesystem/filesystem.cpp tests/unit/filesystem_test.cpp \
    -o build/filesystem-test
./build/filesystem-test
```

La prueba comprueba la creación de un directorio, el arranque repetido, el conflicto con un archivo y el caso de un directorio padre ausente.

## Probar en Nintendo 3DS

1. Copia `poket-reader.3dsx` a `/3ds/poket-reader/poket-reader.3dsx` en la tarjeta SD.
2. Abre Poket Reader desde Homebrew Launcher. Comprueba que la pantalla superior muestre el nombre, el eslogan y `Version 0.0.1`, y que la inferior muestre el menú.
3. Pulsa **A** para abrir la biblioteca vacía y **B** para volver al menú. Repite el recorrido tocando **Open library** y **Back**. Un toque fuera de los botones debe dejar la vista igual.
4. Usa la cruceta arriba y abajo para cambiar el foco. Comprueba que **A** active el botón resaltado y que **Exit** funcione también con un toque.
5. Con la biblioteca abierta, suspende y reanuda la consola si el modelo lo permite. Comprueba que la biblioteca siga visible y que **B** responda.
6. Pulsa **START** desde el menú y desde la biblioteca para comprobar el regreso a Homebrew Launcher.
