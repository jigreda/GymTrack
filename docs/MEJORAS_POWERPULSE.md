# Mejoras PowerPulse — rutinas y progreso

**Fecha:** 2026-11-28  
**Rama:** `feature/redesign-powerpulse`  
**Remote:** `https://github.com/jigreda/GymTrack.git`  
**Base de trabajo inicial:** `7a7b071`  
**Merge local autorizado:** `dc5d80a Merge branch 'main' into feature/redesign-powerpulse`  
**Push / PR / merge hacia `main`: NO** (sin autorización)

---

## 1. Diagnóstico inicial

Antes de modificar el código se verificaron remote, `git status`, `git fetch origin` y la relación entre ramas:

- `feature/redesign-powerpulse` estaba exactamente en `7a7b071`, sin divergencia con `origin/feature/redesign-powerpulse`.
- La rama era **antecesora de `main`** y estaba 15 commits detrás: contenía solo la maqueta visual inicial (`styles/theme.qss`, componentes y pantallas demo), sin `src/core`, `src/persistence`, `src/services` ni `tests/`.
- Los datos eran fijos/ficticios y varios botones mostraban avisos de “pendiente de implementación”.
- `origin/main` estaba en `edef97a` (merge de PR #3), con el mismo árbol que el `main` local `2070135`.

Las mejoras J1–J6 y D1–D6 requieren SQLite real, `GymSession`, repositorios y tests. Por ello se pidió autorización para traer `main` a la rama de trabajo. El usuario autorizó **merge local**. Se ejecutó `git merge --no-ff origin/main` dentro de `feature/redesign-powerpulse`, sin tocar `main` y sin push.

No se creó otra rama, no se usaron comandos destructivos ni identidades ajenas, y no se modificó el módulo de ejercicios de Wilber.

---

## 2. Alcance implementado

### 2.1 QSS compartido y consistencia visual

Archivos: `styles/theme.qss`, `src/components/Theme.{h,cpp}`.

- Paleta negra/roja conservada (`#E71932`, `#FF243D`, fondos `#080808`/`#141414`).
- Estados `hover`, `pressed`, `disabled`, `checked:pressed` y `selection` unificados para botones primarios, ghost, danger, link, nav y acciones de tabla.
- Estilos añadidos para `QMenu`, `QCalendarWidget`, `QCheckBox`, `QRadioButton` y `QToolButton`.
- Rejilla duplicada de tablas corregida: `configureTable()` usa `setShowGrid(false)` y el separador lo dibuja el QSS.
- Nuevos estilos para estados vacíos, indicador de guardado automático, tarjetas informativas y comparación (`trend=up/down/flat`).
- Estilos inline duplicados eliminados en C++; se usa el QSS centralizado.
- Helper compartido `theme::makeWorkoutActions()` para detalle/editar/eliminar por entrenamiento.

### 2.2 `WorkoutDialog`

Archivos: `src/progreso/WorkoutDialog.{h,cpp}`.

- Rediseño con cabecera, secciones, tarjetas de objetivo/historial, campos numéricos, tabla, resumen dinámico y botones fijos fuera del área desplazable.
- Diálogo centrado respecto al padre, `resize(860,720)`, `minimumSize(720,560)`, sin posiciones absolutas.
- Tabla `workoutSets` con acciones por fila y estado vacío “Aún no has registrado series”.
- Guardar deshabilitado hasta tener al menos una serie válida; validación de números de serie duplicados por ejercicio.
- Resumen calculado desde la tabla: ejercicios, series y volumen (`kg × reps`).
- ObjectNames y orden de creación de los dos `QComboBox` preservados para los tests existentes.
- Funcionalidad previa conservada: edición, rutinas archivadas, ejercicios históricos, notas y persistencia vía `upsertWorkout()`.

### 2.3 Progreso (J1–J6)

Archivos: `src/services/ProgressStatistics.{h,cpp}`, `src/progreso/ProgresoWidget.{h,cpp}`, `src/progreso/WorkoutDialog.cpp`.

| Mejora | Implementación |
|---|---|
| J1 | Objetivo real de la rutina (series/reps/kg) en `workoutTarget`; reps y peso son sugerencias iniciales y no modifican la rutina. |
| J2 | Última sesión real del ejercicio (fecha, series, reps, pesos y máximo) en `workoutPrevious`; texto exacto “Todavía no tienes registros para este ejercicio”; excluye el entrenamiento en edición. |
| J3 | Historial agrupado: una fila por entrenamiento, detalle desplegable por serie y acciones solo a nivel de sesión. |
| J4 | Chips “7 días / 30 días / Todo / Personalizado”, filtro por rutina, filtros por ejercicio/fechas y botón “Limpiar filtros”. Todas las vistas usan el mismo conjunto filtrado. |
| J5 | Comparación del peso máximo del borrador contra la sesión anterior: `+X kg`, `-X kg`, “Peso sin cambios”, “Sin registros anteriores” y nota neutral “Una variación no implica pérdida de fuerza”. Sin series muestra “Agrega una serie para comparar”. |
| J6 | Formato sin ceros innecesarios, récords con reps, etiquetas `dd/MM`, estados vacíos y aclaración de carga externa/sin 1RM. |

Helpers nuevos en `ProgressStatistics`: `formatKg`, `formatVolume`, `workoutVolumeGramReps`, `maximumWeightForExercise`, `previousSessionForExercise`; `ProgressFilter` acepta `routineId` y `PersonalRecord` conserva `reps`.

### 2.4 Rutinas (D1–D6)

Archivos: `src/core/RoutineModels.{h,cpp}`, `src/rutinas/RutinasWidget.{h,cpp}`, `src/rutinas/RoutineDialogs.{h,cpp}`.

| Mejora | Implementación |
|---|---|
| D1 | `RoutineBuilder::duplicateRoutine()`: nuevo UUID, sufijo ` (copia)` / ` (copia 2)` y copia independiente; el botón “Duplicar rutina” selecciona la copia. |
| D2 | `RoutineBuilder::moveExercise()` y botones “Subir/Bajar”; el orden se persiste y la selección se mantiene por `exerciseId`. |
| D3 | Búsqueda por nombre y chips “Todas/Push/Pull/Legs/Mixtas” usando las categorías reales de los ejercicios. |
| D4 | Tarjetas con `categoría · N ej. · S series` y descripción recortada; tooltip con descripción completa. |
| D5 | Selección persistente por ID de rutina y ejercicio; “Guardar cambios” sustituido por `autoSaveIndicator`; sin confirmaciones falsas. |
| D6 | Validaciones de parámetros y operaciones seguras con rutinas vacías/de un solo ejercicio. |

Helpers nuevos: `isMixedRoutine()` y `summarizeRoutine()` (calculan la categoría desde los ejercicios reales).

---

## 3. Archivos modificados

```text
styles/theme.qss
src/components/Theme.h
src/components/Theme.cpp
src/core/RoutineModels.h
src/core/RoutineModels.cpp
src/progreso/WorkoutDialog.h
src/progreso/WorkoutDialog.cpp
src/progreso/ProgresoWidget.h
src/progreso/ProgresoWidget.cpp
src/rutinas/RutinasWidget.h
src/rutinas/RutinasWidget.cpp
src/rutinas/RoutineDialogs.h
src/rutinas/RoutineDialogs.cpp
src/services/ProgressStatistics.h
src/services/ProgressStatistics.cpp
tests/CMakeLists.txt
tests/tst_ui_compat.cpp
tests/tst_persistenceflow.cpp
tests/tst_powerpulse.cpp (nuevo)
docs/MEJORAS_POWERPULSE.md (nuevo)
docs/screenshots/rutinas.png (nuevo)
docs/screenshots/progreso.png (nuevo)
docs/screenshots/workout-dialog.png (nuevo)
```

Diff total desde el merge base local `dc5d80a`, antes del commit de documentación: **22 archivos, +2276 / −221**.

---

## 4. Base de datos

- **No hay cambios de esquema ni migraciones nuevas.**
- No se crearon tablas, columnas ni índices; no se alteraron datos reales.
- Se reutilizan `upsertRoutine`, `upsertWorkout`, `removeWorkout` y el orden persistente existente de `routine_exercises`.
- Archivar una rutina conserva los entrenamientos históricos (comportamiento previo de `GymSession::removeRoutine`).
- Las pruebas que escriben SQLite usan `:memory:` o `QTemporaryDir`; la persistencia de copia/reorden se verifica abriendo y cerrando una base temporal.
- El ejecutable de verificación visual se lanzó con `LOCALAPPDATA`/`APPDATA` apuntando a un directorio temporal aislado.

---

## 5. Build y tests

### Baseline

- Directorio: `build-redesign`
- CMake/Ninja + Qt 6.12.0 MinGW, C++17, `BUILD_TESTING=ON`
- Compilación: **81/81 targets**
- CTest: **7/7**
- `git diff --check`: limpio

### Final

- Directorio: `build-final-powerpulse`
- Compilación limpia: **87/87 targets**
- CTest: **8/8**

```text
1/8 tst_exercisecatalog ......... Passed
2/8 tst_routineselection ........ Passed
3/8 tst_tutorial ................ Passed
4/8 tst_ui_compat ............... Passed
5/8 tst_database ................ Passed
6/8 tst_progressstatistics ...... Passed
7/8 tst_persistenceflow ......... Passed
8/8 tst_powerpulse .............. Passed

100% tests passed, 0 tests failed
```

### `tst_powerpulse`

13 funciones normales + 1 función de captura opcional (activa solo con `GYMTRACK_CAPTURE_DIR`): **14/14 PASS** al generar capturas.

Cobertura: copia independiente de rutinas, reorden con límites, resumen mixto, formato numérico, sesión anterior real con exclusión del workout en edición, filtros combinados, precarga de objetivo/historial, comparación del borrador, historial agrupado/expandible, filtros rápidos, duplicación/reorden en UI con persistencia y capturas offscreen.

### Verificación de ejecutable

- `GymTrack.exe` iniciado desde `build-final-powerpulse`.
- PID `12508`, `HasExited=False`, `Responding=True`.
- Título: `GymTrack · PowerPulse Dashboard`.
- Proceso detenido después de la comprobación.

---

## 6. Capturas

Generadas con `QWidget::grab()` en modo `offscreen`, con datos SQLite temporales:

- `docs/screenshots/rutinas.png`
- `docs/screenshots/progreso.png`
- `docs/screenshots/workout-dialog.png`

Nota: el entorno permitió generar los PNG y el test de captura pasó, pero la herramienta de lectura de imágenes no permitió inspeccionar visualmente su contenido. No se afirma revisión visual humana de las mismas.

---

## 7. Errores detectados y corregidos

- Rama inicial sin persistencia: resuelta con el merge local autorizado desde `origin/main`.
- `tst_ui_compat` y `tst_persistenceflow` esperaban una fila por serie; se actualizaron al historial agrupado (una fila por entrenamiento).
- `tests/CMakeLists.txt` no registraba el nuevo test por un fallo de persistencia de la herramienta de edición; se corrigió por shell y CTest pasó de 7 a 8 tests.
- Fixtures con `routineId` inexistente rechazados por `WorkoutRepository`: se añadieron rutinas de apoyo temporales.
- Expectativa de volumen corregida a `1460 kg × reps` (`600×8 + 625×8 + 400×12`).
- Comparación J5 mostraba una bajada falsa antes de añadir series: ahora muestra “Agrega una serie para comparar”.
- Estilos inline duplicados eliminados en favor del QSS compartido.

---

## 8. Limitaciones

- No se hicieron aserciones de ratón/teclado sobre la GUI real; la verificación visual es por capturas offscreen y apertura/respuesta del proceso.
- No se hizo push, PR ni merge hacia `main`.
- `origin/feature/redesign-powerpulse` sigue en `7a7b071`; todo el trabajo quedó **local**.
- No se implementaron tareas del módulo de ejercicios (Wilber) ni cambios funcionales allí.
- No se añadieron dependencias, QML, APIs, cloud, autenticación, nutrición ni IA.
- No se calcula 1RM: solo carga externa real y volumen `kg × reps`.
- Advertencia no bloqueante de CMake: `WrapVulkanHeaders` no encontrado (Qt opcional, sin impacto en build/tests).

---

## 9. Commits locales generados

```text
dc5d80a Merge branch 'main' into feature/redesign-powerpulse   (autorizado)
4e9ce70 fix(ui): corregir estilos de controles Qt
82f94fe refactor(progreso): centralizar metricas y formato
c0f6435 fix(ui): unificar botones y estados de formularios
86d7c8a feat(progreso): redisenar registro y comparar sesiones
882081f feat(progreso): agrupar historial y mejorar filtros
ed09db7 feat(rutinas): duplicar, reordenar y filtrar
b7700ab test: ajustar expectativas de historial agrupado
49a89fb test(powerpulse): anadir regresiones funcionales y capturas
```

El commit de este documento se añade al cerrar la entrega y se reporta en el mensaje final.

---

## 10. Estado final de Git

- Rama activa: `feature/redesign-powerpulse`
- HEAD antes del commit de documentación: `49a89fb`
- Working tree: limpio antes de crear este documento
- `git diff --check`: limpio
- La rama está **ahead 27** respecto a `origin/feature/redesign-powerpulse` (historia local de `main` incorporada con autorización + cambios de esta tarea).
- `main` local permanece en `2070135` y no fue modificado; está `behind 1` respecto a `origin/main` (`edef97a`), sin push.
- Sin push, sin PR y sin merge en `main`.
