cmake_minimum_required(VERSION 3.16)

project(FreightRates VERSION 0.1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets Test)

qt_standard_project_setup()

# NOTE: always add .h files for Qt CMake projects
qt_add_executable(FreightRates
    main.cpp
    mainwindow.cpp
    mainwindow.h
    mainwindow.ui
    FreightTypes.h
    FreightEngine.h
    FreightEngine.cpp
    TariffLoader.h
    TariffLoader.cpp
)

target_link_libraries(FreightRates PRIVATE Qt${QT_VERSION_MAJOR}::Widgets)

set_target_properties(FreightRates PROPERTIES
    MACOSX_BUNDLE_BUNDLE_VERSION ${PROJECT_VERSION}
    MACOSX_BUNDLE_SHORT_VERSION_STRING ${PROJECT_VERSION_MAJOR}.${PROJECT_VERSION_MINOR}
    MACOSX_BUNDLE TRUE
    WIN32_EXECUTABLE TRUE
)

include(GNUInstallDirs)
install(TARGETS FreightRates
    BUNDLE DESTINATION .
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)

#########################################################
# Qt Test: Built in unit testing framework              #
# note: keep the existing 'qt_add_executable' above.    #
#       CMake lets one project build BOTH main GUI app  #
#       and test runner executables side by side.       #
#########################################################
qt_add_executable(FreightTests
    Tests/test_freight.cpp
    FreightEngine.cpp
    FreightEngine.h
    FreightTypes.h
    TariffLoader.cpp
    TariffLoader.h
)

target_link_libraries(FreightTests PRIVATE Qt6::Core Qt6::Test)
############################ END TEST ############################

# Allow CMake to automatically copy tariffs/ folder next to FreightRates.exe
add_custom_command(TARGET FreightRates POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
    "${CMAKE_SOURCE_DIR}/tariffs"
    "$<TARGET_FILE_DIR:FreightRates>/tariffs"
)