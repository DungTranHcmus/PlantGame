cmake_minimum_required(VERSION 3.16)
project(PlantGame LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets Multimedia)

# core/ khong phu thuoc Qt: dung chung cho game va test
add_library(pg_core STATIC
    core/Plant.cpp core/PlantFactory.cpp core/Garden.cpp core/Player.cpp
    core/LevelSystem.cpp core/Inventory.cpp core/Clock.cpp
    core/Shop.cpp core/PestEvent.cpp core/GameManager.cpp
    core/SaveManager.cpp core/AuthManager.cpp core/DailyQuests.cpp core/BugHunt.cpp
    core/Collection.cpp core/Achievements.cpp
)
target_include_directories(pg_core PUBLIC ${CMAKE_SOURCE_DIR})

add_executable(PlantGame
    main.cpp
    MainWindow.h MainWindow.cpp
    # --- giao dien cua ban ---
    ui/GameView.h ui/GameView.cpp
    ui/CoverBackground.h
    ui/SlotSelectScreen.h ui/SlotSelectScreen.cpp
    ui/TransitionOverlay.h ui/TransitionOverlay.cpp
    ui/SlotWidget.h ui/SlotWidget.cpp
    ui/QtPasswordHasher.h
    # --- giao dien pixel-art (nguoi khac lam) ---
    ui/PixelTheme.h ui/PixelTheme.cpp ui/PixelIcons.cpp
    ui/PixelWidgets.h ui/PixelWidgets.cpp
    ui/PlantView.h ui/PlantView.cpp
    ui/GameScreen.h ui/GameScreen.cpp
    ui/AuthOverlay.h ui/AuthOverlay.cpp
    ui/ShopOverlay.h ui/ShopOverlay.cpp
    ui/BagOverlay.h ui/BagOverlay.cpp ui/PauseOverlay.h ui/PauseOverlay.cpp ui/BackgroundThemes.h ui/UiScale.h
    ui/QuestCommon.h ui/QuestCommon.cpp
    ui/QuestBar.h ui/QuestBar.cpp
    ui/QuestOverlay.h ui/QuestOverlay.cpp ui/QuestWidgets.h
    ui/AchievementOverlay.h ui/AchievementOverlay.cpp
    ui/AchievementToast.h ui/AchievementToast.cpp
    ui/IndexOverlay.h ui/IndexOverlay.cpp
    ui/PhotoCapture.h ui/PhotoCapture.cpp
    ui/CameraOverlay.h ui/CameraOverlay.cpp
    ui/MusicPlayer.h ui/MusicPlayer.cpp
    ui/PlayerProfile.h ui/PlayerProfile.cpp
    ui/SessionController.h ui/SessionController.cpp
    ui/CardHelpers.h
    ui/PlateButton.h
    ui/HudCards.h ui/HudCards.cpp
    ui/GameActions.h ui/GameActions.cpp
    ui/SlideHost.h
    ui/OverlayHost.h ui/OverlayHost.cpp
    ui/HudScaler.h ui/HudScaler.cpp
    ui/BugHuntOverlay.h ui/BugHuntOverlay.cpp
ui/SoundManager.h ui/SoundManager.cpp
)

# Nap anh + font vao Qt resource: ":/assets/..."
file(GLOB_RECURSE ASSET_FILES RELATIVE ${CMAKE_SOURCE_DIR} CONFIGURE_DEPENDS
     assets/*.png assets/*.ttf assets/*.otf assets/*.mp3 assets/*.ogg assets/*.wav)
qt_add_resources(PlantGame "assets" PREFIX "/" FILES ${ASSET_FILES})

target_link_libraries(PlantGame PRIVATE Qt6::Widgets Qt6::Multimedia pg_core)

# --- kiem thu console (khong can Qt) ---
add_executable(core_test tests/test_plant.cpp)
target_link_libraries(core_test PRIVATE pg_core)

add_executable(game_test tests/test_game.cpp)
target_link_libraries(game_test PRIVATE pg_core)

add_executable(hunt_test tests/test_hunt.cpp)
target_link_libraries(hunt_test PRIVATE pg_core)

add_executable(quest_test tests/test_quests.cpp)
target_link_libraries(quest_test PRIVATE pg_core)

add_executable(collection_test tests/test_collection.cpp)
target_link_libraries(collection_test PRIVATE pg_core)

add_executable(species_test tests/test_species.cpp)
target_link_libraries(species_test PRIVATE pg_core)

add_executable(achievement_test tests/test_achievements.cpp)
target_link_libraries(achievement_test PRIVATE pg_core)
