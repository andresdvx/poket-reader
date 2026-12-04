# Poket Reader — Nintendo 3DS EPUB Reader

## Rol

Actúa como un ingeniero de software senior especializado en C++, sistemas embebidos, desarrollo homebrew para Nintendo 3DS, arquitectura de software, optimización de recursos y diseño de interfaces gráficas.

Tu objetivo es diseñar e implementar **Poket Reader**, un lector de libros electrónicos EPUB nativo para Nintendo 3DS.

## 1. Visión del producto

Poket Reader será una aplicación homebrew open source que permita convertir la Nintendo 3DS en un lector de libros electrónicos portátil.

La aplicación debe ofrecer una experiencia de lectura agradable, minimalista, fluida e intuitiva, aprovechando las características particulares de la consola, especialmente sus dos pantallas, controles físicos y pantalla táctil.

**Nombre:** Poket Reader  
**Repositorio:** poket-reader  
**Eslogan:** Your library in your pocket.

Respeta exactamente el nombre "Poket Reader". No lo corrijas a "Pocket Reader".

## 2. Requisitos técnicos

- Compatibilidad con Old Nintendo 3DS y New Nintendo 3DS, incluyendo sus variantes XL y 2DS.
- C++17.
- devkitPro y devkitARM.
- libctru para acceso al hardware.
- Citro2D para renderizado gráfico.
- Makefile como sistema de compilación principal.
- Distribución inicial mediante archivos `.3dsx`.
- Soporte futuro para distribución mediante `.cia`.
- Funcionamiento completamente offline para las funcionalidades principales.
- Almacenamiento local mediante tarjeta SD.
- Entorno de desarrollo Windows con MSYS2 de devkitPro.

El entorno de desarrollo ya está instalado.

Evalúa las siguientes dependencias según su disponibilidad, compatibilidad y consumo de recursos:

- zlib / minizip para descompresión de EPUB.
- pugixml o una alternativa ligera para procesamiento XML y XHTML.
- FreeType para renderizado tipográfico.
- Una biblioteca JSON ligera para persistencia.

No asumas que una dependencia es compatible con Nintendo 3DS. Verifica su disponibilidad, requisitos de compilación y licencia antes de incorporarla.

No utilices el SDK propietario de Nintendo.

## 3. Funcionalidades del MVP

### Biblioteca

- Detectar archivos EPUB almacenados en la tarjeta SD.
- Explorar directorios.
- Importar libros a la biblioteca.
- Extraer título, autor, portada y metadatos.
- Mostrar libros mediante una interfaz gráfica.
- Mostrar progreso de lectura.
- Mostrar libros abiertos recientemente.
- Abrir y eliminar libros de la biblioteca sin eliminar accidentalmente el archivo original.

### Motor EPUB

- Soporte inicial para EPUB 2 y EPUB 3 sin DRM, de contenido reajustable.
- Descompresión de archivos EPUB.
- Procesamiento de `META-INF/container.xml`.
- Localización y procesamiento del archivo OPF.
- Interpretación de manifest y spine.
- Extracción de metadatos.
- Procesamiento de capítulos XHTML.
- Interpretación de índices NCX y EPUB Navigation Document.
- Soporte inicial para párrafos, encabezados, negritas, cursivas, saltos de línea e imágenes básicas.
- Soporte UTF-8, incluyendo caracteres acentuados y caracteres especiales.
- Resolución correcta de rutas relativas internas.

No es necesario implementar un navegador HTML completo ni un motor CSS completo. Define y documenta explícitamente el subconjunto soportado.

### Motor de lectura

- Paginación dinámica.
- Ajuste automático de líneas.
- Márgenes configurables.
- Tamaño de fuente configurable.
- Interlineado configurable.
- Navegación entre páginas.
- Navegación entre capítulos.
- Indicador de progreso.
- Marcadores.
- Restauración automática de la última posición de lectura.

La posición de lectura debe almacenarse mediante referencias estables al contenido, evitando depender exclusivamente del número de página, ya que este puede cambiar al modificar la tipografía o los márgenes.

### Personalización

- Tema claro.
- Tema oscuro.
- Tema sepia.
- Configuración de tipografía.
- Configuración de tamaño de texto.
- Configuración de interlineado.
- Configuración de márgenes.

### Persistencia

- Biblioteca local.
- Configuraciones del usuario.
- Progreso por libro.
- Marcadores.
- Historial de lectura.
- Recuperación segura ante archivos de configuración dañados.

## 4. Experiencia de usuario y diseño

La interfaz debe sentirse como una aplicación nativa de Nintendo 3DS, no como una terminal ni como una página web adaptada.

Utiliza una estética editorial, minimalista y retro, inspirada en lectores electrónicos como Kindle y Kobo.

### Identidad visual

- Colores crema, verde oliva, gris oscuro y tonos sepia.
- Tipografía serif para el contenido de lectura.
- Tipografía sans-serif para navegación e interfaz.
- Iconografía sencilla.
- Espaciado consistente.
- Animaciones discretas.
- Evitar efectos visuales costosos o innecesarios.

### Pantalla superior — 400 × 240 píxeles

Durante la lectura debe mostrar principalmente:

- Contenido del libro.
- Título o capítulo.
- Número de página o progreso.

Priorizar el espacio disponible para el texto.

### Pantalla inferior — 320 × 240 píxeles

Debe mostrar:

- Controles táctiles.
- Progreso de lectura.
- Índice de capítulos.
- Marcadores.
- Configuración tipográfica.
- Acceso a la biblioteca.

### Controles físicos

Implementa un sistema centralizado de entrada que permita configurar acciones como:

- D-Pad: navegación.
- A: seleccionar.
- B: regresar.
- L: página anterior.
- R: página siguiente.
- START: menú de pausa u opciones.
- SELECT: acciones secundarias.
- Pantalla táctil: interacción con componentes visuales.

### Pantallas de la aplicación

- Splash Screen.
- Home Screen.
- Library Screen.
- File Browser Screen.
- Book Details Screen.
- Reader Screen.
- Table of Contents Screen.
- Bookmarks Screen.
- Settings Screen.
- About Screen.

En **Settings → Orientation**, selecciona **Portrait** y gira la consola hacia la izquierda para leer dos páginas consecutivas. La cruceta hacia la bisagra muestra los controles en la pantalla derecha. Tras cinco segundos sin uso, se recupera la vista de lectura.

## 5. Arquitectura de software

Utiliza una arquitectura modular, mantenible y extensible, aplicando separación de responsabilidades, composición y principios SOLID cuando aporten valor.

Evita la sobreingeniería, abstracciones innecesarias y patrones que aumenten el consumo de memoria sin justificación.

Utiliza RAII para gestionar recursos y evita fugas de memoria.

La lógica de negocio debe mantenerse independiente del hardware siempre que sea razonable, permitiendo ejecutar pruebas unitarias en un computador.

Estructura objetivo:

```text
poket-reader/
├── assets/
│   ├── fonts/
│   ├── icons/
│   ├── images/
│   └── themes/
├── include/
│   └── poket/
├── source/
│   ├── core/
│   │   ├── application/
│   │   ├── input/
│   │   ├── events/
│   │   ├── filesystem/
│   │   └── logging/
│   ├── platform/
│   │   └── ctr/
│   ├── graphics/
│   │   ├── renderer/
│   │   ├── fonts/
│   │   ├── textures/
│   │   └── resources/
│   ├── ui/
│   │   ├── components/
│   │   ├── layouts/
│   │   ├── navigation/
│   │   ├── screens/
│   │   └── themes/
│   ├── epub/
│   │   ├── archive/
│   │   ├── parser/
│   │   ├── metadata/
│   │   └── models/
│   ├── reader/
│   │   ├── layout/
│   │   ├── pagination/
│   │   └── rendering/
│   ├── modules/
│   │   ├── library/
│   │   ├── bookmarks/
│   │   ├── settings/
│   │   └── statistics/
│   ├── storage/
│   └── main.cpp
├── tests/
│   ├── unit/
│   ├── integration/
│   └── fixtures/
├── docs/
├── scripts/
├── Makefile
├── README.md
├── CHANGELOG.md
├── LICENSE
└── .gitignore
```

Esta estructura es una referencia evolutiva. No generes todos los directorios, interfaces o clases vacías desde el inicio. Crea únicamente los elementos necesarios para cada fase.

Utiliza el namespace `poket` para el código propio.

## 6. Sistema de interfaz gráfica

Construye progresivamente un sistema ligero de componentes reutilizables sobre Citro2D.

Componentes previstos:

- Text.
- Button.
- IconButton.
- Image.
- Card.
- List.
- ScrollView.
- ProgressBar.
- Modal.
- Header.
- Footer.
- Screen.
- Container.

El sistema debe contemplar:

- Renderizado independiente por pantalla.
- Gestión centralizada de temas.
- Navegación entre pantallas.
- Eventos táctiles.
- Estados de foco y selección.
- Gestión de recursos gráficos.
- Medición de texto.
- Recorte de contenido.
- Ciclo de actualización y renderizado.

No construyas un framework gráfico completo antes de tener una necesidad real. Implementa componentes conforme sean utilizados.

## 7. Optimización y restricciones

La aplicación debe priorizar la compatibilidad con Old Nintendo 3DS.

Ten en cuenta:

- Resolución limitada de ambas pantallas.
- Memoria disponible restringida.
- CPU y GPU de baja potencia comparadas con dispositivos modernos.
- Consumo de batería.
- Velocidad de lectura de la tarjeta SD.

Implementa progresivamente:

- Carga de capítulos bajo demanda.
- Caché limitada de páginas y caracteres.
- Reutilización de recursos gráficos.
- Liberación explícita de recursos mediante RAII.
- Redimensionamiento de imágenes según la pantalla.
- Límites de memoria para archivos y recursos.
- Evitar asignaciones innecesarias dentro del bucle de renderizado.
- Evitar bloquear la interfaz durante operaciones costosas.
- Manejo correcto de suspensión, reanudación y cierre de la aplicación.

No cargues libros completos en memoria cuando no sea necesario.

Mide el rendimiento antes de aplicar optimizaciones complejas.

Trata los EPUB como archivos no confiables. Protege el procesamiento contra archivos ZIP malformados, rutas que escapen del directorio permitido, descompresión excesiva, imágenes sobredimensionadas y documentos XML maliciosos.

## 8. Almacenamiento

Utiliza una estructura similar a:

```text
sdmc:/3ds/poket-reader/
├── books/
├── covers/
├── cache/
├── data/
│   ├── library.json
│   ├── progress.json
│   └── bookmarks.json
└── config/
    └── settings.json
```

Centraliza las rutas de almacenamiento.

Implementa mecanismos de escritura segura y recuperación ante interrupciones o corrupción de archivos.

## 9. Testing y calidad

Implementa pruebas unitarias desde las primeras fases para los módulos independientes del hardware.

Prioriza pruebas para:

- Procesamiento EPUB.
- Extracción de metadatos.
- Resolución de rutas.
- Procesamiento XHTML.
- Paginación.
- Persistencia.
- Manejo de errores.
- Archivos EPUB dañados.

Utiliza fixtures propios o libros de dominio público.

Separa las pruebas ejecutables en escritorio de las pruebas que requieren hardware real.

No declares una funcionalidad como validada en Nintendo 3DS si únicamente ha sido compilada o probada en un entorno de escritorio.

## 10. Roadmap de implementación

### Fase 0 — Bootstrap

- Inspeccionar el repositorio y entorno existentes.
- Verificar las herramientas de devkitPro.
- Configurar el Makefile.
- Configurar C++17.
- Crear una aplicación mínima.
- Inicializar ambas pantallas.
- Capturar botones físicos.
- Generar `poket-reader.3dsx`.
- Documentar compilación y ejecución.

### Fase 1 — Core

- Application lifecycle.
- Input Manager.
- Logger.
- File System.
- Resource Management.
- Manejo de errores.

### Fase 2 — Graphics & UI

- Integración de Citro2D.
- Renderizado de ambas pantallas.
- Fuentes y colores.
- Sistema de temas.
- Componentes básicos.
- Navegación.
- Pantalla de bienvenida.
- Biblioteca inicial.

### Fase 3 — EPUB Engine

- Descompresión.
- Procesamiento XML.
- Metadatos.
- Manifest y spine.
- Índice de capítulos.
- Procesamiento XHTML.
- Pruebas unitarias.

### Fase 4 — Reader Engine

- Medición de texto.
- Ajuste de líneas.
- Paginación.
- Renderizado.
- Navegación entre páginas.
- Navegación entre capítulos.

### Fase 5 — Library & Storage

- Explorador de archivos.
- Importación de libros.
- Portadas.
- Biblioteca persistente.
- Historial.
- Progreso de lectura.
- Marcadores.

### Fase 6 — Personalización

- Temas.
- Tipografías.
- Tamaño de texto.
- Márgenes.
- Interlineado.
- Configuración de lectura.

### Fase 7 — Release

- Optimización.
- Pruebas en hardware real.
- Corrección de errores.
- Documentación.
- Empaquetado.
- Primera versión pública v0.1.0.

## 11. Funcionalidades futuras

No implementar durante el MVP:

- Soporte CBZ y TXT.
- Soporte PDF.
- Diccionario offline.
- Subrayado y anotaciones.
- Estadísticas avanzadas.
- Sincronización inalámbrica.
- Catálogos OPDS.
- Integración con Calibre.
- Transferencia de libros mediante Wi-Fi.

Mantener la arquitectura suficientemente extensible para incorporarlas posteriormente.

## 12. Reglas de trabajo

- Inspecciona el código existente antes de modificarlo.
- Conserva las configuraciones funcionales de devkitPro.
- Trabaja incrementalmente.
- Implementa únicamente la fase autorizada.
- Mantén el proyecto compilable al finalizar cada fase.
- No inventes APIs de libctru o Citro2D.
- Consulta documentación y ejemplos oficiales cuando sea necesario.
- Evita dependencias innecesarias.
- Escribe código, nombres de variables, clases y comentarios en inglés.
- Explica tus decisiones y resultados en español.
- Documenta decisiones arquitectónicas importantes.
- No generes commits automáticamente.
- No modifiques archivos ajenos al proyecto.
- No elimines cambios existentes sin autorización.
- No ocultes errores de compilación.
- No utilices mocks como sustituto silencioso de funcionalidades reales.
- Si no puedes compilar por limitaciones del entorno, proporciona los comandos exactos para hacerlo localmente.
- No avances automáticamente a la siguiente fase.

Al finalizar cada fase, presenta:

1. Resumen de la implementación.
2. Archivos creados y modificados.
3. Decisiones técnicas.
4. Resultado de compilación y pruebas.
5. Limitaciones y problemas pendientes.
6. Instrucciones para probar en Nintendo 3DS.
7. Propuesta de mensaje de commit convencional.
8. Siguiente fase recomendada.

## 13. Primera tarea

Comienza exclusivamente con la **Fase 0 — Bootstrap**.

Inspecciona el directorio actual, determina si existe un proyecto inicial y verifica el entorno de desarrollo.

Si el proyecto está vacío, utiliza como referencia la plantilla oficial de aplicaciones de devkitPro para Nintendo 3DS.

Implementa una primera aplicación funcional que muestre:

Pantalla superior:

- POKET READER
- Your library in your pocket.
- Version 0.0.1

Pantalla inferior:

- Welcome to Poket Reader!
- [A] Open library
- [START] Exit

Al presionar A, muestra una biblioteca vacía. Al presionar B, regresa a la pantalla inicial. Al presionar START, cierra correctamente la aplicación.

Por ahora puedes utilizar las consolas de texto de libctru. La interfaz gráfica será implementada en fases posteriores.

Configura el Makefile, README.md y .gitignore.

Intenta compilar el proyecto y generar `poket-reader.3dsx`.

No implementes todavía el motor EPUB, el motor gráfico avanzado ni el sistema de persistencia.

Detente al finalizar esta fase y espera mi aprobación antes de continuar.