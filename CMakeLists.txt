# Copyright (C) 2009 - 2021 Marc Vester (XaserLE)
# Copyright (C) 2009 - 2026 Settlers Freaks <sf-team at siedler25.org>
#
# SPDX-License-Identifier: GPL-3.0-or-later

cmake_minimum_required(VERSION 3.16...3.31)

project(s25edit)

find_package(Boost 1.71 REQUIRED)

find_package(SDL2 REQUIRED)

option(RTTR_EDITOR_ADMINMODE "In admin mode there are some key combos to open debugger, resource viewer and so on" OFF)
if(RTTR_EDITOR_ADMINMODE)
    add_definitions(-D_ADMINMODE)
endif()

file(GLOB MAIN_SOURCES *.cpp *.h include/*.h)
list(REMOVE_ITEM MAIN_SOURCES ${CMAKE_CURRENT_SOURCE_DIR}/main.cpp)
file(GLOB CIO_SOURCES CIO/*.cpp CIO/*.h)
SOURCE_GROUP(Main FILES ${MAIN_SOURCES})
SOURCE_GROUP(CIO FILES ${CIO_SOURCES})

if(WIN32)
    if(CMAKE_HOST_WIN32)
        SET(icon_RC "${CMAKE_CURRENT_SOURCE_DIR}/s25edit.rc")
        if(MSVC)
            string(APPEND CMAKE_EXE_LINKER_FLAGS " /MANIFEST:NO")
        endif()
    else()
        ADD_CUSTOM_COMMAND(OUTPUT ${CMAKE_CURRENT_BINARY_DIR}/s25edit.res.o
                           COMMAND ${CMAKE_RC_COMPILER} -I${CMAKE_CURRENT_SOURCE_DIR}/ -i${CMAKE_CURRENT_SOURCE_DIR}/s25edit.rc -o ${CMAKE_CURRENT_BINARY_DIR}/s25edit.res.o)

        SET(icon_RC ${CMAKE_CURRENT_BINARY_DIR}/s25edit.res.o)
    endif()
ELSE()
    SET(icon_RC "")
ENDIF()

# Everything but main() so that the tests can use it too
add_library(s25editLib STATIC ${MAIN_SOURCES} ${CIO_SOURCES})
target_link_libraries(s25editLib PUBLIC rttrConfig s25Common gamedata siedler2 endian::static glad SDL2::SDL2 Boost::nowide Boost::disable_autolinking)
target_include_directories(s25editLib PUBLIC ${CMAKE_CURRENT_SOURCE_DIR} include)
target_compile_features(s25editLib PUBLIC cxx_std_17)

add_executable(s25edit main.cpp ${icon_RC})
target_link_libraries(s25edit PRIVATE s25editLib Boost::program_options)

if(MINGW)
    target_link_libraries(s25edit PRIVATE -mconsole)
endif()

if(BUILD_TESTING)
    add_subdirectory(tests)
endif()

if(RTTR_BINDIR)
    INSTALL(TARGETS s25edit RUNTIME DESTINATION ${RTTR_BINDIR})
endif()
if(RTTR_DATADIR)
    INSTALL(DIRECTORY data/RTTR DESTINATION ${RTTR_DATADIR})
    get_property(is_multi_config GLOBAL PROPERTY GENERATOR_IS_MULTI_CONFIG)
    set(output_dir "${CMAKE_BINARY_DIR}")
    if(is_multi_config)
        string(APPEND output_dir "/$<CONFIG>")
    endif()

    add_custom_command(TARGET s25edit POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory
            "${CMAKE_CURRENT_SOURCE_DIR}/data/RTTR"
            "${output_dir}/${RTTR_DATADIR}/RTTR"
        COMMENT "Copying RTTR data to output directory for easier debugging"
        VERBATIM
    )
endif()

if(ClangFormat_FOUND)
    add_clangFormat_files(main.cpp ${MAIN_SOURCES} ${CIO_SOURCES})
endif()
