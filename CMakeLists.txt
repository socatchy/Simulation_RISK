# Définir explicitement la politique CMP0072 à NEW pour utiliser GLVND par défaut
cmake_policy(SET CMP0072 NEW)

# Définir la préférence OpenGL pour GLVND
set(OpenGL_GL_PREFERENCE GLVND)

cmake_minimum_required(VERSION 3.5)

project(RiskRlSimulation VERSION 0.1 LANGUAGES CXX)

set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)


find_package(Qt6 REQUIRED COMPONENTS Widgets Concurrent)

#
# 1. FICHIERS SOURCES C++ (.cpp)
set(PROJECT_SOURCES
    main.cpp
    mainwindow.cpp
    territoire.cpp
    continent.cpp
    joueur.cpp
    partie.cpp
    carterisk.cpp
)

# 2. FICHIERS D'EN-TÊTE C++ (.h)
set(PROJECT_HEADERS
    mainwindow.h
    territoire.h
    continent.h
    joueur.h
    partie.h
    carterisk.h
)

# 3. FICHIERS D'INTERFACE UI (.ui)
set(PROJECT_FORMS
    mainwindow.ui
)

qt_add_executable(RiskRlSimulation
    MANUAL_FINALIZATION
    ${PROJECT_SOURCES}
    joueurIA.h
    joueurHumain.h
    joueurIA.cpp
    joueurHumain.cpp
    territoireItem.h
    qlearning.h qlearning.cpp
)

target_link_libraries(RiskRlSimulation PRIVATE Qt6::Widgets)
target_link_libraries(RiskRlSimulation PRIVATE Qt6::Widgets Qt6::Concurrent)


set_target_properties(RiskRlSimulation PROPERTIES
    MACOSX_BUNDLE_GUI_IDENTIFIER my.example.com
    MACOSX_BUNDLE_BUNDLE_VERSION ${PROJECT_VERSION}
    MACOSX_BUNDLE_SHORT_VERSION_STRING ${PROJECT_VERSION_MAJOR}.${PROJECT_VERSION_MINOR}
    MACOSX_BUNDLE TRUE
    WIN32_EXECUTABLE TRUE
)

install(TARGETS RiskRlSimulation
    BUNDLE DESTINATION .
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR})


if(QT_VERSION_MAJOR EQUAL 6)
    qt_finalize_executable(RiskRlSimulation)
endif()
