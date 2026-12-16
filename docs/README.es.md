# TagTinker para LilyGo T-Embed CC1101

[English](../README.md) | [Français](README.fr.md) | **Español** | [Italiano](README.it.md) | [Português](README.pt.md) | [Deutsch](README.de.md)

Port de [TagTinker](https://github.com/i12bp8/TagTinker) (Flipper Zero, GPL-3.0) al
**LilyGo T-Embed CC1101** (ESP32-S3). Envía imágenes BMP a tags electrónicos de estantería (ESL)
por infrarrojos **que le pertenecen**. Protocolo: investigación de
[furrtek](https://www.furrtek.org/?a=esl).

> **Uso**: solo con sus propios tags. No modifique los de una tienda ni perturbe la infraestructura
> de terceros. En muchos tags, quitar la pila borra la programación: el tag queda inservible.

El CC1101 (radio sub-GHz) **no** se utiliza: TagTinker funciona por infrarrojos, mediante el LED IR
de la placa (GPIO 2).

## Obtener el .bin (sin instalar nada)

1. Cree un repositorio de GitHub (gratuito) y suba **todo el contenido** de esta carpeta, incluida
   la carpeta oculta `.github`.
2. Pestaña **Actions** → workflow *Build firmware* → espere a que termine (de 3 a 6 min la primera vez).
3. Abra la ejecución → **Artifacts** → `tagtinker-tembed` → dos archivos:
   - `TagTinker-T-Embed-V<versión>.bin`: **el que se copia en la tarjeta SD** para su Launcher.
   - `TagTinker-T-Embed-V<versión>-Full.bin`: imagen completa para grabar en la dirección `0x0`
     (esptool / herramienta web), solo si quiere reemplazar el firmware.

Alternativa local: instale PlatformIO y ejecute `pio run -e t-embed-cc1101`; el binario queda en
`.pio/build/t-embed-cc1101/TagTinker-T-Embed-V<versión>.bin`. Vea «Desarrollo» más abajo.

## Uso

1. Prepare una imagen con la herramienta web de TagTinker: <https://i12bp8.github.io/TagTinker/>
   (elija el perfil de su tag y descargue el BMP).
2. Copie el BMP en `/tagtinker/dropped/` de la tarjeta SD (FAT32, SanDisk ≤ 32 GB recomendada por
   LilyGo; la carpeta se crea en el primer acceso).
3. En el T-Embed:
   - **Gestión de tags**: guardar hasta 5 perfiles, elegir el perfil activo, añadir un código de
     barras (1 letra + 16 dígitos), renombrar o borrar un perfil. Los perfiles se conservan en la
     memoria NVS.
   - **Enviar imagen BMP** → elija el archivo → elija el Tag (se omite si solo tiene uno) → página (0-7) → clic para enviar.
   - **Crear contenido → Código QR**: una lista con *Nuevo código QR*, un código de demostración
     (lleva a este proyecto) y hasta 8 códigos guardados. Escriba un texto o un enlace con el
     teclado (hasta 100 caracteres; la tecla de abajo a la derecha alterna entre mayúsculas y
     minúsculas), compruebe la vista previa y pulse para las acciones: enviar, guardar, editar el
     texto, borrar. Al enviar, elija el Tag y la página; el código se dibuja en negro sobre
     blanco, lo más grande que permite ese tag, con al menos 2 píxeles por módulo. Un texto
     demasiado largo para el tag se rechaza.
   - **Ajustes → Opciones LED**:
     - *Color*: 9 colores + «Personalizado» (Rojo/Verde/Azul en pasos de 5). **Vista previa en
       directo**: los LED cambian mientras recorre la lista; pulsación larga = cancelar y restaurar.
     - *Brillo*: 0–100 % (0 % = LED apagados, también durante el envío).
     - *Opciones de efecto*: perfil (fijo, arcoíris animado, pulso, cometa, escáner, respiración,
       con vista previa en directo) y velocidad 1–10.
     - *Carga de LED*: animación durante el envío de una imagen: LED apagados, **parpadeo** mientras el
       tag despierta, **barra** que se enciende LED a LED durante los datos y **3 pulsos** al
       terminar. Color ajustable (verde por defecto), se puede desactivar, con una *Vista previa animación* para verla sin enviar nada.
     Los ajustes se conservan en la memoria NVS. GPIO15 permanece activo porque también alimenta el
     CC1101 y el amplificador de audio.
   - Coloque el LED IR **muy cerca** de la ventana IR del tag. El botón cancela el envío.

Controles: **girar** = elegir / cambiar un valor, **clic** = confirmar, **pulsación larga** = volver.

## Qué está portado / qué no

| Portado | No portado |
|---|---|
| 5 perfiles con nombre, detección de tags (tabla original) | Tags de segmentos (sin imagen) |
| Envío de BMP mono y con color de acento rojo/amarillo (BMP de 1 bit o 2 planos) | SmartTag Color 2.6 (tipo 1626) |
| Compresión auto / sin comprimir / RLE, repetición de tramas | Broadcast (actúa sobre todos los tags al alcance) |
| Redimensionado automático de la imagen al tamaño del tag | Texto, lectura NFC, plugins Wi-Fi |

## Comprobaciones hechas (en PC) y límites

Hecho: las tramas generadas (ping, parámetros, datos, refresco, CRC) se compararon byte a byte con
el código original del Flipper en 6 048 combinaciones (imágenes mono / 2 planos, varios tamaños,
orientaciones de BMP, 3 modos de compresión, 6 modelos, 2 páginas), con decodificación de pulsos
RMT simulados. El código C++ compila sin avisos frente a maquetas de las API de Arduino/RMT/SD/TFT.

**No verificado en el hardware real**: compilación completa con PlatformIO, pantalla, encoder, SD y,
sobre todo, la emisión IR real.

## Si no funciona

- **Pantalla desplazada / colores invertidos**: en `platformio.ini`, quite `-DTFT_INVERSION_ON=1`
  o `-DCGRAM_OFFSET=1`. La orientación se ajusta en *Ajustes*.
- **Encoder al revés**: *Ajustes → Avanzado → Sentido de la rueda*. Si salta varios pasos, cambie
  `LatchMode::TWO03` por `FOUR3` en `input.cpp`.
- **El tag no reacciona**:
  1. *Ajustes → Ajustes de envío → Prueba LED IR (cámara móvil)*: grabe el LED con un móvil, debe verse encendido.
     (Esta prueba demuestra que el LED se enciende, no que la modulación sea fiel.)
  2. Algunos T-Embed CC1101 Plus tienen una emisión IR defectuosa (vea la incidencia n.º 64 del
     repositorio de LilyGo). Pruebe el ejemplo `infrared_send_test` de LilyGo.
  3. **Punto débil conocido**: los tags ESL esperan una portadora de unos **1,25 MHz**. El LED del
     T-Embed está pensado para mandos a 38 kHz; su etapa de control puede ser demasiado lenta o
     débil a esa frecuencia, y su alcance es corto. Pegue el LED al tag o considere un LED IR
     externo rápido (GPIO libre, a cambiar en `board_pins.h`).
- **Error «Imagen demasiado grande»**: en modo sin comprimir, una imagen de 2 planos de 800x480
  supera los 65 535 bytes del campo «tamaño» del protocolo. Use la compresión auto o RLE. (El
  código original trunca ese valor en silencio; este port se niega en lugar de enviar una trama
  corrupta.)

## Idiomas y fuente

Seis idiomas: **inglés** (por defecto), **francés, español, italiano, portugués, alemán**
(Ajustes → Idioma). La interfaz usa las fuentes de píxeles **Spleen** (8x16 para el cuerpo, 6x12
para los pies de página): acentos completos de Latin-1 (é è ê ë à â ç î ï ô ù û ü ñ ã õ ä ö ß ¿ ¡…).
Los caracteres fuera de Latin-1 (`œ`, `’`, `€`, `…`) no se pueden mostrar: los textos los evitan y
una prueba rechaza cualquier carácter ausente de la fuente. La palabra **«Tag»** designa las
etiquetas electrónicas en todos los idiomas.

Para revisar o corregir las traducciones: abra `docs/translations.csv` en una hoja de cálculo (una
fila por texto, una columna por idioma, con el límite de ancho) y traslade las correcciones a
`src/strings.def` (vea `docs/ARCHITECTURE.md`). `tools/export_translations.py` regenera el CSV.

## Vista previa de maquetas PNG (Modo Dev)

> **Modo Dev**: esta herramienta y la prueba de fuentes solo aparecen en **Ajustes → Avanzado** una
> vez activado el Modo Dev. El acceso está oculto (un código especial escrito en el editor de
> códigos de barras en lugar de crear un perfil) y se desactiva desde el mismo menú Avanzado.

Para probar maquetas de interfaz al tamaño real de la pantalla:

1. Cree PNG de **320 × 170 píxeles** (8 bits por canal o menos, sin entrelazado; la transparencia se
   compone sobre fondo negro; los colores se muestran en 65 536 colores).
2. Cópielos en **`/tagtinker/mockups/`** de la tarjeta SD (la carpeta se crea sola).
3. **Ajustes → Avanzado → Vista previa de maqueta PNG** y elija una imagen.

En el visor: **rueda** = imagen siguiente / anterior (orden alfabético), **clic** = recargar el
archivo (útil si acaba de reemplazarlo), **pulsación larga** = salir. No se añade nada sobre la
imagen: ni texto ni indicador de batería. Una imagen más pequeña se centra.

`docs/mockups/` contiene una **plantilla** (zonas de la interfaz, cuadrícula de 10 px) y dos
**ejemplos** dibujados con las fuentes y colores reales. `python3 tools/make_mockup_samples.py` los
regenera.

**Ajustes → Avanzado → Prueba de fuentes** muestra todos los caracteres de las dos fuentes y
textos de ejemplo en el idioma actual, para comprobar el resultado en el dispositivo.

## Archivo de configuración

`/tagtinkerconfig.conf`, **en la raíz de la tarjeta SD**, se gestiona automáticamente:

- **Se crea** en el primer arranque con la tarjeta SD (ajustes, idioma, perfiles).
- **Se lee en cada arranque**: si lo ha modificado (en un PC, por ejemplo), se aplican sus valores.
  No hay que hacer nada en los menús.
- **Siempre al día**: cada cambio hecho en los menús se vuelve a escribir en el archivo.
- **Actualizado por las nuevas versiones**: si una versión añade ajustes, el archivo se reescribe
  con las claves nuevas, **conservando sus valores**. Un archivo escrito por una versión más
  reciente nunca lo sobrescribe una versión más antigua (útil con el Launcher).
- Sin tarjeta SD no cambia nada: los ajustes siguen en la memoria interna (NVS).

Texto legible, una línea `clave=valor`, `#` para un comentario. Las claves son **nombres**
(`led_color=green`), no números: el archivo sigue siendo válido de una versión a otra. Una clave
desconocida o un valor no válido se ignora. La lista de perfiles solo se reemplaza si el archivo
contiene al menos un perfil válido. Ejemplo completo:
[tagtinkerconfig.example.conf](tagtinkerconfig.example.conf).

Valores: números 0-255 / 0-100 / 1-10 según la clave; colores `red green blue cyan magenta yellow
white orange purple custom`; efectos `static rainbow pulse comet scanner breathing`;
`keyboard=azerty|qwerty`; `compression=auto|raw|rle`; `language=en|fr|es|it|pt|de`.

## Notas de hardware

Los 8 LED WS2812 integrados se controlan en GPIO14. Su alimentación compartida GPIO15 permanece
activa para proteger el CC1101 y el amplificador de audio; un brillo del 0 % apaga los píxeles sin
cortar esa alimentación. FastLED usa el canal RMT 0; el emisor IR usa el canal RMT 1. Los tiempos y
datos del protocolo IR no se modifican.

El indicador de batería de la cabecera lee el medidor BQ27220 y el cargador BQ25896 por I2C (solo
lectura). Si los circuitos no responden, no se muestra nada.

## Versionado

El firmware sigue un versionado progresivo: `V1.0`, `V1.1`, `V1.2`, etc. Una corrección o cambio
puntual sin nueva función incrementa el parche, por ejemplo `V1.2.1`.

**La versión se cambia en un solo sitio**: `custom_version` en `platformio.ini`. El código (menú
principal), el nombre del binario y el workflow de GitHub la toman automáticamente. Historial: vea
[CHANGELOG.md](../CHANGELOG.md) (en inglés).

## Desarrollo (VS Code + PlatformIO)

1. Instale [VS Code](https://code.visualstudio.com/) y la extensión **PlatformIO IDE** (se sugiere
   automáticamente al abrir la carpeta). Abra esta carpeta.
2. Compilar: botón ✔ de la barra de PlatformIO, o `pio run -e t-embed-cc1101`.
   Subir: `pio run -e t-embed-cc1101 -t upload`.
3. **Antes de cada commit**, ejecute las comprobaciones en PC (sin hardware, unos segundos):

   ```
   tools/host_tests/run.sh        # pruebas: protocolo, traducciones, perfiles, BMP, teclado, LED, batería
   tools/stubs/check_syntax.sh    # compilación en seco de todos los archivos del firmware
   ```

   También se ejecutan en el workflow de GitHub, antes de compilar el firmware.
4. Organización del código y reglas para añadir una pantalla, un idioma o un ajuste: vea
   [ARCHITECTURE.md](ARCHITECTURE.md) (en inglés). Los commits siguen Conventional Commits.

## Licencia y créditos

GPL-3.0 (vea `LICENSE`). Código del protocolo (`src/tagtinker_proto.*`) tomado de TagTinker
(i12bp8). Investigación del protocolo: furrtek. Patillaje: repositorio oficial LilyGo
T-Embed-CC1101. Fuentes: Spleen (BSD-2-Clause), decodificador PNG: PNGdec (Apache-2.0). Detalles en
`THIRD_PARTY.md`.
