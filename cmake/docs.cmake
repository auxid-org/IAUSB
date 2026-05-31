find_package(Doxygen)
find_package(Python3 COMPONENTS Interpreter)

if(DOXYGEN_FOUND AND Python3_FOUND)
    add_custom_target(iausb-docs
        COMMAND ${Python3_EXECUTABLE} -m mkdocs build
            -f ${CMAKE_SOURCE_DIR}/docs/mkdocs.yml
        WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}/docs
        COMMENT "Building MkDocs site (mkdoxy API + prose)"
    )

    add_custom_target(iausb-docs-serve
        COMMAND ${Python3_EXECUTABLE} -m mkdocs serve
            -f ${CMAKE_SOURCE_DIR}/docs/mkdocs.yml
        WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}/docs
        COMMENT "Serve MkDocs site locally"
    )
else()
    if(NOT DOXYGEN_FOUND)
        message(STATUS "Doxygen not found; docs targets unavailable")
    endif()
    if(NOT Python3_FOUND)
        message(STATUS "Python3 not found; docs targets unavailable")
    endif()
endif()
