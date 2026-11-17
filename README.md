# GymTrack — PowerPulse Dashboard

**GymTrack** es una aplicación de escritorio para gestionar ejercicios de gimnasio, organizar rutinas y registrar el progreso de los entrenamientos.

Este repositorio contiene la **primera etapa del proyecto**: el **cascará visual** de la interfaz gráfica, inspirado en el diseño **PowerPulse Dashboard**.

> ⚠️ **Estado actual:** interfaz navegable con datos ficticios.  
> ❌ No hay lógica de negocio, CRUD, persistencia, SQLite ni autenticación.

---

## 1. Descripción del proyecto

La aplicación está construida de forma nativa con **C++17** y **Qt 6 Widgets**. El objetivo de esta etapa es entregar una base visual moderna, modular y preparada para que cada integrante conecte posteriormente su módulo con la lógica de negocio y SQLite.

La interfaz presenta:

- Barra lateral izquierda con navegación funcional.
- Barra superior con título de pantalla, búsqueda visual, notificaciones y avatar.
- Cuatro pantallas: Inicio, Ejercicios, Rutinas y Progreso.
- Estilo oscuro deportivo con acentos rojos y naranjas.
- Tarjetas, tablas oscuras, gráficos decorativos y formularios visuales.

---

## 2. Objetivo

Proporcionar una estructura inicial sólida sobre la cual se implementarán después:

- Gestión de ejercicios.
- Gestión de rutinas.
- Seguimiento de entrenamientos y progreso.
- Persistencia con SQLite mediante Qt SQL.

En esta etapa **solo se implementa la interfaz gráfica**.

---

## 3. Tecnologías utilizadas

| Componente | Tecnología |
|---|---|
| Lenguaje | C++17 |
| Interfaz | Qt 6 Widgets |
| Estilos | Qt Style Sheets (QSS) |
| Gráficos decorativos | `QPainter` y `QSvgRenderer` |
| Compilación | CMake 3.20+ |
| Recursos | Qt Resource System (`.qrc`) |
| Control de versiones | Git / GitHub |
| SO objetivo | Windows 10/11 |

**No se utilizan** QML, Qt Quick, Electron, React, HTML/CSS, JavaScript, Python ni frameworks web.

---

## 4. Requisitos para compilar

- CMake 3.20 o superior.
- Qt 6.2 o superior con los módulos:
  - `Qt6::Core`
  - `Qt6::Gui`
  - `Qt6::Widgets`
  - `Qt6::Svg`
  - `Qt6::SvgWidgets`
- Compilador compatible con C++17:
  - MinGW-w64 (recomendado con el kit de Qt).
  - MSVC 2019/2022 también es compatible.

En el entorno de desarrollo se utilizó:

- Qt 6.12.0 (kit `mingw_64`).
- CMake 3.29.2.
- MinGW-w64 13.1.0 incluido con Qt.
- Ninja / MinGW Makefiles.

---

## 5. Instrucciones para Windows

### Opción A: Qt Creator (recomendado)

1. Abrir Qt Creator.
2. `File > Open File or Project...`.
3. Seleccionar `GymTrack/CMakeLists.txt`.
4. Elegir un kit de Qt 6 con compilador MinGW 64-bit.
5. Configurar la carpeta de compilación (por ejemplo, `build`).
6. Hacer clic en **Configure Project**.
7. Compilar con `Ctrl + B`.
8. Ejecutar con `Ctrl + R`.

### Opción B: Terminal con MinGW + Ninja

Desde una terminal de Qt (o con el PATH del kit configurado):

```powershell
cmake -S . -B build -G Ninja -DCMAKE_PREFIX_PATH="C:\Qt\6.12.0\mingw_64"
cmake --build build
.\build\GymTrack.exe
```

### Opción C: Terminal con MinGW Makefiles

```powershell
cmake -S . -B build -G "MinGW Makefiles" -DCMAKE_PREFIX_PATH="C:\Qt\6.12.0\mingw_64"
cmake --build build
.\build\GymTrack.exe
```

Si el ejecutable no encuentra DLLs de Qt, agregar al PATH:

```powershell
$env:PATH = "C:\Qt\6.12.0\mingw_64\bin;C:\Qt\Tools\mingw1310_64\bin;$env:PATH"
```

También puede utilizarse `windeployqt` para generar una carpeta distribuible.

---

## 6. Estructura de carpetas

```text
GymTrack/
├── CMakeLists.txt
├── README.md
├── .gitignore
│
├── assets/
│   ├── icons/               Iconos SVG reutilizables
│   ├── images/              Ilustración deportiva decorativa
│   └── resources.qrc        Recursos embebidos (QSS, iconos, imagen)
│
├── styles/
│   └── theme.qss            Hoja de estilos centralizada
│
└── src/
    ├── main.cpp
    ├── MainWindow.h / .cpp
    │
    ├── components/
    │   ├── Theme.h / .cpp            Paleta, iconos, sombras y helpers
    │   ├── StyledButton.h / .cpp     Botones reutilizables
    │   ├── SidebarWidget.h / .cpp    Navegación lateral
    │   ├── StatCard.h / .cpp         Tarjetas de estadísticas
    │   ├── SectionHeader.h / .cpp    Encabezados de módulo
    │   ├── RoutineCard.h / .cpp      Tarjetas de rutina seleccionables
    │   └── LineChartWidget.h / .cpp  Gráfico decorativo con QPainter
    │
    ├── dashboard/
    │   ├── DashboardWidget.h / .cpp
    │   └── DashboardBanner.h / .cpp
    │
    ├── ejercicios/
    │   ├── EjerciciosWidget.h / .cpp
    │   └── ExerciseDialog.h / .cpp
    │
    ├── rutinas/
    │   ├── RutinasWidget.h / .cpp
    │   └── RoutineDialogs.h / .cpp
    │
    └── progreso/
        ├── ProgresoWidget.h / .cpp
        └── WorkoutDialog.h / .cpp
```

---

## 7. Descripción de las pantallas

### 7.1 Inicio — Dashboard

Pantalla principal más cercana a la referencia visual:

- Banner deportivo con composición decorativa local.
- Tarjetas de estadísticas: 24 ejercicios, 4 rutinas y 18 entrenamientos.
- Tarjetas de rutinas Push, Pull y Legs.
- Gráfico decorativo de evolución de fuerza.
- Tabla de entrenamientos recientes con acciones visuales.

### 7.2 Ejercicios — Wilber

- Encabezado con botón `+ Nuevo ejercicio`.
- Búsqueda visual, filtro por grupo muscular y botón `Limpiar filtros`.
- Tabla con seis ejercicios ficticios.
- Botones visuales de editar y eliminar.
- Diálogo visual para agregar/editar ejercicios.

### 7.3 Rutinas — Diego

- Encabezado con botón `+ Nueva rutina`.
- Panel izquierdo con tarjetas Push, Pull, Legs y Full Body.
- Panel derecho con detalle de la rutina seleccionada.
- Tabla de ejercicios con series, repeticiones y peso objetivo.
- Controles visuales: agregar/quitar ejercicio, editar/eliminar rutina y guardar cambios.
- Diálogos visuales para crear/editar rutinas y configurar ejercicios.

### 7.4 Progreso — Jaime

- Encabezado con botón `+ Registrar entrenamiento`.
- Tarjetas: 18 entrenamientos, 100 kg y Push.
- Filtros visuales por fecha y ejercicio.
- Historial de entrenamientos con acciones visuales.
- Gráfico de evolución de peso y tabla de peso máximo.
- Diálogo visual para registrar entrenamientos con serie, repeticiones y peso.

---

## 8. Funciones implementadas actualmente

✅ Navegación funcional entre las cuatro pantallas mediante `QStackedWidget`.  
✅ Sidebar con botón activo resaltado y estados hover/pressed.  
✅ Barra superior con título dinámico, búsqueda visual, notificaciones y avatar.  
✅ Aplicación de estilos centralizada en `styles/theme.qss`.  
✅ Tarjetas, tablas, gráficos y diálogos visuales.  
✅ Diálogos que pueden abrirse y cerrarse.  
✅ Layouts responsivos con `QScrollArea`.  
✅ Avisos demostrativos al intentar acciones de datos.  
✅ Iconos SVG embebidos con Qt Resource System.

---

## 9. Funcionalidades pendientes

❌ CRUD real de ejercicios, rutinas y entrenamientos.  
❌ Filtrado y búsqueda reales.  
❌ Cálculo de estadísticas.  
❌ Persistencia con SQLite / Qt SQL.  
❌ Validaciones de formularios.  
❌ Autenticación o gestión de usuarios.  
❌ Configuración de la aplicación.  

Todos los datos mostrados son **ficticios** y no se guardan al cerrar la aplicación.

---

## 10. División del trabajo

| Integrante | Módulo | Ruta | Responsabilidades futuras |
|---|---|---|---|
| **Wilber** | Ejercicios | `src/ejercicios/` | W1–W6: alta, búsqueda, filtros, edición y eliminación de ejercicios. |
| **Diego** | Rutinas | `src/rutinas/` | D1–D6: creación, edición y organización de rutinas y sus ejercicios. |
| **Jaime** | Progreso | `src/progreso/` | J1–J6: registro de entrenamientos, historial, filtros y estadísticas. |

Las futuras ramas serán:

- `feature/ejercicios`
- `feature/rutinas`
- `feature/progreso`

Cada módulo está separado para poder evolucionar sin reescribir el resto de la interfaz.

---

## 11. Repositorio

- Remoto: `https://github.com/jigreda/GymTrack.git`
- Rama principal: `main`
- Commit inicial: `feat: implementar interfaz inicial de GymTrack`
