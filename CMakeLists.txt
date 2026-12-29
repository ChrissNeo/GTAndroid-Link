cmake_minimum_required(VERSION 3.21)
project(GTAndroidLink CXX)

if(NOT CMAKE_SIZEOF_VOID_P EQUAL 8)
  message(FATAL_ERROR "ViceHook plugins are x64 only")
endif()

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")  # no VC++ redist needed

set(VICEHOOK_SDK "${CMAKE_SOURCE_DIR}/SDK" CACHE PATH "ViceHook SDK folder (inc/ and lib/)")

# The version is the VERSION file at the root; the code gets it as a define.
file(READ "${CMAKE_SOURCE_DIR}/VERSION" GTAL_VERSION)
string(STRIP "${GTAL_VERSION}" GTAL_VERSION)
# The version resource is the template with the version filled in.
execute_process(COMMAND python3 tools/version.py rc src/version.rc ${CMAKE_BINARY_DIR}/version.rc)
execute_process(COMMAND python3 tools/version.py h ${CMAKE_BINARY_DIR}/version.h)

add_library(GTAndroidLink SHARED
  src/main.cpp
  src/notifications.cpp
  src/reply.cpp
  src/ui.cpp
  src/util.cpp
  ${CMAKE_BINARY_DIR}/version.rc
)
set_target_properties(GTAndroidLink PROPERTIES SUFFIX ".asi")
target_include_directories(GTAndroidLink PRIVATE "${VICEHOOK_SDK}/inc" "src")
target_link_libraries(GTAndroidLink PRIVATE "${VICEHOOK_SDK}/lib/ViceHook.lib" ole32 oleaut32 shell32 user32)
target_include_directories(GTAndroidLink PRIVATE "${CMAKE_BINARY_DIR}")
target_compile_definitions(GTAndroidLink PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN)
target_compile_options(GTAndroidLink PRIVATE /W4 /utf-8)
