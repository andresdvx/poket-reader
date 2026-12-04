# Poket Reader

Your library in your pocket.

Poket Reader es un proyecto de lector EPUB para Nintendo 3DS. La versión 0.0.1 muestra la bienvenida y una biblioteca vacía en las consolas de texto de libctru.

## Compilar en Windows

Abre la terminal MSYS2 de devkitPro con devkitARM, libctru, GNU Make y las herramientas de empaquetado de Nintendo 3DS instalados. Desde esa terminal ejecuta:

```sh
cd /c/Users/andre/OneDrive/Escritorio/Dev/poket-reader
make
```

Si clonaste el proyecto en otro lugar, usa la ruta de tu copia. `make` genera `poket-reader.3dsx` en la raíz y `make clean` elimina los archivos de compilación.

El Makefile usa las reglas oficiales de devkitPro, C++17 y la arquitectura ARMv6K de la familia Nintendo 3DS. La aplicación solo depende de libctru para las pantallas, los botones y el ciclo de vida.

## Probar en Nintendo 3DS

1. Copia `poket-reader.3dsx` a `/3ds/poket-reader/poket-reader.3dsx` en la tarjeta SD.
2. Abre Poket Reader desde Homebrew Launcher. Comprueba que la pantalla superior muestre el nombre, el eslogan y `Version 0.0.1`, y que la inferior muestre el menú.
3. Pulsa **A** para abrir la biblioteca vacía y **B** para volver al menú.
4. Pulsa **START** para regresar a Homebrew Launcher. Repite la prueba desde la biblioteca.
