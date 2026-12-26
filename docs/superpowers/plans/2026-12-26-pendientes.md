# Akatsuki Blitzkampf: lo que falta para terminarlo

**Fecha:** 2026-12-26. Los requisitos de entrega son los de la "Definition of done" de `../naomi2dreamcast/docs/kb/port-playbook.md`.

## Dónde estamos

**Funciona en consola** (operador, 2026-12-26: "el akatsuki funciono hermoso", con video; GDEMU 5.15.0, openMenu 1.7.3, VGA). Es un CDI con menú previo, ajustes del juego y
botones configurables. Falta saber qué modos y cuánto rato se probaron.

## 1. Probar en consola (sin programar)

- [ ] Partida arcade completa hasta el final.
- [ ] Versus con dos mandos, práctica y continuar.
- [ ] Sonido y música durante un rato largo: cortes, ruidos, voces.
- [ ] Tiempos de carga entre combates: anotar parones.
- [ ] Menú previo: cambiar ajustes y botones, y ver que se aplican.
- [ ] Reinicio con A+B+X+Y+Start.
- [ ] Cable de TV o compuesto (solo se ha visto en VGA).
- [ ] GDI en GDEMU (nunca probado en consola con el arreglo de caché).
- [ ] Dejarlo una hora en demo o jugando, sin cuelgues.
- [ ] Probadores: CD-R en una consola sin ODE, y arcade stick real.

## 2. Programar

- [ ] Guardar ajustes y botones. Hoy se pierden al apagar y el port no escribe en la VMU. **Decisión pendiente:** guardarlos o dejarlo así.
- [ ] Precarga de datos (*prefetch*), solo si en el punto 1 se notan cargas.
- [ ] DreamShell (SD por puerto serie): la definición de terminado lo exige; necesita reservar memoria y el driver GD de doble vía. **Decisión pendiente:** incluirlo o no.
- [ ] Vuelta al menú previo sin reiniciar la consola (opcional).
- [ ] Llevar a `scripts/` la prueba con caché emulada (hoy son scripts locales en `captures/`), para que cada disco pase por ella (`docs/kb/tooling.md`).

## 3. Entrega

- [ ] Tripwires de VMU y flash (playbook, fase 6): el juego no debe escribir en ellas.
- [ ] Comprobar que la versión final no lleva depuración (`BOOT_DEBUG`, puerto serie, menús automáticos).
- [ ] Paquetes `[GDI]` y `[CDI]`, y todos los caminos de arranque probados en ese mismo candidato, con fecha, equipo y md5.
- [ ] Actualizar `00-status.md` y `phase4-conversion.md`; unir la rama `phase2-analysis` a `main`.

## Para retomar

Empezar por el punto 1 y anotar aquí lo que falle. Disco: `build/cdi/disc.cdi` (md5 `295df0462acd2211b957e4c31040fe00`).
Para reconstruirlo, los comandos de `scripts/build_hw.sh` y del `Makefile` (objetivos `cdi` y `gdi`).
