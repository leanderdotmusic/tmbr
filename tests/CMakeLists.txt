# Core unit tests (doctest). These build WITHOUT JUCE, so they also run on
# Linux CI or any machine with a C++17 compiler.

include(FetchContent)
set(DOCTEST_NO_INSTALL ON CACHE BOOL "" FORCE)
set(DOCTEST_WITH_TESTS OFF CACHE BOOL "" FORCE)
FetchContent_Declare(doctest
    GIT_REPOSITORY https://github.com/doctest/doctest.git
    GIT_TAG        v2.5.3        # pinned
    GIT_SHALLOW    TRUE)
FetchContent_MakeAvailable(doctest)

add_executable(tmbr_tests
    test_main.cpp
    test_engine.cpp
    test_fft.cpp
    test_modules.cpp
    test_membrane.cpp)
target_link_libraries(tmbr_tests PRIVATE tmbr_core doctest::doctest)

add_test(NAME tmbr_core_tests COMMAND tmbr_tests)
