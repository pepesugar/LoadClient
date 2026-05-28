cmake_minimum_required(VERSION 3.16)

project(nir6client_att2 LANGUAGES CXX)

set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Core Widgets)
find_package(Qt6 REQUIRED COMPONENTS Core Widgets)

add_executable(nir6client_att2
  main.cpp

  postloaddictionary.h postloaddictionary.cpp
  sqliteconnector.h sqliteconnector.cpp
  workconditionsdictionary.h workconditionsdictionary.cpp
  departmentsdictionary.h departmentsdictionary.cpp
  basedictionary.h basedictionary.cpp
  groupdictionary.h groupdictionary.cpp
  powerdictionary.h powerdictionary.cpp
  financingsourcesdictionary.h financingsourcesdictionary.cpp
  learningplandictionary.h learningplandictionary.cpp
  specializationdictionary.h specializationdictionary.cpp
  lecturerdictionary.h lecturerdictionary.cpp
  disciplinedictionary.h disciplinedictionary.cpp
  learningformdictionary.h learningformdictionary.cpp
  attestformdictionary.h attestformdictionary.cpp
  titledictionary.h titledictionary.cpp
  userdictionary.h userdictionary.cpp
  loaddistributor.h loaddistributor.cpp
  loaddistributormodel.h loaddistributormodel.cpp
  teacherdelegate.h teacherdelegate.cpp
  plx-parser/plxparser.h plx-parser/plxparser.cpp
  mainwindow.cpp
  mainwindow.h
  universalentityform.h universalentityform.cpp
)
target_link_libraries(nir6client_att2 PRIVATE Qt6::Core Qt6::Widgets sqlite3)

include(GNUInstallDirs)
install(TARGETS nir6client_att2
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)

if (WIN32)
  set_target_properties(${PROJECT_NAME} PROPERTIES LINK_FLAGS "-Wl,-subsystem,console")
endif()
