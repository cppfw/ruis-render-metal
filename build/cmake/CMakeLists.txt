cmake_minimum_required(VERSION 3.30)

set(name ruis-render-metal)
project(${name})

# No Metal renderer for non-Apple platforms (macOS and iOS only).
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
)

# declare the metal-cpp library (header-only, vendored third-party)
myci_declare_library(metal-cpp
    PUBLIC_INCLUDE_DIRECTORIES
        ../../src_deps/metal-cpp
    INSTALL_INCLUDE_DIRECTORIES
        ../../src_deps/metal-cpp/
    NO_EXPORT
    NO_FORMAT
)

myci_declare_library(${name}
    SOURCES
        ${srcs}
    PUBLIC_INCLUDE_DIRECTORIES
        ../../src
    INSTALL_INCLUDE_DIRECTORIES
        ../../src/${dir_name}
    DEPENDENCIES
        rasterimage
        r4
        utki
        ruis
        ${PROJECT_NAME}::metal-cpp
    NO_EXPORT
)

# export both libraries
myci_export(
    TARGETS
        ${PROJECT_NAME}
        metal-cpp
)

# Foundation is linked because the vendored metal-cpp headers pull in the
# Objective-C Foundation interop (NSBundle/NSProcessInfo/...), which consumers
# of the static library need to resolve at link time.
target_link_libraries(${name} PUBLIC
    "-framework Metal"
    "-framework QuartzCore"
    "-framework Foundation"
)
