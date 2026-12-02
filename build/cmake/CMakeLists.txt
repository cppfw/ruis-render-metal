cmake_minimum_required(VERSION 3.30)

set(name ruis-render-metal)
project(${name})

# !!! find_package must go after project() declaration !!!
# Otherwise VCPKG does not set the CMAKE_PREFIX_PATH to find packages.
find_package(myci CONFIG REQUIRED)

# Dummy for now: no sources yet.
set(srcs)

myci_declare_library(${name}
    SOURCES
        ${srcs}
    DEPENDENCIES
        ruis
)
