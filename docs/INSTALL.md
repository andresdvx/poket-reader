# Poket Reader 0.1.0

## Instalación

Extrae la carpeta `3ds` de este ZIP en la raíz de la tarjeta SD. Si ya tienes Poket Reader, sustituye `/3ds/poket-reader/poket-reader.3dsx`. Conserva la carpeta `data` para mantener la biblioteca y los ajustes.

Inicia Poket Reader desde Homebrew Launcher. Puedes guardar tus EPUB reajustables sin DRM en cualquier carpeta de la SD. El EPUB de ejemplo está en `examples/reader.epub` dentro del ZIP.

## Lectura

1. Abre **Library → Browse SD card** y selecciona un EPUB.
2. Selecciona **Start reading** o **Resume reading** en la ficha.
3. Usa **L/R** para pasar páginas y **←/→** para cambiar de capítulo. **A** abre el índice si el libro lo trae.
4. Usa **SELECT** para añadir un marcador, **Y** para ver los marcadores y **X** para abrir los ajustes.
5. **B** vuelve a la biblioteca y **START** sale de la aplicación.

La biblioteca guarda referencias a los EPUB en su carpeta original. Puedes quitar una ficha desde **Remove from library** y conservar el archivo en la SD.

## Instalar el CIA con FBI

En una Nintendo 3DS con Luma3DS y FBI, abre **Remote Install → Scan QR Code** y escanea un QR que contenga la URL directa de `poket-reader.cia`. Confirma la instalación y abre la aplicación desde el menú HOME.

Para una prueba en la red local, sirve únicamente el CIA desde una carpeta dedicada. El ordenador y la consola deben estar en la misma red. El QR debe usar la IP local del ordenador y el puerto del servidor. Para distribuirlo por Internet, usa la URL directa del archivo adjunto en GitHub Releases.

Puedes instalar el mismo CIA desde **SD** en FBI. Conserva `/3ds/poket-reader/data/` para mantener la biblioteca y los ajustes de la instalación anterior.

Si el menú HOME falla después de instalar el CIA, retira únicamente el título de Poket Reader, `000400000F50C100`. Puedes usar la gestión de datos de la consola si el menú abre, o el gestor de títulos de la SD de [GodMode9](https://wiki.hacks.guide/wiki/3DS:Uninstalling_software) si falla al arrancar. `make cia-safe` genera una variante diagnóstica sin banner en `build/poket-reader-no-banner.cia`, con el mismo Title ID y una revisión de instalación superior.
