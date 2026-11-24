cmake_minimum_required(VERSION 3.20)

project(GymTrack
    VERSION 0.1.0
    DESCRIPTION "GymTrack - PowerPulse Dashboard (interfaz inicial)"
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC OFF)

find_package(Qt6 6.2 REQUIRED COMPONENTS Core Gui Widgets Svg SvgWidgets Sql)

qt_standard_project_setup()

# Capa de dominio reutilizable por la interfaz y por las pruebas.
set(GYMTRACK_CORE_SOURCES
    src/core/TrainingTypes.h
    src/core/TrainingTypes.cpp
    src/core/ExerciseCatalog.h
    src/core/ExerciseCatalog.cpp
    src/core/RoutineModels.h
    src/core/RoutineModels.cpp
    src/core/GymSession.h
    src/core/GymSession.cpp
    src/core/TutorialPreferences.h
    src/core/TutorialPreferences.cpp
    src/core/SerieRealizada.h
    src/core/SerieRealizada.cpp
    src/core/Entrenamiento.h
    src/core/Entrenamiento.cpp
    src/core/ProgresoModels.h
    src/core/ProgresoCalculos.h
    src/core/HistorialCsvExporter.h
    src/core/HistorialCsvExporter.cpp
    src/core/GestorProgreso.h
    src/core/GestorProgreso.cpp
    src/database/DatabaseManager.h
    src/database/DatabaseManager.cpp
    src/database/EntrenamientoRepository.h
    src/database/EntrenamientoRepository.cpp
)

add_library(gymtrack_core STATIC ${GYMTRACK_CORE_SOURCES})
target_include_directories(gymtrack_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_link_libraries(gymtrack_core PUBLIC Qt6::Core Qt6::Sql)

set(GYMTRACK_UI_SOURCES
    src/MainWindow.h
    src/MainWindow.cpp

    src/components/Theme.h
    src/components/Theme.cpp
    src/components/StyledButton.h
    src/components/StyledButton.cpp
    src/components/SidebarWidget.h
    src/components/SidebarWidget.cpp
    src/components/StatCard.h
    src/components/StatCard.cpp
    src/components/SectionHeader.h
    src/components/SectionHeader.cpp
    src/components/RoutineCard.h
    src/components/RoutineCard.cpp
    src/components/LineChartWidget.h
    src/components/LineChartWidget.cpp

    src/dashboard/DashboardWidget.h
    src/dashboard/DashboardWidget.cpp
    src/dashboard/DashboardBanner.h
    src/dashboard/DashboardBanner.cpp
    src/dashboard/PersonalRecordsPanel.h
    src/dashboard/PersonalRecordsPanel.cpp

    src/ejercicios/EjerciciosWidget.h
    src/ejercicios/EjerciciosWidget.cpp
    src/ejercicios/ExerciseDialog.h
    src/ejercicios/ExerciseDialog.cpp

    src/rutinas/RutinasWidget.h
    src/rutinas/RutinasWidget.cpp
    src/rutinas/RoutineDialogs.h
    src/rutinas/RoutineDialogs.cpp

    src/progreso/ProgresoWidget.h
    src/progreso/ProgresoWidget.cpp
    src/progreso/WorkoutDialog.h
    src/progreso/WorkoutDialog.cpp
    src/progreso/SessionDetailDialog.h
    src/progreso/SessionDetailDialog.cpp

    src/tutorial/WelcomeTutorialDialog.h
    src/tutorial/WelcomeTutorialDialog.cpp
)

add_library(gymtrack_widgets STATIC ${GYMTRACK_UI_SOURCES})
target_include_directories(gymtrack_widgets PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    ${CMAKE_CURRENT_SOURCE_DIR}/src/components
)
target_link_libraries(gymtrack_widgets PUBLIC
    gymtrack_core
    Qt6::Core
    Qt6::Gui
    Qt6::Widgets
    Qt6::Svg
    Qt6::SvgWidgets
)

qt_add_executable(GymTrack WIN32
    src/main.cpp
    assets/resources.qrc
)
target_link_libraries(GymTrack PRIVATE gymtrack_widgets)

set_target_properties(GymTrack PROPERTIES
    WIN32_EXECUTABLE TRUE
    OUTPUT_NAME "GymTrack"
)

foreach(target gymtrack_core gymtrack_widgets GymTrack)
    if(MSVC)
        target_compile_options(${target} PRIVATE /W4 /permissive-)
    else()
        target_compile_options(${target} PRIVATE -Wall -Wextra)
    endif()
endforeach()

include(CTest)
if(BUILD_TESTING)
    find_package(Qt6 REQUIRED COMPONENTS Test)
    add_subdirectory(tests)
endif()
