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
# tests/CMakeLists.txt 1.1.70

# --- Version history ----------------------------------------------------
# v1.1.70: The first run's copy of the program's files goes to the build folder
# v1.1.69: Every test reads the program's files from the project's data folder
# v0.0.2: Initial release, adapted from Chrono Rename

# Every test: stopped after 20 seconds (G-27), and never a window on the screen.
function(chrono_ip_scanner_add_test name)
    add_test(NAME ${name} COMMAND ${name})
    set_tests_properties(${name} PROPERTIES
        TIMEOUT 20
        # The program's own files from the project, as a first run reads them (default_data.h).
        # The first run's copy for the person lands in the build folder, never in the real Documents folder.
        ENVIRONMENT "QT_QPA_PLATFORM=offscreen;CHRONO_IP_SCANNER_DATA=${PROJECT_SOURCE_DIR}/data;CHRONO_IP_SCANNER_DOCUMENTS=${CMAKE_CURRENT_BINARY_DIR}/documents"
    )
endfunction()

add_subdirectory(unit)
add_subdirectory(integration)
