# Poket Reader

## Instalación

Extrae la carpeta `3ds` de este ZIP en la raíz de la tarjeta SD. Si ya tienes Poket Reader, sustituye `/3ds/poket-reader/poket-reader.3dsx`. Conserva la carpeta `data` para mantener la biblioteca y los ajustes.

Inicia Poket Reader desde Homebrew Launcher. Puedes guardar tus EPUB reajustables sin DRM en cualquier carpeta de la SD. El EPUB de ejemplo está en `examples/reader.epub` dentro del ZIP.

## Lectura

1. Copia tus EPUB a `/books/` en la SD y abre **Library**. Para cambiar la carpeta, toca **Folder**, navega hasta ella y elige **Use this folder**.
2. Selecciona una portada con la cruceta o tocándola. Pulsa **A** o toca **Open book** para leer. Desde **Details** puedes ver la ficha y los marcadores. Usa **Browse** para añadir un libro de otra carpeta.
3. Usa **L/R** para pasar páginas y **←/→** para cambiar de capítulo. **A** abre el índice si el libro lo trae.
4. Usa **SELECT** para añadir un marcador, **Y** para ver los marcadores y **X** para abrir los ajustes.
5. **B** vuelve a la biblioteca y **START** sale de la aplicación.

El lector muestra dos páginas en horizontal, una arriba y otra abajo. Para leerlas de izquierda a derecha, pulsa **X**, elige **Orientation → Portrait**, vuelve con **B** y gira la consola un cuarto de vuelta hacia la izquierda. En ambas orientaciones, usa **L/R** para pasar al par anterior o siguiente y la cruceta hacia la bisagra para mostrar u ocultar los controles táctiles. Tras cinco segundos sin usarlos, reaparece la segunda página.

La biblioteca guarda referencias a los EPUB en su carpeta original. Los libros de la carpeta elegida aparecen automáticamente. Puedes quitar desde **Remove from library** la ficha de un libro añadido desde otra carpeta y conservar su archivo en la SD.

## Instalar el CIA con FBI

En una Nintendo 3DS con Luma3DS y FBI, abre **Remote Install → Scan QR Code** y escanea el [QR de instalación](https://github.com/andresdvx/poket-reader#instalar-con-el-qr-de-fbi). Confirma la instalación y abre la aplicación desde el menú HOME.

Para una prueba en la red local, sirve únicamente el CIA desde una carpeta dedicada. El ordenador y la consola deben estar en la misma red. El QR debe usar la IP local del ordenador y el puerto del servidor. Para distribuirlo por Internet, usa la URL directa del archivo adjunto en GitHub Releases.

Puedes instalar el mismo CIA desde **SD** en FBI. Conserva `/3ds/poket-reader/data/` para mantener la biblioteca y los ajustes de la instalación anterior.

Si el menú HOME falla después de instalar el CIA, retira únicamente el título de Poket Reader, `000400000F50C100`. Puedes usar la gestión de datos de la consola si el menú abre, o el gestor de títulos de la SD de [GodMode9](https://wiki.hacks.guide/wiki/3DS:Uninstalling_software) si falla al arrancar. `make cia-safe` genera una variante diagnóstica sin banner en `build/poket-reader-no-banner.cia`, con el mismo Title ID y una revisión de instalación superior.
