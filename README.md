# GymTrack — PowerPulse Dashboard

Aplicación de escritorio en **C++17 y Qt 6 Widgets** para organizar rutinas,
registrar entrenamientos y consultar el progreso real de un perfil local.

## Estado actual

- Catálogo inicial de ejercicios clasificados en Push/Pull/Legs.
- Alta, edición, búsqueda, filtros y archivado de ejercicios.
- Creación y edición de rutinas con selección manual de ejercicios.
- Objetivos de series, repeticiones y peso independientes del entrenamiento realizado.
- Registro de varios ejercicios y series por entrenamiento; edición y eliminación del historial.
- Persistencia local con **SQLite mediante Qt SQL**, sin servidor.
- Estadísticas, récords y gráficos derivados del historial, sin entrenamientos ficticios.
- Tutorial de bienvenida con preferencias independientes en `QSettings`.

Una instalación nueva contiene el catálogo inicial, pero **cero rutinas y cero
entrenamientos**. Desde Rutinas se pueden importar plantillas editables de Push,
Pull, Legs y Full Body. Importarlas nunca genera progreso ficticio.

## Requisitos

- CMake 3.20 o superior y compilador C++17.
- Qt 6 con los módulos `Core`, `Gui`, `Widgets`, `Svg`, `SvgWidgets` y **`Sql`**.
- Controlador **QSQLITE** del mismo kit de Qt.
- Módulo `Test` para compilar las pruebas (habilitadas por defecto).

En Windows se puede usar Qt Creator con MinGW-w64 o MSVC. Todos los componentes
de Qt deben corresponder al mismo kit y arquitectura.

### Compilación

Desde Qt Creator: abrir `CMakeLists.txt`, seleccionar el kit, configurar, compilar
y ejecutar.

Con CMake:

```sh
cmake -S . -B build -DBUILD_TESTING=ON
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

Si CMake no encuentra Qt, indicar el prefijo del kit, por ejemplo en Windows:

```powershell
cmake -S . -B build -G Ninja -DCMAKE_PREFIX_PATH="C:\Qt\6.12.0\mingw_64" -DBUILD_TESTING=ON
cmake --build build
ctest --test-dir build --output-on-failure
.\build\GymTrack.exe
```

Para generadores multiconfiguración, añadir `--config Debug` al build y
`-C Debug` a CTest. Para compilar sin pruebas: `-DBUILD_TESTING=OFF`.

### Distribución en Windows

Ejecutar `windeployqt` del mismo kit sobre el ejecutable distribuido:

```powershell
windeployqt --release .\dist\GymTrack.exe
```

Comprobar que se incluye `sqldrivers/qsqlite.dll` (o su variante Debug) y las
dependencias de Qt SQL. Probar el paquete en una máquina sin el entorno de Qt.
Si el controlador falta o la base no puede abrirse/migrarse, la aplicación
muestra un error y no sustituye los datos por una base vacía.

## Primer entrenamiento

1. En **Ejercicios**, utiliza el catálogo o crea ejercicios personalizados.
2. En **Rutinas**, crea una rutina vacía y selecciona sus ejercicios; también
   puedes importar las plantillas opcionales.
3. En **Progreso**, pulsa **Registrar entrenamiento** y elige rutina o
   **Entrenamiento libre**.
4. Selecciona un ejercicio, introduce número de serie, repeticiones y peso, y
   pulsa **Agregar serie**. Repite para cada serie/ejercicio.
5. Revisa o modifica los valores en la tabla y pulsa **Guardar entrenamiento**.
   Cancelar descarta el borrador; cambiar de rutina pide confirmar su descarte.
6. Consulta Inicio y Progreso. Los filtros por fecha son inclusivos y se pueden
   combinar con un ejercicio, incluidos los archivados.

Cada fila del historial representa una serie. Sus acciones de editar/eliminar
afectan al **entrenamiento completo**, no solo a esa fila. Eliminar requiere
confirmación y elimina permanentemente todas sus series.

## Almacenamiento y respaldo

La base `gymtrack.sqlite` se guarda en:

```cpp
QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation)
```

Con la organización y aplicación actuales, las ubicaciones habituales son:

- Windows: `%LOCALAPPDATA%\GymTrack\GymTrack\gymtrack.sqlite`.
- Linux: `${XDG_DATA_HOME:-~/.local/share}/GymTrack/GymTrack/gymtrack.sqlite`.

No se escribe en el directorio del ejecutable ni en el repositorio. Los archivos
de base de datos están excluidos de Git.

**Respaldo manual:** cerrar todas las instancias de GymTrack y copiar el archivo
a una ubicación segura. Para restaurar, cerrar la aplicación, respaldar la base
actual y reemplazarla por la copia. No copiar una base abierta sin usar la API de
respaldo de SQLite. El tutorial utiliza `QSettings`, no este archivo.

No hay autenticación, cifrado, sincronización ni perfiles seleccionables. El
archivo contiene información personal: protegerlo con los permisos y mecanismos
de seguridad del sistema operativo. No utilizar varias instancias simultáneas:
las vistas mantienen una caché local y no se sincronizan entre procesos.

## Arquitectura

```text
src/
├── core/           Modelos, clasificación, validaciones y fachada GymSession
├── persistence/    Conexión SQLite, migración y repositorios
├── services/       Filtros y cálculo de estadísticas
├── components/     Componentes gráficos reutilizables
├── dashboard/      Resumen, rutinas y récords reales
├── ejercicios/     Catálogo y formularios
├── rutinas/        Constructor y configuración de rutinas
├── progreso/       Registro multiserie, historial y gráficos
└── tutorial/       Guía interactiva
tests/              Pruebas Qt Test, SQL, interfaz y reinicio entre procesos
```

Las pantallas comparten `GymSession`. Las operaciones se confirman en SQLite
antes de actualizar la caché y emitir señales. Cada rutina o entrenamiento se
guarda de forma atómica. El constructor de `GymSession` sin ruta crea una base
SQLite en memoria para pruebas/previsualizaciones; la aplicación utiliza una
ruta persistente explícita.

Detalles del esquema, migraciones y métricas: [docs/DATABASE.md](docs/DATABASE.md).

## Pruebas

CTest ejecuta las pantallas con `QT_QPA_PLATFORM=offscreen`. Las pruebas usan
bases en memoria o directorios temporales; no abren la base personal.

Cobertura:

- Catálogo PPL, selección manual, navegación y tutorial.
- Creación, reapertura, versión del esquema y controlador QSQLITE.
- Rollback de migraciones y escrituras fallidas.
- Restricciones, claves foráneas y borrado en cascada del entrenamiento.
- Preservación del historial al renombrar, editar o archivar.
- Precisión de pesos en gramos, series múltiples y cancelación.
- Métricas con datos conocidos y filtros inclusivos.
- Persistencia tras finalizar un proceso y abrir otro.

Verificado en Linux con Qt 6.12.1, incluyendo AddressSanitizer/UndefinedBehaviorSanitizer
(detección de fugas desactivada en esa ejecución). El despliegue nativo en
Windows debe validarse en el kit y máquina de destino.

## Organización del proyecto

Se mantiene la separación original de módulos:

| Integrante | Módulo |
|---|---|
| Wilber | `src/ejercicios/` |
| Diego | `src/rutinas/` |
| Jaime | `src/progreso/` |

Repositorio: <https://github.com/jigreda/GymTrack.git>. Rama principal: `main`.
La integración de persistencia se desarrolla en `feature/database`, con commits
Conventional Commits en español.
