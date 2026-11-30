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
# src/ui/CMakeLists.txt 0.0.2

# --- Version history ----------------------------------------------------
# v0.0.2: Initial release

# The windows, in Qt Widgets. They only call the core.
qt_add_library(chrono_ip_scanner_ui OBJECT
    app_setup.cpp
    app_setup.h
    main_window.cpp
    main_window.h
    single_instance.cpp
    single_instance.h
)
target_include_directories(chrono_ip_scanner_ui PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(chrono_ip_scanner_ui PUBLIC chrono_ip_scanner_core Qt6::Widgets Qt6::Svg Qt6::Network)
qt_add_resources(chrono_ip_scanner_ui chrono_ip_scanner_assets
    PREFIX "/"
    BASE "${PROJECT_SOURCE_DIR}"
    FILES
        "${PROJECT_SOURCE_DIR}/fonts/NotoSans-Regular.ttf"
        "${PROJECT_SOURCE_DIR}/fonts/NotoSans-Bold.ttf"
        "${PROJECT_SOURCE_DIR}/fonts/NotoSansMono-Regular.ttf"
)
chrono_ip_scanner_strict_warnings(chrono_ip_scanner_ui)
