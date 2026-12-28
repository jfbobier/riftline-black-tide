# SPDX-License-Identifier: MIT
add_executable(Riftline WIN32 src/main.cpp)
target_link_libraries(Riftline PRIVATE Riftline::Engine)
add_executable(Showcase EXCLUDE_FROM_ALL tools/Showcase.cpp)
target_link_libraries(Showcase PRIVATE Riftline::Engine)
set_target_properties(Riftline Showcase PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_SOURCE_DIR}")
