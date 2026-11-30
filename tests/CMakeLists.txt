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
add_gymtrack_test(tst_database tst_database.cpp)
add_gymtrack_test(tst_progressstatistics tst_progressstatistics.cpp)
add_gymtrack_test(tst_persistenceflow tst_persistenceflow.cpp)
add_gymtrack_test(tst_powerpulse tst_powerpulse.cpp)
add_gymtrack_test(tst_ux tst_ux.cpp)
