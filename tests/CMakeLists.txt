# Copyright (C) 2026 - 2026 Settlers Freaks <sf-team at siedler25.org>
#
# SPDX-License-Identifier: GPL-3.0-or-later

include(AddTestcase)

add_testcase(NAME s25edit LIBS s25editLib)

if(ClangFormat_FOUND)
    get_target_property(TEST_SOURCES Test_s25edit SOURCES)
    add_clangFormat_files(${TEST_SOURCES})
endif()
