# Architecture of Chrono IP Scanner

C++20 with Qt 6 Widgets, built with CMake (`cmake -S . -B build -G Ninja`, `cmake --build build`, `ctest --test-dir
build`).

1. `src/core/`: what the program does without any window (the scanner, ranges, files). Never includes Qt Widgets.
2. `src/ui/`: the windows. `app_setup` (names, Noto fonts, `-nograb`), `single_instance` (one running program per
   person, through a local socket that also carries the Wayland activation token), `main_window`.
3. `src/app/main.cpp`: the start: `-nograb`, single instance, the settings file
   (`~/.config/chrono-ip-scanner/chrono-ip-scanner.conf`), the translation, the main window.
4. `cmake/`: the shared warnings (errors) and the Poedit translation build (`update_translations`).
5. `tests/unit/` and `tests/integration/`: Qt Test, offscreen, 20 seconds at most each.
