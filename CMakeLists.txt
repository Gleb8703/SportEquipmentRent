cmake_minimum_required(VERSION 3.16)

project(sportsEqSystem VERSION 0.1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets Network)

qt_standard_project_setup()

qt_add_executable(sportsEqSystem
    main.cpp
    Include/MainWindow.h
    Sourses/MainWindow.cpp
    Include/Exceptions.h
    # Include/RentalException.h
    # Sourses/RentalException.cpp
    # Include/InvalidDataException.h
    # Sourses/InvalidDataException.cpp
    # Include/RentalStateException.h
    # Sourses/RentalStateException.cpp
    # Include/FileIOException.h
    # Sourses/FileIOException.cpp

    Include/Client.h
    Sourses/Client.cpp
    Include/Tariff.h
    Sourses/Tariff.cpp
    Include/ReturnCalculation.h
    Sourses/ReturnCalculation.cpp

    Include/EquipmentCategory.h
    Sourses/EquipmentCategory.cpp
    Include/WinterCategory.h
    Sourses/WinterCategory.cpp
    Include/CyclingCategory.h
    Sourses/CyclingCategory.cpp
    Include/WaterCategory.h
    Sourses/WaterCategory.cpp

    Include/EquipmentState.h
    Sourses/EquipmentState.cpp
    Include/AvailableState.h
    Sourses/AvailableState.cpp
    Include/RentedState.h
    Sourses/RentedState.cpp

    Include/SportEquipment.h
    Sourses/SportEquipment.cpp
    Include/Rental.h
    Sourses/Rental.cpp

    Include/IEquipmentRepository.h
    Include/EquipmentRepository.h
    Sourses/EquipmentRepository.cpp
    Include/IRentalRepository.h
    Include/RentalRepository.h
    Sourses/RentalRepository.cpp

    Include/OperationLogger.h
    Sourses/OperationLogger.cpp
    Include/IStateStorage.h
    Include/FileStateStorage.h
    Sourses/FileStateStorage.cpp
    Include/FileLogWriter.h
    Sourses/FileLogWriter.cpp
    Include/IReportGenerator.h
    Include/TextReportGenerator.h
    Sourses/TextReportGenerator.cpp

    Include/RentalService.h
    Sourses/RentalService.cpp

    Include/UserRole.h
    Include/User.h
    Include/AuthService.h
    Include/LoginDialog.h

    Sourses/User.cpp
    Sourses/AuthService.cpp
    Sourses/LoginDialog.cpp

    Sourses/PdfReportGenerator.cpp

    Include/PdfReportGenerator.h

    Sourses/WeatherService.cpp
    Include/WeatherService.h
)

target_include_directories(sportsEqSystem PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/Include
    ${CMAKE_CURRENT_SOURCE_DIR}/Sourses
)

target_link_libraries(sportsEqSystem PRIVATE
    Qt${QT_VERSION_MAJOR}::Widgets
    Qt${QT_VERSION_MAJOR}::Network
)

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