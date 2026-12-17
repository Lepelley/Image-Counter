# ============================================================================
# Suite de tests ImageCounter
# ============================================================================

set(TEST_TARGET ImageCounterTests)

set(TEST_SOURCES
    test_main.cpp
    test_detection.cpp
    test_config.cpp
    test_capture.cpp
    test_counter_file.cpp
    test_localization.cpp
    test_history_csv.cpp
    test_settings_file.cpp
    test_scan.cpp
)

# Code de production teste (sans MainWindow ni WinMain)
set(TESTED_SOURCES
    ${CMAKE_SOURCE_DIR}/src/ImageDetector.cpp
    ${CMAKE_SOURCE_DIR}/src/Localization.cpp
    ${CMAKE_SOURCE_DIR}/src/CounterFile.cpp
    ${CMAKE_SOURCE_DIR}/src/HistoryCsv.cpp
    ${CMAKE_SOURCE_DIR}/src/SettingsFile.cpp
)

# Executable console (pas WIN32) pour voir la sortie dans le terminal
add_executable(${TEST_TARGET} ${TEST_SOURCES} ${TESTED_SOURCES})
# Le CMakeLists racine active CMAKE_WIN32_EXECUTABLE : on le desactive ici,
# sinon le linker attend un WinMain alors que les tests ont un main().
set_target_properties(${TEST_TARGET} PROPERTIES WIN32_EXECUTABLE OFF)

target_include_directories(${TEST_TARGET} PRIVATE
    ${CMAKE_SOURCE_DIR}/src
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${OpenCV_INCLUDE_DIRS}
)

target_link_libraries(${TEST_TARGET} PRIVATE
    ${OpenCV_LIBS}
    dwmapi
    ole32
    comctl32
    comdlg32
    winmm
    gdi32
    user32
    shell32
)

if(MSVC)
    target_compile_options(${TEST_TARGET} PRIVATE /W4 /utf-8)
endif()
if(MINGW)
    target_compile_options(${TEST_TARGET} PRIVATE -Wall -Wextra)
endif()

# Copier les DLLs OpenCV a cote de l'executable de test
if(WIN32)
    add_custom_command(TARGET ${TEST_TARGET} POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            $<TARGET_FILE:opencv_core>
            $<TARGET_FILE:opencv_imgproc>
            $<TARGET_FILE:opencv_imgcodecs>
            $<TARGET_FILE_DIR:${TEST_TARGET}>
    )
endif()

# Enregistrement dans CTest, un test CTest par groupe
add_test(NAME detection      COMMAND ${TEST_TARGET} --filter=detection)
add_test(NAME config         COMMAND ${TEST_TARGET} --filter=config)
add_test(NAME conversion     COMMAND ${TEST_TARGET} --filter=conversion)
add_test(NAME cooldown       COMMAND ${TEST_TARGET} --filter=cooldown)
add_test(NAME compteur       COMMAND ${TEST_TARGET} --filter=compteur)
add_test(NAME capture        COMMAND ${TEST_TARGET} --filter=capture)
add_test(NAME regressions    COMMAND ${TEST_TARGET} --filter=REGRESSION)
add_test(NAME localisation   COMMAND ${TEST_TARGET} --filter=cles)
add_test(NAME export_csv     COMMAND ${TEST_TARGET} --filter=csv)
add_test(NAME reglages       COMMAND ${TEST_TARGET} --filter=reglages)
add_test(NAME scan           COMMAND ${TEST_TARGET} --filter=scan_)
add_test(NAME suite_complete COMMAND ${TEST_TARGET})

set_tests_properties(regressions PROPERTIES TIMEOUT 180)
set_tests_properties(suite_complete PROPERTIES TIMEOUT 300)
