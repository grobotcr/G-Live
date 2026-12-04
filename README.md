# G-LIVE 0.5 — Windows x64 VST3

![Logo de G-LIVE](Assets/g-live-logo.svg)

Suite original de cuatro módulos, inspirada en el flujo de un multiefecto de
mezcla. No contiene código, gráficos, presets ni binarios de Waves. No es una
emulación sonora validada de CLA ni una reproducción de sus circuitos internos.

## Módulos

| Módulo | Funciones |
|---|---|
| Voz | Graves, agudos, compresión, carácter/sibilancia, reverb, delay al tempo, doblado |
| Batería | Bombo, caja, toms, overheads, room y campana/platos; EQ, compresión, puerta suave/firme, pegada, reverb, polaridad; delay para campana/platos |
| Guitarra | Limpio, crunch y pesado; amplificación DI opcional con saturación y filtro de cabina propio; EQ, compresión, distorsión, reverb, delay, doblado |
| Bajo | EQ, compresión, refuerzo grave/cuerpo/octava/mezcla, distorsión cálida/asimétrica/fuzz, chorus y flanger |

Todos los módulos tienen Entrada, Mezcla, Salida y Bypass. Las variantes se
seleccionan junto al control y pueden apagarse. Los controles de otros módulos
no se aplican cuando no corresponden. Los efectos inicialmente están a cero.
**Punto de partida** carga un ajuste inicial para el módulo y la pieza o estilo
seleccionados; cambia controles y deja Salida en -3 dB.

## Presets de voz y batería

Incluye 26 presets originales: diez de voz y dieciséis de batería. Elegirlos en
el selector PRESET los carga; Cargar restaura el ajuste elegido. El asterisco
indica cambios manuales. El nombre y los valores ajustados se conservan al
guardar la sesión del DAW; reabrir una sesión no vuelve a aplicar el preset.
Entrada, Salida, polaridad y Bypass permanecen como los haya definido el usuario.

Voz: Natural, Principal en vivo, Grave con claridad, Brillante suavizada,
Adoración íntima, Adoración amplia, Pop presente, Coros suaves,
Predicación/hablada y Seca controlada.

Batería: Bombo Natural/Profundo/Definido; Caja Natural/Presente/Balada;
Toms Naturales/Rock; Overheads Naturales/Platos suaves; Room Natural/Paralelo;
Campana Secos/Rítmica; Batería completa Natural/Paralela.

Son puntos de partida adaptados a las macros de G-LIVE, no presets creados o
avalados por los ingenieros citados. Los porcentajes de Compresión combinan
umbral y relación; no equivalen directamente a una relación fija de otro plugin.
Puerta depende del nivel de grabación y requiere ajuste para no cortar golpes.
En voz empieza con compresión moderada y escucha en contexto; compara volúmenes
similares. Reducir efectos si dificultan entender palabras o distinguir ataques.

## Uso

Extraer el paquete binario completo y ejecutar `Instalar.cmd`. Instala para el
usuario actual en `%LOCALAPPDATA%\Programs\Common\VST3`. Volver a escanear en
el DAW y buscar **G-LIVE**. Si el host no revisa esa carpeta, añadirla a las rutas
de VST3 o copiar la carpeta completa `G-LIVE.vst3` a
`C:\Program Files\Common Files\VST3` con permisos de administrador.

G-LIVE conserva la identidad VST3 y los parámetros de GASUITE 0.4 y RSUITE 0.3.
La instalación guarda esas versiones en una carpeta de respaldo fuera de las
rutas de escaneo antes de instalar G-LIVE. Cierra el DAW para actualizar.
Refugio Suite 0.2 conserva su identidad anterior independiente.

## Recomendaciones

- Batería: escoger la pieza antes de cargar Punto de partida. Subir Puerta aumenta
  el umbral. Pegada positiva realza ataques; negativa los suaviza. Polaridad invierte
  la señal de entrada. Campana/platos ofrece delay en lugar de puerta.
- Guitarra: activar Amplificar DI para señal directa. Desactivarlo si la grabación
  ya tiene amplificador o simulación. Los modelos son propios y básicos, con un
  filtro de cabina; no representan amplificadores específicos ni usan IRs.
- Bajo: Octava funciona mejor con una línea monofónica limpia. No es un afinador
  ni un seguimiento polifónico de notas. Chorus/flanger añade modulación.
- Voz: Doblado es chorus; no corrige afinación. El módulo de voz mantiene sus
  procesos de 0.2.
- No hay limitador automático ni compensación automática de ganancia. Reducir
  Salida cuando supere 0 dBFS. La distorsión no incorpora sobremuestreo completo;
  puede generar aliasing. Cambios de variante pueden producir transitorios.

## Compilación

CMake 3.22+, Git y Visual Studio con herramientas C++ x64 y Windows SDK.
`build-windows.ps1` detecta Visual Studio 2022 o 2026. Descarga JUCE 8.0.6 desde
su repositorio oficial. Se puede usar `-DREFUGIO_JUCE_PATH=RUTA` para una copia local.
El target interno se llama RefugioSuite; el producto generado se llama G-LIVE.
El logotipo vectorial se encuentra en `Assets/g-live-logo.svg`.

Pruebas sin JUCE:
`g++ -std=c++17 -O2 -I Source tests/DSPTests.cpp -o dsp-tests`

## Licencias

Los archivos originales están bajo MIT (LICENSE). JUCE conserva su licencia
propia y se obtiene desde https://github.com/juce-framework/JUCE/tree/8.0.6.
El binario combinado de este prototipo se entrega bajo AGPL-3.0; se incluyen los
archivos fuente originales y la licencia de JUCE. En la PC de compilación también
se conserva la fuente completa descargada de JUCE. Revisar los términos de JUCE
si se decide distribuir una edición cerrada/comercial.

Consultar VALIDACION.txt y los registros de pluginval incluidos para el estado
concreto de la compilación y pruebas. No se afirma compatibilidad con todos los DAWs.
