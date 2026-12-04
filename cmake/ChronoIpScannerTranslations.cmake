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
# ChronoIpScannerTranslations.cmake 1.3.110

# --- Version history ----------------------------------------------------
# v1.3.110: Qt's own texts carried for every language: Qt's files, and our own for pt_PT and nb (changelist BV)
# v0.0.2: Initial release, adapted from Chrono Rename

# Translations with Poedit (REQUIREMENTS.md, Part A section 6). US English is written in the code; every other
# language is a .po file in translations/, made in Poedit from the template translations/chrono-ip-scanner.pot.
#
#   cmake --build build --target update_translations
#       gathers every text of the code into translations/chrono-ip-scanner.ts (Qt's own format) and from that
#       writes translations/chrono-ip-scanner.pot, the template Poedit opens.
#
# Every translations/chrono-ip-scanner_<language>.po is compiled at build time and carried inside the program,
# under :/i18n, with Qt's own texts in that language (buttons, the file and print windows, key names) beside it as
# qtbase_<language>.qm: Qt's file where Qt has the language, our own translations/qt/qtbase_<language>.ts where it
# has not (pt_PT, nb), so Qt's texts never fall back to English. English needs none: Qt's texts are English.

set(CHRONO_IP_SCANNER_TRANSLATIONS_DIR "${PROJECT_SOURCE_DIR}/translations")

add_custom_target(update_translations
    COMMAND Qt6::lupdate -silent -locations relative -extensions cpp,h
            "${PROJECT_SOURCE_DIR}/src"
            -ts "${CHRONO_IP_SCANNER_TRANSLATIONS_DIR}/chrono-ip-scanner.ts"
    COMMAND Qt6::lconvert -i "${CHRONO_IP_SCANNER_TRANSLATIONS_DIR}/chrono-ip-scanner.ts"
            -o "${CHRONO_IP_SCANNER_TRANSLATIONS_DIR}/chrono-ip-scanner.pot" -of pot
    WORKING_DIRECTORY "${PROJECT_SOURCE_DIR}"
    COMMENT "Gathering the texts into translations/chrono-ip-scanner.ts and chrono-ip-scanner.pot"
    VERBATIM
)

# Compiles every .po into a .qm and carries them inside the given target.
function(chrono_ip_scanner_add_translations target)
    file(GLOB po_files CONFIGURE_DEPENDS "${CHRONO_IP_SCANNER_TRANSLATIONS_DIR}/chrono-ip-scanner_*.po")
    set(qm_files "")
    foreach(po_file IN LISTS po_files)
        get_filename_component(name "${po_file}" NAME_WE)
        set(qm_file "${CMAKE_CURRENT_BINARY_DIR}/i18n/${name}.qm")
        add_custom_command(
            OUTPUT "${qm_file}"
            COMMAND Qt6::lconvert -i "${po_file}" -o "${qm_file}" -of qm
            DEPENDS "${po_file}"
            VERBATIM
        )
        list(APPEND qm_files "${qm_file}")
        string(REGEX REPLACE "^chrono-ip-scanner_" "" code "${name}")
        if(code MATCHES "^en")
            continue()
        endif()
        set(qt_qm "${CMAKE_CURRENT_BINARY_DIR}/i18n/qtbase_${code}.qm")
        set(own_ts "${CHRONO_IP_SCANNER_TRANSLATIONS_DIR}/qt/qtbase_${code}.ts")
        set(qt_shipped "${QT6_INSTALL_PREFIX}/${QT6_INSTALL_TRANSLATIONS}/qtbase_${code}.qm")
        if(EXISTS "${own_ts}")
            add_custom_command(
                OUTPUT "${qt_qm}"
                COMMAND Qt6::lconvert -i "${own_ts}" -o "${qt_qm}" -of qm
                DEPENDS "${own_ts}"
                VERBATIM
            )
        elseif(EXISTS "${qt_shipped}")
            configure_file("${qt_shipped}" "${qt_qm}" COPYONLY)
        else()
            message(FATAL_ERROR "Qt's own texts in '${code}' are missing: ${qt_shipped}")
        endif()
        list(APPEND qm_files "${qt_qm}")
    endforeach()
    if(qm_files)
        qt_add_resources(${target} chrono_ip_scanner_translations
            PREFIX "/i18n"
            BASE "${CMAKE_CURRENT_BINARY_DIR}/i18n"
            FILES ${qm_files}
        )
    endif()
endfunction()
