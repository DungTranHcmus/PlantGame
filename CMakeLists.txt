cmake_minimum_required(VERSION 3.16)
project(PlantGame LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets)

add_executable(PlantGame
    main.cpp
    MainWindow.h MainWindow.cpp
    core/Game.h core/Game.cpp
)

file(GLOB_RECURSE ASSET_FILES RELATIVE ${CMAKE_SOURCE_DIR} CONFIGURE_DEPENDS assets/*.png)
qt_add_resources(PlantGame "assets" PREFIX "/" FILES ${ASSET_FILES})

target_link_libraries(PlantGame PRIVATE Qt6::Widgets)
add_executable(core_test tests/test_plant.cpp core/Plant.cpp core/PlantFactory.cpp)