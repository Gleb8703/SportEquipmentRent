cmake_minimum_required(VERSION 3.16)

project(sportsEqSystem VERSION 0.1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets)

qt_standard_project_setup()

qt_add_executable(sportsEqSystem
    main.cpp
    Sourses/MainWindow.cpp
    Include/MainWindow.h
    mainwindow.ui
    Sourses/SportEquipment.cpp
    Sourses/RentalManager.cpp
    Include/Exceptions.h
    Include/TemplatesAndUtils.h
    Include/SportEquipment.h
    Include/RentalManager.h
    Include/FileManager.h
    Sourses/FileManager.cpp
)
target_include_directories(sportsEqSystem PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/Include
    ${CMAKE_CURRENT_SOURCE_DIR}/Sourses
)

target_link_libraries(sportsEqSystem PRIVATE Qt${QT_VERSION_MAJOR}::Widgets)

set_target_properties(sportsEqSystem PROPERTIES
    MACOSX_BUNDLE_BUNDLE_VERSION ${PROJECT_VERSION}
    MACOSX_BUNDLE_SHORT_VERSION_STRING ${PROJECT_VERSION_MAJOR}.${PROJECT_VERSION_MINOR}
    MACOSX_BUNDLE TRUE
    WIN32_EXECUTABLE TRUE
)

include(GNUInstallDirs)
install(TARGETS sportsEqSystem
    BUNDLE DESTINATION .
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)
