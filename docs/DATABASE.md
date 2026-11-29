# Persistencia de GymTrack

## Decisiones

- SQLite con `QSQLITE` y consultas preparadas, sin servicios externos.
- Una conexión con nombre único por `Database`, restringida al hilo creador.
- `PRAGMA foreign_keys=ON` en cada conexión; espera de bloqueo de hasta 5 segundos.
- Perfil local fijo `users.id=1`. El diseño no ofrece todavía multiusuario.
- Pesos realizados en **gramos enteros**, visualizados en kg sin ceros finales
  innecesarios mediante `ProgressStatistics::formatKg()` (conservando la precisión
  interna en gramos). Los modelos existentes de objetivos usan `double` y se
  convierten a gramos al guardar, después de validar valores finitos y el
  intervalo admitido.
- Fechas de entrenamiento civiles ISO `yyyy-MM-dd`, sin conversión de zona horaria.
- Caché compartida de lectura en `GymSession`; las vistas no ejecutan SQL.
- Preferencias del tutorial en `QSettings`, independientes del historial.

## Relaciones

```text
users 1 ─── N routines 1 ─── N routine_exercises N ─── 1 exercises
  │
  └─────── N workouts 1 ─── N workout_exercises N ─── 1 exercises
                 │                    │
                 └── rutina opcional  └── 1 ─── N workout_sets
```

| Tabla | Identidad y contenido |
|---|---|
| `users` | ID entero fijo y nombre no vacío. |
| `exercises` | ID textual estable, nombre, grupo muscular, categoría, descripción y archivado. |
| `routines` | ID textual, usuario, nombre, descripción, categoría y archivado. |
| `routine_exercises` | Clave `(routine_id, exercise_id)`; posición, series, repeticiones y gramos objetivo. |
| `workouts` | ID textual, usuario, fecha, rutina opcional, nombre histórico y notas. |
| `workout_exercises` | ID textual, entrenamiento, ejercicio, nombre histórico y posición. |
| `workout_sets` | Clave `(workout_exercise_id, set_number)`; repeticiones y gramos realizados. |
| `app_metadata` | Marcadores de inicialización, actualmente `exercise_seed`. |

Los IDs de las entidades nuevas son UUID generados en C++. Los ejercicios
iniciales conservan sus IDs históricos para mantener compatibilidad con las
plantillas. El grupo muscular usa los valores estables de `MuscleGroup`
(`Chest=1` … `Core=11`); `All=0` es solo un filtro y no se almacena.
Las categorías se almacenan como `push`, `pull`, `legs` y, en rutinas, `fullbody`.
No reordenar estos valores sin una migración.

### Restricciones

- Nombres no vacíos; claves foráneas hacia entidades existentes.
- Posición no negativa y única dentro de cada rutina/entrenamiento.
- Un ejercicio solo aparece una vez en cada rutina/entrenamiento.
- Objetivos: 1–10 series, 1–50 repeticiones y 0–500 kg.
- Registro: números de serie 1–100, 1–1000 repeticiones y 0–500 kg.
- El número de serie es único dentro del ejercicio del entrenamiento.
- Un entrenamiento guardado debe tener ejercicios y cada ejercicio al menos
  una serie; esta regla se comprueba en el repositorio.
- Una rutina puede estar vacía; su categoría nunca agrega ejercicios.
- Un ejercicio nuevo debe pertenecer a la rutina elegida, salvo entrenamiento libre.
- No se agregan ejercicios archivados a rutinas/entrenamientos nuevos. Sí se
  conservan referencias anteriores y se permite editar sus valores históricos.

Los índices cubren `(user_id, date)` en entrenamientos y `exercise_id` en sus
ejercicios. Actualmente se carga el historial local completo y las estadísticas
se calculan en C++; si crece considerablemente, se podrá paginar/agregar en SQL
sin cambiar el modelo de datos.

## Integridad histórica

La rutina es una **plantilla**, no el historial:

- Los objetivos de `routine_exercises` nunca se usan para fabricar series realizadas.
- El registro toma los nombres actuales del catálogo/rutina, no nombres
  suministrados por el formulario.
- `routine_name` y `exercise_name` son instantáneas. Renombrar o archivar no las
  modifica; editar un entrenamiento existente tampoco las actualiza.
- Cambiar ejercicios o parámetros de una rutina no modifica entrenamientos pasados.
- Ejercicios y rutinas se archivan, conservando sus filas y referencias.
- No se puede cambiar la categoría de un ejercicio si deja incompatibles rutinas
  PPL activas que lo contienen. Hay que retirarlo de esas rutinas primero.
- Eliminar un entrenamiento sí es definitivo: sus ejercicios y series se
  eliminan por `ON DELETE CASCADE`, previa confirmación en la interfaz.

Editar un entrenamiento conserva su rutina original. Los ejercicios históricos
siguen siendo editables aunque se hayan archivado o retirado de esa rutina.

## Transacciones y errores

`Transaction` inicia una transacción; cualquier salida sin `commit()` provoca
rollback. Guardar una rutina o entrenamiento reemplaza todos sus elementos
dentro de esa misma transacción: nunca se conserva solo una parte.

Los errores SQL se propagan al servicio/fachada. `GymSession` conserva la caché
anterior, devuelve `false`, guarda `lastError()` y emite `operationFailed`;
no emite señales de datos modificados ante un fallo de escritura. Los formularios
de ejercicio y entrenamiento permanecen abiertos si no consiguen guardar.

No hay recuperación destructiva automática. Si la apertura o migración falla,
se informa al usuario y no se inicia la interfaz con datos de reemplazo.

## Inicialización y migraciones

La versión actual es **1**, guardada mediante `PRAGMA user_version`.

1. Abrir conexión y activar claves foráneas.
2. Iniciar transacción y leer versión.
3. Si es `0`, crear el esquema, perfil local y versión `1` atómicamente.
4. Si es `1`, no volver a crear tablas.
5. Si es superior a la soportada, rechazar la apertura sin modificar datos.
6. Inicializar el catálogo en otra transacción solo si falta `exercise_seed`.

El catálogo se inserta una sola vez. Reiniciar no restaura nombres editados ni
reactiva ejercicios archivados. Las plantillas de rutinas se importan únicamente
por petición explícita, con IDs nuevos. Importarlas otra vez agrega otras copias.
No se insertan entrenamientos demostrativos.

Para añadir una versión:

1. Respaldar la base cerrada antes de distribuir la actualización.
2. Agregar la transformación incremental en `Database::migrate()`.
3. Aplicar las transformaciones pendientes en orden y actualizar `user_version`
   solo dentro de la misma transacción.
4. Probar migración desde cada versión soportada, reapertura idempotente,
   preservación del historial y rollback forzado.

No cambiar silenciosamente el SQL de una versión ya distribuida: una base
existente no lo volverá a ejecutar. No se soportan descensos de versión.

## Definición de métricas

Los filtros de fechas son inclusivos y pueden combinarse con `routineId`
(rutina específica o entrenamiento libre) y con `exerciseId`. Al elegir un
ejercicio, se incluyen únicamente sus series y se cuenta una sola vez cada
sesión que lo contenga.

- **Entrenamientos:** cantidad de sesiones, no cantidad de series.
- **Días entrenados:** cantidad de fechas distintas con sesiones.
- **Frecuencia:** sesiones por fecha; dos sesiones en un día cuentan como dos.
- **Peso máximo:** mayor peso externo realizado, sin estimación de 1RM.
- **Volumen:** suma de `repeticiones × gramos / 1000`, en kg × repeticiones
  (`workoutVolumeGramReps` y `formatVolume`).
- **Récord por ejercicio:** mayor peso realizado en el período junto con las
  repeticiones de esa serie (`PersonalRecord::reps`); ante empate se muestra la
  fecha más antigua con ese peso.
- **Sesión anterior por ejercicio:** `previousSessionForExercise` consulta la
  última sesión real registrada del ejercicio excluyendo el entrenamiento en
  edición.
- **Rutina más utilizada:** sesiones agrupadas por ID de rutina; ante empate
  se selecciona determinísticamente por ID. Los entrenamientos libres forman
  un grupo separado.
- **Gráfico general:** volumen total por fecha registrada.
- **Gráfico de un ejercicio:** máximo peso realizado por fecha registrada.

Los puntos del eje horizontal son fechas registradas igualmente espaciadas,
no una escala temporal continua. No se inventan valores para días sin sesiones.
Sin registros se muestran estados vacíos. Un peso de cero es válido (p. ej.,
ejercicio sin carga externa); no se estima el peso corporal ni la asistencia.

## Respaldo y limitaciones

La aplicación expone **Respaldar datos** en la interfaz (`Database::backupTo` →
`GymSession::backupDatabase`), que ejecuta `VACUUM INTO` hacia un archivo
temporal en el directorio destino y lo renombra al completar, creando una copia
compactada y consistente en caliente sin sobrescribir la base activa.

Para restaurar una copia, cerrar todas las instancias de GymTrack, conservar la
base actual como respaldo previo y reemplazar `gymtrack.sqlite` por la copia.

No hay cifrado ni contraseña; proteger el archivo y sus copias con las
herramientas del sistema. No hay sincronización entre instancias abiertas.
El paquete de Windows debe incluir el plugin QSQLITE del mismo kit de Qt.
