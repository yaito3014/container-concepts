cmake_minimum_required(VERSION 3.24)

if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    if(NOT DEFINED CMAKE_PROJECT_TOP_LEVEL_INCLUDES)
        set(CMAKE_PROJECT_TOP_LEVEL_INCLUDES
            "${CMAKE_CURRENT_LIST_DIR}/cmake/dependencies.cmake"
        )
    endif()
endif()

project(yk-container-concepts VERSION 0.0.1 LANGUAGES CXX)

add_library(yk_container_concepts INTERFACE)

target_compile_features(yk_container_concepts INTERFACE cxx_std_20)

file(
    GLOB_RECURSE YK_CONTAINER_CONCEPTS_PUBLIC_HEADERS
    CONFIGURE_DEPENDS
    include/*.hpp
)

target_sources(
    yk_container_concepts
    INTERFACE
        FILE_SET yk_container_concepts_public_headers
            TYPE HEADERS
            BASE_DIRS include
            FILES ${YK_CONTAINER_CONCEPTS_PUBLIC_HEADERS}
)

set_target_properties(
    yk_container_concepts
    PROPERTIES EXPORT_NAME container_concepts
)
add_library(yk::container_concepts ALIAS yk_container_concepts)

option(
    YK_CONTAINER_CONCEPTS_BUILD_TESTING
    "build test"
    ${PROJECT_IS_TOP_LEVEL}
)
if(YK_CONTAINER_CONCEPTS_BUILD_TESTING)
    enable_testing()
    add_subdirectory(test)
endif()

option(
    YK_CONTAINER_CONCEPTS_INSTALL
    "generate install rules for yk-container-concepts"
    ${PROJECT_IS_TOP_LEVEL}
)

if(YK_CONTAINER_CONCEPTS_INSTALL)
    include(GNUInstallDirs)
    include(CMakePackageConfigHelpers)

    set(YK_CONTAINER_CONCEPTS_INSTALL_CMAKEDIR
        ${CMAKE_INSTALL_LIBDIR}/cmake/yk-container-concepts
    )

    install(
        TARGETS yk_container_concepts
        EXPORT yk-container-concepts-targets
        FILE_SET yk_container_concepts_public_headers
            DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}
    )

    install(
        EXPORT yk-container-concepts-targets
        FILE yk-container-concepts-targets.cmake
        NAMESPACE yk::
        DESTINATION ${YK_CONTAINER_CONCEPTS_INSTALL_CMAKEDIR}
    )

    configure_package_config_file(
        cmake/yk-container-concepts-config.cmake.in
        ${CMAKE_CURRENT_BINARY_DIR}/yk-container-concepts-config.cmake
        INSTALL_DESTINATION ${YK_CONTAINER_CONCEPTS_INSTALL_CMAKEDIR}
    )

    write_basic_package_version_file(
        ${CMAKE_CURRENT_BINARY_DIR}/yk-container-concepts-config-version.cmake
        COMPATIBILITY SameMajorVersion
        ARCH_INDEPENDENT
    )

    install(
        FILES
            ${CMAKE_CURRENT_BINARY_DIR}/yk-container-concepts-config.cmake
            ${CMAKE_CURRENT_BINARY_DIR}/yk-container-concepts-config-version.cmake
        DESTINATION ${YK_CONTAINER_CONCEPTS_INSTALL_CMAKEDIR}
    )
endif()
