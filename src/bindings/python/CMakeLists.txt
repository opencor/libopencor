# Copyright libOpenCOR contributors.
#
# Licensed under the Apache License, Version 2.0 (the "License");
# you may not use this file except in compliance with the License.
# You may obtain a copy of the License at
#
#     http://www.apache.org/licenses/LICENSE-2.0
#
# Unless required by applicable law or agreed to in writing, software
# distributed under the License is distributed on an "AS IS" BASIS,
# WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
# See the License for the specific language governing permissions and
# limitations under the License.

# Python source files.
# Note: this is always set so that we can add those files to GIT_SOURCE_FILES whether or not we are building our Python
#       bindings.

set(PYTHON_SOURCE_FILES
    ${CMAKE_CURRENT_SOURCE_DIR}/file.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/glibc_arc4random.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/glibc_strtol.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/logger.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/main.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/sed.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/solver.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/stringcaster.h
    ${CMAKE_CURRENT_SOURCE_DIR}/version.cpp
    CACHE INTERNAL "Python source files."
)

# Only build our Python bindings if needed.

if(LIBOPENCOR_PYTHON_BINDINGS)
    # Make it possible to unit test our Python bindings.

    set(PYTHON_BINDINGS_DIR ${CMAKE_BINARY_DIR}/tests/bindings/python CACHE INTERNAL "Python bindings directory.")

    # Check whether we need to provide glibc compatibility wrappers for __isoc23_strtol(), __isoc23_strtoll(),
    # __isoc23_strtoul(), __isoc23_strtoull() (glibc 2.38+), and arc4random(), arc4random_buf(), arc4random_uniform()
    # (glibc 2.36+). These are referenced by our prebuilt LLVM and libcurl libraries which are compiled using glibc
    # 2.38+ (Ubuntu 24.04 LTS on GitHub Actions), but there are currently no versions of manylinux that use glibc 2.38+,
    # so we need compatibility wrappers to build Python wheels. Each symbol group is guarded independently so that only
    # the wrappers for actually missing functions are compiled into the module, avoiding weak-symbol interposition
    # against the native glibc implementation.

    set(ACTUAL_PYTHON_SOURCE_FILES ${PYTHON_SOURCE_FILES})

    if(WIN32 OR APPLE)
        list(REMOVE_ITEM ACTUAL_PYTHON_SOURCE_FILES
             ${CMAKE_CURRENT_SOURCE_DIR}/glibc_arc4random.cpp
             ${CMAKE_CURRENT_SOURCE_DIR}/glibc_strtol.cpp)
    else()
        include(CheckSymbolExists)

        check_symbol_exists(arc4random stdlib.h LIBOPENCOR_GLIBC_HAS_ARC4RANDOM)
        check_symbol_exists(arc4random_buf stdlib.h LIBOPENCOR_GLIBC_HAS_ARC4RANDOM_BUF)
        check_symbol_exists(arc4random_uniform stdlib.h LIBOPENCOR_GLIBC_HAS_ARC4RANDOM_UNIFORM)

        if(    LIBOPENCOR_GLIBC_HAS_ARC4RANDOM
           AND LIBOPENCOR_GLIBC_HAS_ARC4RANDOM_BUF
           AND LIBOPENCOR_GLIBC_HAS_ARC4RANDOM_UNIFORM)
            list(REMOVE_ITEM ACTUAL_PYTHON_SOURCE_FILES ${CMAKE_CURRENT_SOURCE_DIR}/glibc_arc4random.cpp)
        endif()

        check_symbol_exists(__isoc23_strtol stdlib.h LIBOPENCOR_GLIBC_HAS_ISOC23_STRTOL)
        check_symbol_exists(__isoc23_strtoll stdlib.h LIBOPENCOR_GLIBC_HAS_ISOC23_STRTOLL)
        check_symbol_exists(__isoc23_strtoul stdlib.h LIBOPENCOR_GLIBC_HAS_ISOC23_STRTOUL)
        check_symbol_exists(__isoc23_strtoull stdlib.h LIBOPENCOR_GLIBC_HAS_ISOC23_STRTOULL)

        if(    LIBOPENCOR_GLIBC_HAS_ISOC23_STRTOL
           AND LIBOPENCOR_GLIBC_HAS_ISOC23_STRTOLL
           AND LIBOPENCOR_GLIBC_HAS_ISOC23_STRTOUL
           AND LIBOPENCOR_GLIBC_HAS_ISOC23_STRTOULL)
            list(REMOVE_ITEM ACTUAL_PYTHON_SOURCE_FILES ${CMAKE_CURRENT_SOURCE_DIR}/glibc_strtol.cpp)
        endif()
    endif()

    # Build our Python bindings.

    set(PYTHON_BINDINGS_TARGET ${CMAKE_PROJECT_NAME}_Python CACHE INTERNAL "Python bindings target.")

    nanobind_add_module(${PYTHON_BINDINGS_TARGET}
                        LTO
                        NOMINSIZE
                        NB_STATIC
                        STABLE_ABI
                        ${ACTUAL_PYTHON_SOURCE_FILES})

    # Build our Python module straight into the package that we use to unit test our Python bindings.
    # Note #1: we use a generator expression for LIBRARY_OUTPUT_DIRECTORY so that multi-config generators (e.g. Visual
    #          Studio, which is the default generator used by scikit-build-core on Windows) don't append a per-config
    #          subdirectory to it.
    # Note #2: we don't put a directory in OUTPUT_NAME since the Visual Studio generator doesn't handle it properly.

    set_target_properties(${PYTHON_BINDINGS_TARGET} PROPERTIES
                          OUTPUT_NAME module
                          LIBRARY_OUTPUT_DIRECTORY $<1:${PYTHON_BINDINGS_DIR}/${CMAKE_PROJECT_NAME_LC}>)

    target_compile_definitions(${PYTHON_BINDINGS_TARGET} PRIVATE
                               PROJECT_VERSION=${PROJECT_VERSION})

    target_link_libraries(${PYTHON_BINDINGS_TARGET} PRIVATE
                          $<TARGET_NAME:${CMAKE_PROJECT_NAME}>)

    # Only export our Python module's initialisation function and, in release mode on Linux, have the linker remove the
    # code that we don't use (nanobind already does this on macOS).
    # Note: our Python module embeds libOpenCOR's static library which embeds all of our third-party libraries and which
    #       symbols have default visibility. So, without this, our Python module would export all of them, which would
    #       prevent the linker from removing any of their code that we don't use and, on Linux, would allow another copy
    #       of LLVM in the same Python process (e.g. one from another Python module) to interpose its symbols with ours.
    #       On Windows, a DLL only exports the symbols that are explicitly marked as such, so there is nothing for us to
    #       do.

    if(APPLE)
        target_link_options(${PYTHON_BINDINGS_TARGET} PRIVATE
                            -Wl,-exported_symbol,_PyInit_module)
    elseif(NOT WIN32)
        target_link_options(${PYTHON_BINDINGS_TARGET} PRIVATE
                            -Wl,--exclude-libs,ALL)

        if(RELEASE_MODE)
            target_link_options(${PYTHON_BINDINGS_TARGET} PRIVATE
                                -Wl,--gc-sections)
        endif()
    endif()

    add_subdirectory(${CMAKE_PROJECT_NAME_LC})

    # Auto-generate Python type stubs (.pyi) for type checkers (PEP 561).

    file(RELATIVE_PATH PYTHON_BINDINGS_REL_DIR ${CMAKE_CURRENT_BINARY_DIR} ${PYTHON_BINDINGS_DIR})

    nanobind_add_stub(${PYTHON_BINDINGS_TARGET}_stub
                      MODULE libopencor
                      RECURSIVE
                      OUTPUT_PATH ${PYTHON_BINDINGS_REL_DIR}/${CMAKE_PROJECT_NAME_LC}
                      OUTPUT
                          __init__.pyi
                          module.pyi
                      MARKER_FILE ${PYTHON_BINDINGS_REL_DIR}/${CMAKE_PROJECT_NAME_LC}/py.typed
                      PYTHON_PATH ${PYTHON_BINDINGS_REL_DIR}
                      DEPENDS ${PYTHON_BINDINGS_TARGET})

    # Install our Python bindings.
    # Note #1: we install our Python bindings as a separate component so that scikit-build-core only puts them in our
    #          wheel (see install.components in pyproject.toml), i.e. not libOpenCOR's library, headers, and CMake
    #          files.
    # Note #2: the root of the installation directory corresponds to our Python package (see wheel.install-dir in
    #          pyproject.toml).

    install(TARGETS ${PYTHON_BINDINGS_TARGET}
            LIBRARY DESTINATION .
            COMPONENT python)

    install(FILES ${PYTHON_BINDINGS_DIR}/${CMAKE_PROJECT_NAME_LC}/__init__.py
                  ${PYTHON_BINDINGS_DIR}/${CMAKE_PROJECT_NAME_LC}/__init__.pyi
                  ${PYTHON_BINDINGS_DIR}/${CMAKE_PROJECT_NAME_LC}/module.pyi
                  ${PYTHON_BINDINGS_DIR}/${CMAKE_PROJECT_NAME_LC}/py.typed
            DESTINATION .
            COMPONENT python)
endif()
