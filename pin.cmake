# Configure with -DCMAKE_PROJECT_INCLUDE=/absolute/path/to/pin.cmake.
if(PROJECT_NAME STREQUAL "NotepadNext" AND CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    find_package(Qt6 REQUIRED COMPONENTS Test)
    function(add_toolbar_check)
        target_sources(NotepadNext PRIVATE "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/pin.cpp")
        target_link_libraries(NotepadNext PRIVATE Qt6::Test)
    endfunction()
    cmake_language(DEFER CALL add_toolbar_check)
endif()
