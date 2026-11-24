function(add_gymtrack_test test_name source_file)
    qt_add_executable(${test_name}
        ${source_file}
        ${CMAKE_SOURCE_DIR}/assets/resources.qrc
    )
    target_link_libraries(${test_name} PRIVATE
        gymtrack_widgets
        Qt6::Test
    )
    add_test(NAME ${test_name} COMMAND ${test_name})
    set_tests_properties(${test_name} PROPERTIES
        ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
    )
endfunction()

add_gymtrack_test(tst_exercisecatalog tst_exercisecatalog.cpp)
add_gymtrack_test(tst_routineselection tst_routineselection.cpp)
add_gymtrack_test(tst_tutorial tst_tutorial.cpp)
add_gymtrack_test(tst_ui_compat tst_ui_compat.cpp)
add_gymtrack_test(tst_progreso_modelos tst_progreso_modelos.cpp)
add_gymtrack_test(tst_progreso_persistencia tst_progreso_persistencia.cpp)
add_gymtrack_test(tst_progreso_gestor tst_progreso_gestor.cpp)
add_gymtrack_test(tst_progreso_ui tst_progreso_ui.cpp)
add_gymtrack_test(tst_progreso_v2 tst_progreso_v2.cpp)
