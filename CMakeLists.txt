cmake_minimum_required(VERSION 3.24)

project(CalculadoraUniversal
    VERSION 1.0.0
    DESCRIPTION "Calculadora Científica Universal (C++20, SymEngine, Eigen, Qt6)"
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

if(MSVC)
    add_compile_options(/utf-8 /W4 /EHsc /bigobj)
    add_compile_definitions(_USE_MATH_DEFINES NOMINMAX WIN32_LEAN_AND_MEAN)
else()
    add_compile_options(-Wall -Wextra -Wpedantic)
endif()

find_package(Eigen3 CONFIG REQUIRED)
find_package(Boost REQUIRED)
find_package(Qt6 REQUIRED COMPONENTS Widgets Concurrent)

# SymEngine: si está instalado vía vcpkg se usa directamente; en Android se compila con boostmp
find_package(SymEngine CONFIG QUIET)
if(NOT SymEngine_FOUND)
    include(FetchContent)
    set(INTEGER_CLASS "boostmp" CACHE STRING "" FORCE)
    set(WITH_BOOST ON CACHE BOOL "" FORCE)
    set(BUILD_TESTS OFF CACHE BOOL "" FORCE)
    set(BUILD_BENCHMARKS OFF CACHE BOOL "" FORCE)
    set(WITH_SYMENGINE_THREAD_SAFE ON CACHE BOOL "" FORCE)
    FetchContent_Declare(
        symengine
        GIT_REPOSITORY https://github.com/symengine/symengine.git
        GIT_TAG v0.12.0
    )
    FetchContent_MakeAvailable(symengine)
endif()

add_library(calc_core STATIC
    src/core/Formato.cpp
    src/core/Parser.cpp
    src/math/UtilidadesNumericas.cpp
    src/modules/ModuloAlgebra.cpp
    src/modules/ModuloCalculo.cpp
    src/modules/RegistroModulos.cpp
)

target_include_directories(calc_core PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_link_libraries(calc_core PUBLIC
    symengine
    Eigen3::Eigen
    Boost::headers
)

qt_add_executable(CalculadoraUniversal
    MANUAL_FINALIZATION
    src/main.cpp
    src/ui/AplicacionCLI.cpp
    src/ui/VentanaPrincipal.cpp
    include/calc/ui/VentanaPrincipal.hpp
)

if(ANDROID)
    set_target_properties(CalculadoraUniversal PROPERTIES
        QT_ANDROID_PACKAGE_NAME "org.calculadora.universal"
        QT_ANDROID_MIN_SDK_VERSION 26
        QT_ANDROID_TARGET_SDK_VERSION 34
        QT_ANDROID_ABIS "arm64-v8a"
    )
endif()

target_link_libraries(CalculadoraUniversal PRIVATE
    calc_core
    Qt6::Widgets
    Qt6::Concurrent
)

qt_finalize_executable(CalculadoraUniversal)

install(TARGETS CalculadoraUniversal
    RUNTIME DESTINATION bin
)
