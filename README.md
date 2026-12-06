# Poket Reader

<img src="assets/cia/icon.png" alt="Icono de Poket Reader para Nintendo 3DS" width="48" height="48">

Your library in your pocket.

Poket Reader es un lector EPUB sin conexión para Nintendo 3DS. Abre EPUB 2 y 3 reajustables sin DRM y guarda tu biblioteca, progreso, marcadores y ajustes en la tarjeta SD.

## Así se ve en Nintendo 3DS

Recreaciones basadas en fotos de Poket Reader funcionando en una Nintendo 3DS.

| Bienvenida | Ficha del libro | Lectura |
| :---: | :---: | :---: |
| [<img src="docs/images/poket-reader-welcome.png" width="270" alt="Nintendo 3DS roja con la bienvenida y el botón Open library">](docs/images/poket-reader-welcome.png) | [<img src="docs/images/poket-reader-book.png" width="270" alt="Ficha de El principito con autor, portada y botón Start reading">](docs/images/poket-reader-book.png) | [<img src="docs/images/poket-reader-reading.png" width="270" alt="Página ilustrada arriba y controles de lectura abajo">](docs/images/poket-reader-reading.png) |

## Instalar con el QR de FBI

En una consola con **Luma3DS y FBI**, conéctate a Internet, abre **FBI → Remote Install → Scan QR Code**, escanea el código y confirma la instalación. Después abre **Poket Reader** desde el menú HOME.

[![QR de instalación de la última versión de Poket Reader para FBI](docs/images/fbi-qr-latest.png)](https://github.com/andresdvx/poket-reader/releases/latest/download/poket-reader.cia)

El QR descarga el CIA de la [última release](https://github.com/andresdvx/poket-reader/releases/latest). Para instalarlo desde la tarjeta, copia el CIA a la SD y selecciónalo en **FBI → SD**. Para usar Homebrew Launcher, extrae la carpeta `3ds` del ZIP de instalación de esa release en la raíz de la SD. Conserva `/3ds/poket-reader/data/` al actualizar para mantener tus datos.

## Copiar y abrir un EPUB

1. Apaga la 3DS, conecta la SD al ordenador y crea la carpeta `books` en la raíz de la tarjeta.
2. Copia un archivo `.epub` a esa carpeta. Por ejemplo, extrae `examples/reader.epub` del ZIP de la release y cópialo a `SD:/books/reader.epub`.
3. Expulsa la SD del ordenador, insértala en la consola y abre **Poket Reader → Open library**. Los EPUB de `/books/` aparecen en el catálogo con su título y, cuando está disponible, su portada.
4. Selecciona una portada con la cruceta o tócala para ver la ficha en la pantalla superior. Pulsa **A** o toca **Open book** para leer. **Continue reading** retoma tu posición.

Para cambiar de carpeta, toca **Folder** o pulsa **X**. Navega hasta la carpeta y selecciona **Use this folder**. Poket Reader guarda esa ruta y lista los EPUB que contiene directamente. Pulsa **SELECT** o toca **Refresh** para volver a leer la carpeta. **Browse** sigue disponible para añadir un libro suelto de otra ubicación.

Después de tu primera lectura, el inicio muestra la portada y el avance del último libro. Pulsa **A** con **Continue reading** seleccionado o toca el botón para volver al pasaje guardado. **Open library** abre la estantería.

## Controles

| Botón | En el lector |
| --- | --- |
| **L / R** | Página anterior o siguiente |
| **← / →** | Capítulo anterior o siguiente |
| **A** | Abrir el índice del libro si está disponible |
| **SELECT** | Guardar un marcador |
| **Y** | Abrir los marcadores |
| **X** | Cambiar tema, tipografía, tamaño, márgenes e interlineado |
| **B** | Volver a la biblioteca |
| **START** | Cerrar la aplicación |

En los menús, usa **↑ / ↓** para elegir y **A** para confirmar. También puedes tocar las opciones de la pantalla inferior. En la lista de marcadores, **A** salta a la posición y **X** elimina el marcador seleccionado.

Consulta la [guía de instalación](docs/INSTALL.md) para más detalles. El código propio se distribuye bajo la [licencia MIT](LICENSE). Las dependencias se detallan en [THIRD_PARTY.md](THIRD_PARTY.md).

## Compilar en Windows

Abre la terminal MSYS2 de devkitPro con devkitARM, libctru, Citro2D, Citro3D, GNU Make y las herramientas de empaquetado de Nintendo 3DS instalados. Instala el paquete `3ds-zlib` si aún no lo tienes. Incluye zlib y minizip estáticos para ARM.

```sh
pacman -S --needed 3ds-zlib
cd /c/Users/andre/OneDrive/Escritorio/Dev/poket-reader
make
```

Si clonaste el proyecto en otro lugar, usa la ruta de tu copia. `make` genera `poket-reader.3dsx` en la raíz y `make clean` elimina los archivos de compilación.

El Makefile usa las reglas oficiales de devkitPro, C++17 y la arquitectura ARMv6K de la familia Nintendo 3DS. Usa `mkbcfnt` para convertir la fuente serif e inicializa sus métricas por defecto con las del glifo de reemplazo. Incluye la fuente y su licencia en el RomFS del `.3dsx`.

## Núcleo de la aplicación

- La vista usa un destino Citro2D por pantalla, la fuente del sistema y una paleta centralizada en crema, sepia y oliva. Reutiliza un búfer de texto y libera los recursos gráficos al salir.
- La aplicación redibuja al cambiar de vista o foco y cuando libctru notifica la reanudación. En reposo espera al siguiente refresco sin dibujar otro cuadro.
- El gestor de entrada traduce los botones recién pulsados a acciones. Las asignaciones actuales se definen en `ButtonBindings`.
- Al arrancar, el módulo de archivos verifica o crea `sdmc:/3ds/poket-reader`. Si falla, el menú sigue disponible, muestra el código de error y envía el detalle al canal de depuración de libctru.

## Motor EPUB

`poket::epub::Book` abre EPUB 2 y EPUB 3 reajustables sin DRM. Expone los metadatos, la portada, el manifiesto, el orden de lectura y el índice NCX o EPUB Navigation Document. `readChapter()` procesa un capítulo bajo demanda y entrega bloques con encabezados, texto UTF-8, estilos de negrita y cursiva, saltos, anclas y referencias a imágenes.

El subconjunto XHTML admite párrafos, encabezados `h1` a `h6`, contenedores de bloque básicos, `b`, `strong`, `i`, `em`, `br` e `img`. Las entidades XML predefinidas y numéricas se resuelven sin cargar DTD. CSS, scripts, SVG, MathML, recursos remotos, `xml:base` y capítulos con distribución fija quedan fuera del alcance. `readImage()` devuelve los bytes de un PNG o JPEG del manifiesto.

El lector trabaja dentro del ZIP, con comprobación CRC y límites de 4.096 entradas, 512 KiB por documento XML, 48 niveles y 12.000 nodos XML, y 2 MiB por imagen. Resuelve las rutas dentro del archivo y rechaza referencias que salgan de su raíz. Los EPUB con recursos cifrados u ofuscados se rechazan.

El paquete [3ds-zlib de devkitPro](https://github.com/devkitPro/pacman-packages/blob/master/3ds/zlib/PKGBUILD) proporciona minizip bajo la licencia zlib. El proyecto compila [pugixml 1.15](https://github.com/zeux/pugixml/releases/tag/v1.15) desde `vendor/pugixml` con su licencia MIT incluida y con XPath deshabilitado.

## Lectura

El motor mide glifos, ajusta por palabras y pagina el capítulo activo. Las palabras más anchas que la caja de texto se pueden dividir en límites de código UTF-8. El formato incluye encabezados, negritas, cursivas y saltos. Las ilustraciones PNG y JPEG se redimensionan a la página. Solo se decodifica la ilustración visible y se reutiliza su textura al redibujar. Se limita cada asignación interna del decodificador a 16 MiB. Si un recurso excede esos límites o está dañado, se muestra `Image unavailable`.

Durante la lectura, **A** abre el índice del EPUB si está disponible. Selecciona una entrada para saltar al capítulo o al pasaje correspondiente.

## Biblioteca y almacenamiento

- La biblioteca reúne los EPUB de la carpeta elegida y los libros añadidos anteriormente. La estantería muestra tres portadas por página y la pantalla superior amplía la del libro seleccionado, con el autor y el avance. Usa **L/R** o las flechas táctiles para cambiar de página. **Details** abre la ficha con los marcadores.
- Los libros abiertos se ordenan del más reciente al más antiguo. El progreso se guarda después de unos segundos sin cambiar de página y al volver a la biblioteca o salir. Se restaura por ruta de capítulo y posición de contenido. El porcentaje es una estimación basada en el capítulo y la página actuales.
- En el lector, **SELECT** guarda un marcador y **Y** abre la lista. **A** salta a la ubicación y **X** quita el marcador seleccionado. Las dos acciones de lectura también están disponibles en la pantalla táctil.
- **Remove from library** pide confirmación, quita la ficha y sus datos asociados, y conserva el EPUB en su carpeta original.
- El estado se guarda en `sdmc:/3ds/poket-reader/data/library.xml`. La biblioteca reutiliza pugixml para validar las copias al abrirlas. Para guardar, escribe una copia temporal completa y conserva la versión anterior como respaldo. Admite hasta 2.048 fichas guardadas y 16 marcadores por libro, con un límite de 2 MiB para el archivo de estado.
- Las fichas muestran portadas PNG y JPEG de hasta 2 MiB, 4.096 píxeles por eje y 3.145.728 píxeles en total. Se reducen a un máximo de 96 × 128 antes de subirlas a la GPU. La decodificación usa [stb_image](https://github.com/nothings/stb/blob/f58f558c120e9b32c217290b80bad1a0729fbb2c/stb_image.h), con la licencia MIT incluida en el propio archivo.

## Personalización

Abre **Settings** en la biblioteca o pulsa **X** durante la lectura. En la pantalla de ajustes, usa **↑/↓** para elegir una opción, **←/→** o **A** para cambiar su valor y **B** para regresar. Tocar una fila también cambia su valor. La pantalla superior muestra una vista previa.

- **Theme** aplica el tema claro, oscuro, sepia o **Paper** a ambas pantallas. **Paper** usa fondo gris claro y texto casi negro, con una interfaz en escala de grises. Las ilustraciones conservan sus colores.
- Para leer con menos consumo, ajusta el brillo en los ajustes del menú HOME de la 3DS. **Paper** cambia la apariencia y el brillo se controla desde la consola.
- **Typeface** alterna entre la sans serif del sistema y la serif incluida. Los caracteres que faltan en la serif se buscan en la fuente del sistema.
- **Text size**, **Margins** y **Line spacing** ofrecen tres valores cada uno. **Reset defaults** restaura los valores iniciales.
- **Orientation** alterna entre **Landscape** y **Portrait**. Ambos modos muestran dos páginas consecutivas y **L/R** pasa al siguiente par o al anterior. En horizontal se lee de arriba abajo. En vertical, gira la consola un cuarto de vuelta hacia la izquierda para leer de izquierda a derecha.
- Pulsa la cruceta hacia la bisagra (**↑** con la consola en horizontal) para mostrar los controles en la segunda pantalla. Se ocultan al pasar de página, al volver a pulsar o tras cinco segundos sin uso. Los menús se muestran en horizontal.

Los ajustes se aplican de inmediato y se guardan en el mismo archivo de estado de la biblioteca, con su mecanismo de respaldo. Las bibliotecas de versiones anteriores reciben los valores por defecto. Al cambiar el diseño durante la lectura, el lector repagina el capítulo y conserva la ubicación dentro del contenido.

La serif se genera con un subconjunto de [Tinos Regular](https://github.com/google/fonts/tree/84b6886414da172f80f966b3789c8271d39f3578/ofl/tinos) que incluye las letras latinas, griegas y cirílicas disponibles en esos rangos, además de signos de puntuación. La licencia SIL Open Font License 1.1 se incluye en `assets/fonts/OFL.txt` y en el RomFS. [Licencia original de Tinos](https://github.com/googlefonts/tinos/blob/3b4482a99b80ea5fc75f187b1be3120a3f5905b3/OFL.txt).

## Prueba de escritorio

En un entorno POSIX con C++17, Python 3, zlib y minizip para escritorio, ejecuta `sh scripts/test_host.sh` para correr todas las pruebas. Usa `SANITIZE=1 sh scripts/test_host.sh` para activar AddressSanitizer y UndefinedBehaviorSanitizer. También puedes compilar las suites de forma individual:

```sh
python3 tests/fixtures/generate_epubs.py build/epub-fixtures
c++ -std=c++17 -Wall -Wextra -DPUGIXML_NO_XPATH -Iinclude -Ivendor/pugixml \
    source/epub/*.cpp vendor/pugixml/pugixml.cpp tests/unit/epub_test.cpp \
    -lminizip -lz -o build/epub-test
./build/epub-test build/epub-fixtures
```

Las pruebas cubren EPUB 2 y 3, metadatos, portadas, orden de lectura, índices, XHTML, rutas, ZIP inválido y límites de descompresión. Con los mismos libros de prueba puedes ejecutar el motor de lectura:

```sh
c++ -std=c++17 -Wall -Wextra -DPUGIXML_NO_XPATH -Iinclude -Ivendor/pugixml \
    source/reader/*.cpp source/epub/*.cpp vendor/pugixml/pugixml.cpp \
    tests/unit/reader_test.cpp -lminizip -lz -o build/reader-test
./build/reader-test build/epub-fixtures
```

Para comprobar el explorador, las portadas, la reanudación y la recuperación de la biblioteca:

```sh
c++ -std=c++17 -Wall -Wextra -DPUGIXML_NO_XPATH -Iinclude -Ivendor/pugixml -Ivendor/stb \
    source/library/*.cpp source/reader/*.cpp source/epub/*.cpp vendor/pugixml/pugixml.cpp \
    tests/unit/library_test.cpp -lminizip -lz -o build/library-test
./build/library-test build/epub-fixtures
```

Para probar también el módulo de archivos:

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
2. Abre Poket Reader desde Homebrew Launcher. Comprueba que la pantalla superior muestre la versión indicada en `VERSION` y que la inferior muestre el menú.
3. Copia `build/epub-fixtures/reader.epub`, generado por el comando de pruebas, a `/books/` en la SD. Abre **Library** y comprueba que el libro aparezca con su portada. Cambia la carpeta desde **Folder** y verifica que se recuerde al reiniciar.
4. Abre el libro y cambia de página con **L/R** o con los botones táctiles. Guarda un marcador con **SELECT**. Usa **Y** para abrir la lista y volver a ese punto.
5. Sal con **START**. Vuelve a abrir Poket Reader y comprueba que **Continue reading** restaure la posición.
6. Añade con **Browse** un libro de otra carpeta. En su ficha, elige **Remove from library** y comprueba que el EPUB siga disponible en el explorador.
7. Durante la lectura, pulsa **X**. Cambia el tema, la fuente, el tamaño, los márgenes y el interlineado. Vuelve con **B** y comprueba que el pasaje anterior siga visible. Reinicia la aplicación y confirma que los ajustes se conservaron.

Consulta la [matriz de pruebas en hardware](docs/HARDWARE_TESTS.md) para completar la verificación de esta versión y medir el rendimiento en consola.

## Empaquetar una versión

Ejecuta `make` en devkitPro y luego `python scripts/package_release.py` desde la raíz del proyecto. El script genera el ZIP de instalación, el ZIP de código fuente y `SHA256SUMS.txt` en `build/release/`. El paquete de instalación incluye las licencias, la guía y un EPUB de ejemplo.

## Instalar con FBI

El [paquete CIA](docs/INSTALL.md#instalar-el-cia-con-fbi) permite abrir Poket Reader desde el menú HOME de una consola con Luma3DS. Compílalo con `make cia`, con [MakeROM 0.18.4](https://github.com/3DSGuy/Project_CTR/releases/tag/makerom-v0.18.4) y [bannertool 1.2.2](https://github.com/Epicpkmn11/bannertool/releases/tag/v1.2.2) en el `PATH` de devkitPro. Si las herramientas están en otra carpeta, pasa sus rutas absolutas con `MAKEROM=/ruta/makerom` y `BANNERTOOL=/ruta/bannertool`. Se verificó la numeración del CIA con MakeROM 0.18.4. La compilación 0.19.0 de Windows omitió el número menor durante las pruebas.

El resultado es `poket-reader.cia`. Usa el mismo Title ID `000400000F50C100` para las actualizaciones y el archivo `VERSION` para numerarlas. El CIA incluye el icono, el banner y el RomFS. La biblioteca y las preferencias permanecen en `/3ds/poket-reader/data/`.

Publica el archivo `poket-reader.cia` que genera `make cia` con ese mismo nombre en GitHub Releases para que lo descargue el QR de FBI. Para diagnóstico, `make cia-safe CIA_TEST_INCREMENT=0` también genera la variante sin banner en `build/poket-reader-no-banner.cia`.
