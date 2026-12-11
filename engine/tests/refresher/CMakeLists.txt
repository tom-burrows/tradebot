add_executable(
    refresher_test
    refresher_test.cpp
)


## Refresher Stuff
add_library(refresher STATIC ScopedFile.cpp)

target_include_directories(refresher PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR})

target_link_libraries(refresher_test PRIVATE project_warnings)

target_link_libraries(
    refresher_test
    PRIVATE
    refresher
    GTest::gtest_main
)

gtest_discover_tests(refresher_test)