cmake_minimum_required(VERSION 3.21)
project(GAV VERSION 0.9.2 LANGUAGES CXX)

option(GAV_NETWORK "Build network play" ON)
find_package(SDL2 CONFIG REQUIRED)
find_package(SDL2_image CONFIG REQUIRED)
if(GAV_NETWORK)
  find_package(SDL2_net CONFIG REQUIRED)
endif()

file(GLOB GAV_SOURCES CONFIGURE_DEPENDS
  "*.cpp" "menu/*.cpp" "automa/*.cpp" "net/*.cpp")
add_executable(gav ${GAV_SOURCES})
target_compile_features(gav PRIVATE cxx_std_11)
target_include_directories(gav PRIVATE . menu automa net)
target_compile_definitions(gav PRIVATE AUDIO)
if(WIN32)
  target_compile_definitions(gav PRIVATE WIN32 NOMINMAX _CRT_SECURE_NO_WARNINGS)
  target_link_libraries(gav PRIVATE SDL2::SDL2main)
endif()
target_link_libraries(gav PRIVATE SDL2::SDL2 SDL2_image::SDL2_image)
if(GAV_NETWORK)
  target_link_libraries(gav PRIVATE SDL2_net::SDL2_net)
else()
  target_compile_definitions(gav PRIVATE NONET)
endif()
if(MSVC)
  target_compile_options(gav PRIVATE /W3)
else()
  target_compile_options(gav PRIVATE -Wall -Wextra)
endif()
if(WIN32)
  add_custom_command(TARGET gav POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
      $<TARGET_RUNTIME_DLLS:gav> $<TARGET_FILE_DIR:gav>
    COMMAND_EXPAND_LISTS)
endif()
add_custom_command(TARGET gav POST_BUILD
  COMMAND ${CMAKE_COMMAND} -E copy_directory
    "${CMAKE_CURRENT_SOURCE_DIR}/themes" "$<TARGET_FILE_DIR:gav>/themes")
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/sounds")
  add_custom_command(TARGET gav POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
      "${CMAKE_CURRENT_SOURCE_DIR}/sounds" "$<TARGET_FILE_DIR:gav>/sounds")
endif()
set_property(TARGET gav PROPERTY VS_DEBUGGER_WORKING_DIRECTORY "$<TARGET_FILE_DIR:gav>")

include(CTest)
if(BUILD_TESTING)
  add_executable(original_sound_test tests/original_sound.cpp OriginalSound.cpp)
  add_executable(original_lifecycle_test tests/original_lifecycle.cpp OriginalMatch.cpp)
  foreach(test_target original_sound_test original_lifecycle_test)
    target_include_directories(${test_target} PRIVATE .)
    target_compile_features(${test_target} PRIVATE cxx_std_11)
    # These existing regressions use assert, including in Release builds.
    if(MSVC)
      target_compile_options(${test_target} PRIVATE /UNDEBUG)
    else()
      target_compile_options(${test_target} PRIVATE -UNDEBUG)
    endif()
  endforeach()
  add_test(NAME original_sound COMMAND original_sound_test)
  add_test(NAME original_lifecycle COMMAND original_lifecycle_test)
endif()
