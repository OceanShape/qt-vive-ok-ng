function(add_qt_test name)
    qt_add_executable(${name} ${name}.cpp testutils.h)
    target_link_libraries(${name} PRIVATE appui Qt6::Test)
    add_test(NAME ${name} COMMAND ${name})
endfunction()

add_qt_test(tst_judge)
add_qt_test(tst_mainwindow)
