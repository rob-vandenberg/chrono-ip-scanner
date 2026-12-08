# SPDX-License-Identifier: AGPL-3.0-only
#
# Chrono IP Scanner, a program that finds the devices on a network.
# Copyright (C) 2026 Rob Vandenberg <RobVandenberg64@gmail.com>
#
# This program is free software: you can redistribute it and/or modify it
# under the terms of the GNU Affero General Public License version 3 as
# published by the Free Software Foundation.
#
# This program is distributed in the hope that it will be useful, but
# WITHOUT ANY WARRANTY; without even the implied warranty of
# MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU Affero
# General Public License for more details.
#
# You should have received a copy of the GNU Affero General Public License
# along with this program. If not, see <https://www.gnu.org/licenses/>.

# --- Version ------------------------------------------------------------
# src/app/CMakeLists.txt 1.4.129

# --- Version history ----------------------------------------------------
# v1.4.129: The Windows icon is made from art/chrono-ip-scanner.svg at every build (G-51), no longer a stored .ico
# v1.3.110: The Japanese font beside the program, in fonts/ (changelist BV)
# v1.3.109: Every shown text translatable, in one sentence with %1 where it was joined, counts with %n (changelist BT)
# v1.2.106: A window program, never a console one; the icon in the Windows program file
# v1.2.73: Only data/services.json: the conversations are in it (D-016)
# v1.1.69: The program's files data/services.json and data/fingerprints.json beside it
# v0.0.13: Installed at the root of the program folder, as the packages hold it
# v0.0.2: Initial release

qt_add_executable(chrono-ip-scanner
    main.cpp
)
# A window program, never a console one; on Windows its file carries the program's icon (D-017).
set_target_properties(chrono-ip-scanner PROPERTIES WIN32_EXECUTABLE ON)
if(WIN32)
    # The application icon is art/chrono-ip-scanner.svg (G-51): the Windows icon is made from it at every build, so
    # packaging/chrono-ip-scanner.rc and the setup find packaging/icons/chrono-ip-scanner.ico, never kept in git.
    qt_add_executable(chrono-ip-scanner-icon-maker "${PROJECT_SOURCE_DIR}/src/tools/icon_maker.cpp")
    set_target_properties(chrono-ip-scanner-icon-maker PROPERTIES WIN32_EXECUTABLE OFF)
    target_link_libraries(chrono-ip-scanner-icon-maker PRIVATE Qt6::Gui Qt6::Svg)
    set(chrono_ip_scanner_windows_icon "${PROJECT_SOURCE_DIR}/packaging/icons/chrono-ip-scanner.ico")
    string(REPLACE ";" "$<SEMICOLON>" chrono_ip_scanner_path "$ENV{PATH}")
    add_custom_command(OUTPUT "${chrono_ip_scanner_windows_icon}"
        COMMAND ${CMAKE_COMMAND} -E make_directory "${PROJECT_SOURCE_DIR}/packaging/icons"
        COMMAND ${CMAKE_COMMAND} -E env "PATH=$<TARGET_FILE_DIR:Qt6::Core>$<SEMICOLON>${chrono_ip_scanner_path}"
                $<TARGET_FILE:chrono-ip-scanner-icon-maker> "${PROJECT_SOURCE_DIR}/art/chrono-ip-scanner.svg"
                "${chrono_ip_scanner_windows_icon}"
        DEPENDS chrono-ip-scanner-icon-maker "${PROJECT_SOURCE_DIR}/art/chrono-ip-scanner.svg"
        VERBATIM)
    add_custom_target(chrono-ip-scanner-windows-icon DEPENDS "${chrono_ip_scanner_windows_icon}")
    add_dependencies(chrono-ip-scanner chrono-ip-scanner-windows-icon)
    target_sources(chrono-ip-scanner PRIVATE "${PROJECT_SOURCE_DIR}/packaging/chrono-ip-scanner.rc")
endif()
target_link_libraries(chrono-ip-scanner PRIVATE chrono_ip_scanner_ui)
chrono_ip_scanner_strict_warnings(chrono-ip-scanner)

install(TARGETS chrono-ip-scanner RUNTIME DESTINATION .)

# The program's own file (REQUIREMENTS.md, B10.4): data/services.json beside the program, in the build folder and in the package (/opt/chrono-ip-scanner/data). They are files, not resources:
# changing them changes no code.
set(chrono_ip_scanner_data "${PROJECT_SOURCE_DIR}/data/services.json")
add_custom_command(TARGET chrono-ip-scanner POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E make_directory "$<TARGET_FILE_DIR:chrono-ip-scanner>/data"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different ${chrono_ip_scanner_data} "$<TARGET_FILE_DIR:chrono-ip-scanner>/data")
install(FILES ${chrono_ip_scanner_data} DESTINATION data)

# The Japanese font (Noto Sans JP, OFL): files beside the program in fonts/, used only on a computer without a
# Japanese font (D-019). Files, not resources: 9 MB the program reads only when it needs them.
set(chrono_ip_scanner_japanese_fonts
    "${PROJECT_SOURCE_DIR}/fonts/NotoSansJP-Regular.otf"
    "${PROJECT_SOURCE_DIR}/fonts/NotoSansJP-Bold.otf")
add_custom_command(TARGET chrono-ip-scanner POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E make_directory "$<TARGET_FILE_DIR:chrono-ip-scanner>/fonts"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different ${chrono_ip_scanner_japanese_fonts} "$<TARGET_FILE_DIR:chrono-ip-scanner>/fonts")
install(FILES ${chrono_ip_scanner_japanese_fonts} DESTINATION fonts)
