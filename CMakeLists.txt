cmake_minimum_required(VERSION 3.21)
project(QuirewiseFont VERSION 0.1.0 LANGUAGES C)

# Quirewise Font: dependency-free sfnt/TrueType data access (glyf slice).
include(GNUInstallDirs)
include(CMakePackageConfigHelpers)
include(CTest)

option(QUIREWISE_FONT_BUILD_SHARED "Build quirewise_font as a shared library" OFF)
option(QUIREWISE_FONT_WARNINGS_AS_ERRORS "Treat compiler warnings as errors" OFF)
option(QUIREWISE_FONT_BUILD_EXAMPLES "Build example programs" OFF)
if(QUIREWISE_FONT_BUILD_SHARED)
    set(QWF_LIBRARY_TYPE SHARED)
else()
    set(QWF_LIBRARY_TYPE STATIC)
endif()

add_library(quirewise_font ${QWF_LIBRARY_TYPE} src/font.c src/cff.c src/type1.c src/standard14.c src/widths.c)
add_library(Quirewise::Font ALIAS quirewise_font)
set_target_properties(quirewise_font PROPERTIES
    EXPORT_NAME Font
    OUTPUT_NAME quirewise_font
    POSITION_INDEPENDENT_CODE ON
    C_STANDARD 11
    C_STANDARD_REQUIRED ON
    C_EXTENSIONS OFF)
target_include_directories(quirewise_font
    PUBLIC
        "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>"
        "$<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>")
if(QUIREWISE_FONT_BUILD_SHARED)
    target_compile_definitions(quirewise_font
        PRIVATE QUIREWISE_FONT_EXPORTS
        PUBLIC QUIREWISE_FONT_SHARED)
    if(NOT WIN32)
        set_target_properties(quirewise_font PROPERTIES
            C_VISIBILITY_PRESET hidden
            VISIBILITY_INLINES_HIDDEN ON)
    endif()
endif()

function(qwf_apply_warnings target)
    if(MSVC)
        target_compile_options(${target} PRIVATE /W4)
        if(QUIREWISE_FONT_WARNINGS_AS_ERRORS)
            target_compile_options(${target} PRIVATE /WX)
        endif()
    else()
        target_compile_options(${target} PRIVATE
            -Wall -Wextra -Wpedantic -Wshadow
            -Wstrict-prototypes -Wmissing-prototypes)
        if(QUIREWISE_FONT_WARNINGS_AS_ERRORS)
            target_compile_options(${target} PRIVATE -Werror)
        endif()
    endif()
endfunction()
qwf_apply_warnings(quirewise_font)

install(TARGETS quirewise_font EXPORT QuirewiseFontTargets
    ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    INCLUDES DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})
install(FILES include/quirewise/font/font.h
    DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/quirewise/font)
install(EXPORT QuirewiseFontTargets
    NAMESPACE Quirewise::
    FILE QuirewiseFontTargets.cmake
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/QuirewiseFont)
configure_package_config_file(
    "${CMAKE_CURRENT_SOURCE_DIR}/cmake/QuirewiseFontConfig.cmake.in"
    "${CMAKE_CURRENT_BINARY_DIR}/QuirewiseFontConfig.cmake"
    INSTALL_DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/QuirewiseFont)
write_basic_package_version_file(
    "${CMAKE_CURRENT_BINARY_DIR}/QuirewiseFontConfigVersion.cmake"
    VERSION ${PROJECT_VERSION}
    COMPATIBILITY SameMajorVersion)
install(FILES
    "${CMAKE_CURRENT_BINARY_DIR}/QuirewiseFontConfig.cmake"
    "${CMAKE_CURRENT_BINARY_DIR}/QuirewiseFontConfigVersion.cmake"
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/QuirewiseFont)
install(FILES README.md CHANGELOG.md VERSION LICENSE DESTINATION ${CMAKE_INSTALL_DATAROOTDIR}/doc/quirewise-font)
install(DIRECTORY docs/ DESTINATION ${CMAKE_INSTALL_DATAROOTDIR}/doc/quirewise-font)

if(BUILD_TESTING)
    function(qwf_test name source)
        add_executable(${name} ${source})
        target_link_libraries(${name} PRIVATE Quirewise::Font)
        qwf_apply_warnings(${name})
        add_test(NAME ${name} COMMAND ${name})
    endfunction()
    qwf_test(quirewise_font_test tests/font_test.c)
    qwf_test(quirewise_cff_test tests/cff_test.c)
    qwf_test(quirewise_type1_test tests/type1_test.c)
    qwf_test(quirewise_standard14_test tests/standard14_test.c)
    qwf_test(quirewise_widths_test tests/widths_test.c)
    if(CMAKE_SYSTEM_NAME STREQUAL "Linux" AND NOT MSVC AND
       NOT QUIREWISE_FONT_BUILD_SHARED)
        # GNU ld wraps malloc/realloc inside the static archive so the existing
        # Type1 outline test can inject an allocation failure at every call.
        target_link_options(quirewise_type1_test PRIVATE
            "-Wl,--wrap=malloc" "-Wl,--wrap=realloc")
        target_compile_definitions(quirewise_type1_test PRIVATE
            QW_PDF_TYPE1_TEST_WRAP_ALLOC=1)
    endif()
    target_compile_definitions(quirewise_cff_test PRIVATE
        "QWF_CFF_FIXTURE_DIR=\"${CMAKE_CURRENT_SOURCE_DIR}/tests/data/cff\"")

    include(CheckLanguage)
    check_language(CXX)
    if(CMAKE_CXX_COMPILER)
        enable_language(CXX)
        add_executable(quirewise_font_cpp_test tests/cpp_test.cpp)
        target_compile_features(quirewise_font_cpp_test PRIVATE cxx_std_11)
        target_link_libraries(quirewise_font_cpp_test PRIVATE Quirewise::Font)
        add_test(NAME quirewise_font_cpp_test COMMAND quirewise_font_cpp_test)
        if(CMAKE_BUILD_TYPE)
            set(QWF_CTEST_BUILD_TYPE "${CMAKE_BUILD_TYPE}")
        else()
            set(QWF_CTEST_BUILD_TYPE "Debug")
        endif()
        add_test(NAME quirewise_font_install_consumer
            COMMAND ${CMAKE_COMMAND}
                "-DQUIREWISE_FONT_SOURCE_DIR=${CMAKE_CURRENT_SOURCE_DIR}"
                "-DQUIREWISE_FONT_BINARY_DIR=${CMAKE_CURRENT_BINARY_DIR}"
                "-DQUIREWISE_FONT_BUILD_TYPE=${QWF_CTEST_BUILD_TYPE}"
                "-DQUIREWISE_FONT_GENERATOR=${CMAKE_GENERATOR}"
                "-DQUIREWISE_FONT_C_COMPILER=${CMAKE_C_COMPILER}"
                "-DQUIREWISE_FONT_CXX_COMPILER=${CMAKE_CXX_COMPILER}"
                "-DQUIREWISE_FONT_EXPECT_SHARED=${QUIREWISE_FONT_BUILD_SHARED}"
                -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/install_consumer.cmake")
        set_tests_properties(quirewise_font_install_consumer PROPERTIES RUN_SERIAL TRUE)
    endif()
endif()

if(QUIREWISE_FONT_BUILD_EXAMPLES)
    add_executable(quirewise_font_quickstart examples/quickstart.c)
    target_link_libraries(quirewise_font_quickstart PRIVATE Quirewise::Font)
    qwf_apply_warnings(quirewise_font_quickstart)
endif()
