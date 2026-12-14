add_executable(
    refresher_test
    refresher_test.cpp
)

target_link_libraries(refresher_test PRIVATE project_warnings)

add_library(scopedFile STATIC ScopedFile.cpp)
add_library(buffer STATIC Buffer.cpp)

target_include_directories(scopedFile PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR})
target_include_directories(buffer PUBLIC 
    ${CMAKE_CURRENT_SOURCE_DIR})

target_link_libraries(
    refresher_test
    PRIVATE
    scopedFile
    buffer
    GTest::gtest_main
)

gtest_discover_tests(refresher_test)