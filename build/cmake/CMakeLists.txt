cmake_minimum_required(VERSION 3.30)

set(name ruis-render-metal)
project(${name})

# No Metal renderer for non-Apple platforms.
# NOTE: this check should go after project() declaration because IOS/APPLE variables are initialized only then.
if(NOT APPLE)
    return()
endif()

set(dir_name ruis)

# !!! find_package must go after project() declaration !!!
# Otherwise VCPKG does not set the CMAKE_PREFIX_PATH to find packages.
find_package(myci CONFIG REQUIRED)

set(srcs)
myci_add_source_files(srcs
    DIRECTORY
        ../../src/${dir_name}
    RECURSIVE
    PATTERNS
        "*.cpp" "*.hpp"
)

myci_declare_library(${name}
    SOURCES
        ${srcs}
    PRIVATE_INCLUDE_DIRECTORIES
        ../../vendor/metal-cpp
    PUBLIC_INCLUDE_DIRECTORIES
        ../../src
        ../../vendor/metal-cpp
    INSTALL_INCLUDE_DIRECTORIES
        ../../src/${dir_name}
    DEPENDENCIES
        rasterimage
        r4
        utki
        ruis
)

target_link_libraries(${name} PUBLIC
    "-framework Metal"
    "-framework QuartzCore"
)
