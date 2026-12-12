file(GLOB KODAMA_TEST_SOURCES CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/*.cpp)

add_executable(KodamaTests ${KODAMA_TEST_SOURCES})
target_link_libraries(KodamaTests PRIVATE KodamaCore Catch2::Catch2)
kotoba_ui_add_to(KodamaTests)
target_compile_definitions(KodamaTests PRIVATE
    JUCE_STANDALONE_APPLICATION=0
    JUCE_MODAL_LOOPS_PERMITTED=0)

include(Catch)
catch_discover_tests(KodamaTests DISCOVERY_MODE PRE_TEST)
