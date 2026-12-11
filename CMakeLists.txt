cmake_minimum_required(VERSION 3.16)
project(nir6client_att2 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

find_package(Qt6 COMPONENTS Core Gui Widgets Sql REQUIRED)

# 1. Отдельный модуль парсера
# 1. Модуль работы с БД
add_library(db_module STATIC
    src/db_connector/dbconnector.h
    src/db_connector/dbconnector.cpp
)
target_link_libraries(db_module PUBLIC Qt6::Sql Qt6::Core)
target_include_directories(db_module PUBLIC src/db_connector)

# 2. Отдельный модуль парсера
add_subdirectory(plx-parser)
target_link_libraries(plx_parser PUBLIC db_module)

# 3. Базовый модуль форм и справочников
add_library(base_ui STATIC
    src/base/basedictionary.h
    src/base/basedictionary.cpp
    src/base/universalentityform.h
    src/base/universalentityform.cpp
)
target_link_libraries(base_ui PUBLIC Qt6::Widgets db_module)
target_include_directories(base_ui PUBLIC 
    src/base 
    src/main_ui 
    src/load_management 
    src/dictionaries 
    src/db_connector
)

# 4. Модуль конкретных справочников
add_library(dictionaries STATIC
    src/dictionaries/departmentsdictionary.h
    src/dictionaries/departmentsdictionary.cpp
    src/dictionaries/disciplinedictionary.h
    src/dictionaries/disciplinedictionary.cpp
    src/dictionaries/financingsourcesdictionary.h
    src/dictionaries/financingsourcesdictionary.cpp
    src/dictionaries/groupdictionary.h
    src/dictionaries/groupdictionary.cpp
    src/dictionaries/hoursdictionary.h
    src/dictionaries/hoursdictionary.cpp
    src/dictionaries/learningplandictionary.h
    src/dictionaries/learningplandictionary.cpp
    src/dictionaries/lecturerdictionary.h
    src/dictionaries/lecturerdictionary.cpp
    src/dictionaries/postloaddictionary.h
    src/dictionaries/postloaddictionary.cpp
    src/dictionaries/powerdictionary.h
    src/dictionaries/powerdictionary.cpp
    src/dictionaries/specializationdictionary.h
    src/dictionaries/specializationdictionary.cpp
    src/dictionaries/titledictionary.h
    src/dictionaries/titledictionary.cpp
    src/dictionaries/userdictionary.h
    src/dictionaries/userdictionary.cpp
    src/dictionaries/workconditionsdictionary.h
    src/dictionaries/workconditionsdictionary.cpp
)
target_link_libraries(dictionaries PUBLIC base_ui)
target_include_directories(dictionaries PUBLIC src/dictionaries .)

# 5. Модуль распределения учебной нагрузки
add_library(load_management STATIC
    src/load_management/loaddistributor.h
    src/load_management/loaddistributor.cpp
    src/load_management/loaddistributormodel.h
    src/load_management/loaddistributormodel.cpp
    src/load_management/loadrowsbuilder.h
    src/load_management/loadrowsbuilder.cpp
    src/load_management/loadsplitform.h
    src/load_management/loadsplitform.cpp
    src/load_management/newloadform.h
    src/load_management/newloadform.cpp
    src/load_management/newstreamform.h
    src/load_management/newstreamform.cpp
    src/load_management/teacherdelegate.h
    src/load_management/teacherdelegate.cpp
)
target_link_libraries(load_management PUBLIC Qt6::Widgets db_module base_ui)
target_include_directories(load_management PUBLIC src/load_management)

# 6. Финальный исполняемый файл
add_executable(nir6client_att2
    main.cpp
    src/main_ui/mainwindow.h
    src/main_ui/mainwindow.cpp
)

target_link_libraries(nir6client_att2 PRIVATE
    Qt6::Widgets
    dictionaries
    load_management
    plx_parser
)

# 7. Тесты (запуск через ctest)
enable_testing()
add_subdirectory(tests)

include(GNUInstallDirs)
install(TARGETS nir6client_att2
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)

include(InstallRequiredSystemLibraries)

set(CPACK_PACKAGE_NAME "LoadDistributor")
set(CPACK_PACKAGE_VENDOR "LoadDistributor")
set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "Учебный распределитель нагрузки")
set(CPACK_PACKAGE_INSTALL_DIRECTORY "LoadDistributor")
set(CPACK_PACKAGE_VERSION "1.0.0")
set(CPACK_GENERATOR "ZIP")
if (WIN32)
    set(CPACK_GENERATOR "ZIP;NSIS")
    set(CPACK_NSIS_DISPLAY_NAME "LoadDistributor")
    set(CPACK_NSIS_PACKAGE_NAME "LoadDistributor")
    set(CPACK_NSIS_ENABLE_UNINSTALL_BEFORE_INSTALL ON)
endif()

if (WIN32)
    install(SCRIPT "${CMAKE_SOURCE_DIR}/cmake/DeployQt.cmake")
endif()

include(CPack)
