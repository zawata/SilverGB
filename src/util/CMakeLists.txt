add_library(util
        "file.cpp"
        "log.cpp")

set_target_properties(util PROPERTIES POSITION_INDEPENDENT_CODE ON)

find_package(ZLIB REQUIRED)

target_include_directories(util
        PRIVATE "."
        PUBLIC "../")

target_link_libraries(util
        PRIVATE ZLIB::ZLIB
        PRIVATE nowide::nowide)