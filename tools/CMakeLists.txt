# Developer tools (no JUCE): offline renderer and CPU benchmark.
add_executable(tmbr_render render.cpp)
target_link_libraries(tmbr_render PRIVATE tmbr_core)

add_executable(tmbr_bench bench.cpp)
target_link_libraries(tmbr_bench PRIVATE tmbr_core)
