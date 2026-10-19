if (NOT WIN32)
    return()
endif()

find_program(WINDEPLOYQT_EXECUTABLE
    NAMES windeployqt windeployqt6
    REQUIRED
)

set(_installed_executable
    "$ENV{DESTDIR}${CMAKE_INSTALL_PREFIX}/bin/nir6client_att2.exe"
)

if (NOT EXISTS "${_installed_executable}")
    message(FATAL_ERROR "Installed application was not found: ${_installed_executable}")
endif()

execute_process(
    COMMAND "${WINDEPLOYQT_EXECUTABLE}"
        --release
        --no-translations
        --no-system-d3d-compiler
        "${_installed_executable}"
    RESULT_VARIABLE _windeployqt_result
    OUTPUT_VARIABLE _windeployqt_output
    ERROR_VARIABLE _windeployqt_error
)

if (NOT _windeployqt_result EQUAL 0)
    message(FATAL_ERROR
        "windeployqt failed with code ${_windeployqt_result}\n"
        "${_windeployqt_output}\n${_windeployqt_error}"
    )
endif()
