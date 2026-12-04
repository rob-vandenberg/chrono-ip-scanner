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
# ChronoIpScannerBuild.cmake 1.2.105

# --- Version history ----------------------------------------------------
# v1.2.105: Windows (D-017): MSVC warnings, D-Bus on Linux only, the Windows libraries
# v0.0.2: Initial release, adapted from Chrono Rename

# The build settings every target of our own shares: warnings treated as errors, so a clean build is checked by the
# build itself, and the sanitizer build when CHRONO_IP_SCANNER_SANITIZE is on.

if(CHRONO_IP_SCANNER_SANITIZE)
    add_compile_options(-fsanitize=address,undefined -fno-omit-frame-pointer -fno-sanitize-recover=undefined)
    add_link_options(-fsanitize=address,undefined)
endif()

function(chrono_ip_scanner_strict_warnings target)
    if(MSVC)
        # Windows (D-017): the compiler's own words for the same.
        target_compile_options(${target} PRIVATE /W4 /WX)
    else()
        target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic -Werror)
    endif()
endfunction()
