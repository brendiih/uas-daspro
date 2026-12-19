cmake_minimum_required(VERSION 3.16)
project(easyClass LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Widgets)
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Widgets)

# ---- Aplikasi ----
add_executable(easyClass WIN32
    main.cpp
    logic.cpp
    ui/seed.cpp
    ui/jendela.cpp
)
target_include_directories(easyClass PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries(easyClass PRIVATE Qt${QT_VERSION_MAJOR}::Widgets)
target_compile_definitions(easyClass PRIVATE DATA_DIR="${CMAKE_SOURCE_DIR}/data")

# ---- Program uji ----
add_executable(test_logic test_logic.cpp logic.cpp)
enable_testing()
add_test(NAME logika COMMAND test_logic)
