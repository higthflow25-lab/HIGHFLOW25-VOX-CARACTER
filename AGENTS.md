# HIGHFLOW25 VOX CARÁCTER v0.1.0 — Especificación del Proyecto

## Identidad
- **Plugin:** HIGHFLOW25 VOX CARÁCTER
- **Subtítulo:** EXCITADOR DE ARMÓNICOS + DOUBLER
- **Versión:** 0.1.0
- **Formato:** VST3 para Windows (64-bit), usado en FL Studio.
- **Stack:** JUCE 8 + C++20 + CMake + GitHub Actions (`pluginval` + ZIP).
- **Idioma de interfaz:** Español.
- **Firma visual:** Panel negro cepillado, morado neón, tornillos en las 4 esquinas, logo HF inclinado con línea ondulada morada debajo, `HIGHFLOW25` al lado con `25` en morado, nombre grande `VOX CARÁCTER`, `POWER` grande con luz morada, abajo `Designed & Developed by HIGHFLOW25`, versión `v0.1.0` visible, ventana redimensionable que recuerda su tamaño.

## Cadena y Regla de Oro (Canal Paralelo)
- Posición en cadena vocal: después de VOX-73 y VOX BALANCE, antes de VOZ SPACE.
- **Canal seco intacto:** La voz principal pasa 100% limpia por el canal seco (sin distorsión, saturación, EQ ni desplazamiento).
- **Canales paralelos:** BRILLO y DOBLE procesan únicamente copias paralelas y se suman por debajo de la voz seca.
- **Compensación de latencia:** Delay exacto en el canal seco igualando la latencia total de los buses paralelos (oversampling + lookahead).
- **Prueba nula obligatoria:** Con `BRILLO MIX = 0%` y `DOBLE MIX = 0%`, la salida debe ser idéntica muestra por muestra a la entrada (`Tests/NullTest.cpp`).
- **Controles globales:** `POWER`, `SOLO EFECTO`, `SALIDA` (dB), medidor LED vertical morado (-48 a 0 dB) con LED rojo `CLIP`, presets (`Voz Principal`, `Suave`, `Coro Grande`, `Perreo`, `En Vivo`), botón `GUARDAR`, botón `A/B`.

## Secciones
1. **BRILLO (Excitador de armónicos):**
   - Encendido independiente.
   - `CANTIDAD` (0–100%), `FRECUENCIA` (3–10 kHz), `MIX` (0–100%).
   - Carácter (3 botones): `CÁLIDO` (armónico par), `BRILLANTE` (aire arriba), `CONSOLA`.
   - `DINÁMICO` activable (más armónicos en pasajes suaves, se calma en picos/S).
   - Oversampling interno anti-aliasing.
2. **DOBLE (Doubler ADT + flanger controlado):**
   - Encendido independiente.
   - Micro-desafinación L/R, retraso 10–30 ms tipo ADT.
   - `GROSOR`, `ANCHO`, `METAL` (0–100%), `MIX` (0–100%).
   - `MONO SEGURO` activable.