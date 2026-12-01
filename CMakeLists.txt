cmake_minimum_required(VERSION 3.16)
project(PlantGame LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets)

# core/ khong phu thuoc Qt: dung chung cho game va test
add_library(pg_core STATIC
    core/Plant.cpp core/PlantFactory.cpp
    core/Garden.cpp core/Player.cpp
    core/LevelSystem.cpp core/Inventory.cpp core/Clock.cpp
)
target_include_directories(pg_core PUBLIC ${CMAKE_SOURCE_DIR})

add_executable(PlantGame
    main.cpp
    MainWindow.h MainWindow.cpp
    ui/GameView.h ui/GameView.cpp
    ui/SlotWidget.h ui/SlotWidget.cpp
)

file(GLOB_RECURSE ASSET_FILES RELATIVE ${CMAKE_SOURCE_DIR} CONFIGURE_DEPENDS assets/*.png)
qt_add_resources(PlantGame "assets" PREFIX "/" FILES ${ASSET_FILES})

target_link_libraries(PlantGame PRIVATE Qt6::Widgets pg_core)

add_executable(core_test tests/test_plant.cpp)
target_link_libraries(core_test PRIVATE pg_core)
