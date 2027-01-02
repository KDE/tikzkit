cmake_minimum_required(VERSION 3.16 FATAL_ERROR)

project(tikzkit VERSION "0.80")

list(APPEND CMAKE_MODULE_PATH ${CMAKE_CURRENT_SOURCE_DIR}/cmake-modules)

# Find includes in corresponding build directories
set(CMAKE_INCLUDE_CURRENT_DIR ON)

# Instruct CMake to run moc automatically when needed.
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

find_package(Qt6 "6.6" NO_MODULE REQUIRED Core Widgets Svg Quick Test)
add_definitions(-DQT_DISABLE_DEPRECATED_BEFORE=0x060000)
add_definitions(
    #-DQT_NO_CAST_FROM_ASCII
    -DQT_NO_CAST_TO_ASCII
    -DQT_NO_URL_CAST_FROM_STRING
    -DQT_NO_CAST_FROM_BYTEARRAY
    -DQT_USE_QSTRINGBUILDER
    -DQT_NO_NARROWING_CONVERSIONS_IN_CONNECT
    -DQT_NO_KEYWORDS
    -DQT_NO_FOREACH
)

include(FeatureSummary)

# prepare include folder in build dir: include/tikz/core/*.h
# Use configure_file(), since it runs CMake again if a header changes. file(COPY)
# does not, and keeps the old time stamps, so that files are not compiled again.
file(GLOB_RECURSE ALL_HEADERS CONFIGURE_DEPENDS ${CMAKE_SOURCE_DIR}/src/core/*.h)
foreach(header ${ALL_HEADERS})
    file(STRINGS "${header}" lines REGEX "TIKZKITCORE_EXPORT")
    if(lines)
        get_filename_component(name ${header} NAME)
        configure_file(${header} ${CMAKE_BINARY_DIR}/include/tikz/core/${name} COPYONLY)
    endif()
endforeach()

# prepare include folder in build dir: include/tikz/ui/*.h
file(GLOB_RECURSE ALL_HEADERS CONFIGURE_DEPENDS ${CMAKE_SOURCE_DIR}/src/ui/*.h)
foreach(header ${ALL_HEADERS})
    file(STRINGS "${header}" lines REGEX "TIKZKITUI_EXPORT")
    if(lines)
        get_filename_component(name ${header} NAME)
        configure_file(${header} ${CMAKE_BINARY_DIR}/include/tikz/ui/${name} COPYONLY)
    endif()
endforeach()

# _USE_MATH_DEFINES needed on Windows to define M_PI in <cmath>
add_compile_definitions(_USE_MATH_DEFINES)

add_subdirectory(src/core)
add_subdirectory(src/qtpropertybrowser/src)
add_subdirectory(src/ui)
add_subdirectory(src/app)

enable_testing()
add_subdirectory(tests)

# kate: indent-width 4; replace-tabs on;
