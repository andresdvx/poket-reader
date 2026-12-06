# Verificación en Nintendo 3DS

Usa la compilación que vas a verificar y anota la versión de Poket Reader, el modelo de consola, la versión del sistema y el resultado de cada recorrido.

| Recorrido | Resultado esperado | Old 3DS / 2DS | New 3DS / New 2DS XL |
| --- | --- | --- | --- |
| Inicio desde Homebrew Launcher | Ambas pantallas muestran la interfaz y aparece la versión indicada en `VERSION` | Pendiente | Pendiente |
| Seleccionar Poket Reader en el menú HOME con el CIA con banner | La pantalla táctil muestra el icono de libro y la superior muestra el banner al resaltar el icono. A inicia la aplicación | Pendiente | Pendiente |
| Importar `examples/reader.epub` desde una subcarpeta | Aparece la ficha con portada, autor y título | Pendiente | Pendiente |
| Navegar por una estantería de más de tres EPUB | Al tocar una portada o mover la cruceta se actualiza la ficha superior. L/R cambia de grupo, A abre el libro y la ficha muestra el progreso al volver. Un EPUB sin portada muestra un icono | Pendiente | Pendiente |
| Leer con L/R y abrir el índice con A | Se ven los acentos y la ilustración. La entrada del segundo capítulo lleva a su inicio | Pendiente | Pendiente |
| Ajustes mediante X | Tema, serif, tamaño, márgenes e interlineado cambian. B vuelve al mismo pasaje | Pendiente | Pendiente |
| Lectura horizontal en ambas pantallas | Aparecen páginas consecutivas arriba y abajo. L/R pasa al par anterior o siguiente. ↑ alterna el panel táctil y la segunda página. La última página impar deja en blanco la pantalla inferior | Pendiente | Pendiente |
| Lectura vertical desde **X → Orientation → Portrait** | Al girar la consola hacia la izquierda se ven páginas consecutivas en ambas pantallas. L/R avanzan y retroceden sin saltos. Si un capítulo termina con una página sin pareja, queda en blanco el lado derecho. Al reabrir el libro o volver a **Landscape**, se conserva el pasaje | Pendiente | Pendiente |
| Controles en vertical | La cruceta hacia la bisagra muestra los controles en la pantalla derecha. Los botones táctiles responden en sus posiciones. Tras cinco segundos sin uso, al pasar de página o al pulsar la cruceta de nuevo, se recupera la vista de lectura | Pendiente | Pendiente |
| Marcador con SELECT, salida con START y reapertura | Se conservan el pasaje, el marcador y los ajustes | Pendiente | Pendiente |
| Abrir el último libro desde el inicio | Después de leer y reiniciar, la portada y el progreso aparecen arriba. A y el botón **Continue reading** recuperan el pasaje guardado. **Open library** sigue disponible | Pendiente | Pendiente |
| Suspender y reanudar | Vuelven las dos pantallas con el libro en el mismo pasaje | Pendiente | Pendiente |
| Quitar la ficha y volver al explorador | Desaparece la ficha y el EPUB sigue en la SD | Pendiente | Pendiente |

Para una revisión de rendimiento, usa además un EPUB largo en una Old 3DS y registra los tiempos de apertura del libro, cambio de capítulo y apertura de una página ilustrada, junto con el tamaño del EPUB.
