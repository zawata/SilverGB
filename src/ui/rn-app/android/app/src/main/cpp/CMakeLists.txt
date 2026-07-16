cmake_minimum_required(VERSION 3.13)
project(appmodules)

# Path back to src/ui/rn-app/cpp from android/app/src/main/cpp.
set(RN_APP_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/../../../../..")
set(SILVERGB_CPP_DIR "${RN_APP_ROOT}/cpp")

# Stub core. Built as a static lib here so its sources don't get globbed
# into the override_cpp_SRC list that ReactNative-application.cmake uses.
add_library(silvergb_core STATIC "${SILVERGB_CPP_DIR}/core_stub.cpp")
target_include_directories(silvergb_core PUBLIC "${SILVERGB_CPP_DIR}")

# Standard RN application setup. Globs *.cpp in this directory plus the
# autolinking-generated sources, links them all into a shared lib named
# after this CMake project (so libappmodules.so).
include("${REACT_ANDROID_DIR}/cmake-utils/ReactNative-application.cmake")

# Splice our JSI bridge into appmodules.
target_sources(${CMAKE_PROJECT_NAME} PRIVATE "${SILVERGB_CPP_DIR}/CoreLogicJsi.cpp")
target_include_directories(${CMAKE_PROJECT_NAME} PRIVATE "${SILVERGB_CPP_DIR}")
target_link_libraries(${CMAKE_PROJECT_NAME} silvergb_core)
