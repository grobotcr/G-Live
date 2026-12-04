# Investigación inicial de la serie CLA — 13 octubre 2026

No se encontró una publicación oficial del código fuente de CLA Vocals,
CLA Drums, CLA Guitars o CLA Bass. Esto describe el resultado de la búsqueda,
no demuestra que sea imposible obtenerlo mediante un acuerdo con Waves.
Los enlaces de código abierto de Waves corresponden a otros componentes/productos;
no deben confundirse con el motor DSP de CLA.

La documentación oficial describe controles y comportamiento a nivel de usuario,
pero no basta para conocer los coeficientes, modelos internos ni cadenas exactas.
Un archivo DLL/VST3 es software compilado; subirlo no equivale a aportar su código fuente.

## CLA Vocals, confirmado por la página oficial

Incluye graves, agudos, compresión, reverb, delay y modulación de tono para
chorus/doblado, con tres variantes por procesador. El delay ofrece divisiones
de tempo. La recreación original necesita estudiar por separado esas variantes.

La versión 0.2 de Refugio Suite añade seis secciones funcionales con Off y tres
variantes propias, delay al tempo y doblado modulado. Su Carácter es un control
extra de color y sibilancia. No debe describirse como emulación sonora validada.

## Método de comparación propuesto

1. Grabar una pista seca WAV, preferiblemente 24 bits, y conservarla sin normalizar.
2. Exportar desde CLA la misma selección con todos los módulos desactivados.
3. Exportar con un solo módulo activo, anotando variante y posición del control.
4. Conservar frecuencia de muestreo, tempo y cualquier ganancia de entrada/salida.
5. Añadir silencio al final para conservar colas de reverb/delay.
6. Comparar respuesta espectral, dinámica, distorsión, estéreo y tiempos; igualar
   nivel para las comparaciones auditivas, conservando también archivos originales.

Material útil: presets exportados, capturas completas de interfaz, versión instalada,
audios secos/procesados y ejemplos de sonido que el usuario desea conseguir.

## Fuentes primarias

- https://www.waves.com/plugins/cla-vocals
- https://assets.wavescdn.com/pdf/plugins/cla-vocals.pdf
- https://www.waves.com/plugins/cla-drums
- https://www.waves.com/plugins/cla-guitars
- https://www.waves.com/plugins/cla-bass
- https://www.waves.com/legal
