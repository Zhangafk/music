# ============================================================
# MelodyMind v2.0 - Complete Edition
# CMake Build System Configuration
# ============================================================

cmake_minimum_required(VERSION 3.20)
project(MelodyMind 
    VERSION 2.0.0
    DESCRIPTION "AI-Powered Smart Music Player"
    LANGUAGES CXX
)

# ==================== C++ Standard ====================
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# ==================== Output Directory ====================
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)

# ==================== Qt 6 Configuration ====================
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

find_package(Qt6 REQUIRED COMPONENTS
    Quick
    Qml
    Widgets
    Core
    Gui
    Multimedia
    Sql
)

# ==================== Third-party Dependencies ====================
# Using FetchContent for dependency management

include(FetchContent)

# ---- nlohmann/json (JSON library) ----
FetchContent_Declare(
    json
    GIT_REPOSITORY https://github.com/nlohmann/json.git
    GIT_TAG v3.11.3
)
FetchContent_MakeAvailable(json)

# ---- SQLite3 ----
# On Windows: use FindSQLite3 or vcpkg
# On Linux/macOS: usually available system-wide
find_package(SQLite3 REQUIRED)

# ---- KissFFT (Lightweight FFT library) ----
# We'll use the single-header version from thirdparty/
# No CMake target needed, just include path

# ---- Catch2 (Testing framework) ----
option(BUILD_TESTING "Build unit tests" ON)
if(BUILD_TESTING)
    enable_testing()
    FetchContent_Declare(
        Catch2
        GIT_REPOSITORY https://github.com/catchorg/Catch2.git
        GIT_TAG v3.5.2
    )
    
    # Prevent Catch2 from adding its own main() to our test targets
    set(CATCH_CONFIG_MAIN_ENABLED OFF CACHE INTERNAL "")
    FetchContent_MakeAvailable(Catch2)
endif()

# ==================== Source Files ====================

# Core AI Engine
set(AI_SOURCES
    src/core/ai/BehaviorAnalyzer.cpp
    src/core/ai/AudioFeatureExtractor.cpp
    src/core/ai/ProfileManager.cpp
    src/core/ai/HybridRecommender.cpp
    src/core/ai/CollaborativeFilter.cpp
    src/core/ai/ContentBasedFilter.cpp
    src/core/ai/ContextualRecommender.cpp
    src/core/ai/SerendipityEngine.cpp
    src/core/ai/MultiArmedBandit.cpp
)

set(AI_HEADERS
    src/core/ai/BehaviorAnalyzer.h
    src/core/ai/AudioFeatureExtractor.h
    src/core/ai/ProfileManager.h
    src/core/ai/HybridRecommender.h
    src/core/ai/CollaborativeFilter.h
    src/core/ai/ContentBasedFilter.h
    src/core/ai/ContextualRecommender.h
    src/core/ai/SerendipityEngine.h
    src/core/ai/MultiArmedBandit.h
)

# Player Enhancement Services
set(PLAYER_SOURCES
    src/core/player/PlaylistManager.cpp
    src/core/player/LyricsDisplayEngine.cpp
    src/core/player/LrcParser.cpp
    src/core/player/Equalizer.cpp
)

set(PLAYER_HEADERS
    src/core/player/PlaylistManager.h
    src/core/player/LyricsDisplayEngine.h
    src/core/player/LrcParser.h
    src/core/player/Equalizer.h
)

# Data Management Layer
set(DATA_SOURCES
    src/core/data/DatabaseManager.cpp
    src/core/data/BehaviorRepository.cpp
    src/core/data/FeatureRepository.cpp
    src/core/data/ProfileRepository.cpp
    src/core/data/CacheRepository.cpp
    src/core/data/JsonStorage.cpp
)

set(DATA_HEADERS
    src/core/data/DatabaseManager.h
    src/core/data/BehaviorRepository.h
    src/core/data/FeatureRepository.h
    src/core/data/ProfileRepository.h
    src/core/data/CacheRepository.h
    src/core/data/JsonStorage.h
)

# Models
set(MODEL_SOURCES
    src/models/MusicItem.cpp
    src/models/UserPreferences.cpp
    src/models/UserProfile.cpp
    src/models/Playlist.cpp
    src/models/AudioFeatures.cpp
    src/models/BehaviorEvent.cpp
)

set(MODEL_HEADERS
    src/models/MusicItem.h
    src/models/UserPreferences.h
    src/models/UserProfile.h
    src/models/Playlist.h
    src/models/AudioFeatures.h
    src/models/BehaviorEvent.h
)

# Legacy Core (from MVP - will be refactored gradually)
set(CORE_SOURCES
    src/core/MusicScanner.cpp
    src/core/AudioPlayer.cpp
    src/core/GenreTagger.cpp
    src/core/Recommender.cpp
    src/core/DataManager.cpp
)

set(CORE_HEADERS
    src/core/MusicScanner.h
    src/core/AudioPlayer.h
    src/core/GenreTagger.h
    src/core/Recommender.h
    src/core/DataManager.h
)

# UI Bridge Layer (C++/QML Bridge)
set(BRIDGE_SOURCES
    src/bridge/QmlBridge.cpp
    src/bridge/Models/SongListModel.cpp
    src/bridge/Models/PlaylistModel.cpp
    src/bridge/Models/RecommendationModel.cpp
)

set(BRIDGE_HEADERS
    src/bridge/QmlBridge.h
    src/bridge/Models/SongListModel.h
    src/bridge/Models/PlaylistModel.h
    src/bridge/Models/RecommendationModel.h
)

# Main Window & Entry Point
set(MAIN_SOURCES
    src/main.cpp
    src/MainWindow.cpp
)

set(MAIN_HEADERS
    src/MainWindow.h
)

# ==================== Combine All Sources ====================
set(ALL_SOURCES
    ${MAIN_SOURCES}
    ${CORE_SOURCES}
    ${MODEL_SOURCES}
    ${AI_SOURCES}
    ${PLAYER_SOURCES}
    ${DATA_SOURCES}
    ${BRIDGE_SOURCES}
)

set(ALL_HEADERS
    ${MAIN_HEADERS}
    ${CORE_HEADERS}
    ${MODEL_HEADERS}
    ${AI_HEADERS}
    ${PLAYER_HEADERS}
    ${DATA_HEADERS}
    ${BRIDGE_HEADERS}
)

# ==================== Qt Resources ====================
set(QT_RESOURCES
    resources/styles.qss
    resources/qml.qrc
)

# ==================== Executable Target ====================
add_executable(${PROJECT_NAME}
    ${ALL_SOURCES}
    ${ALL_HEADERS}
    ${QT_RESOURCES}
)

# Miniaudio is a single-header library, define implementation in one place
target_compile_definitions(${PROJECT_NAME} PRIVATE MINIAUDIO_IMPLEMENTATION)

# ==================== Link Libraries ====================
target_link_libraries(${PROJECT_NAME} PRIVATE
    Qt6::Quick
    Qt6::Qml
    Qt6::Widgets
    Qt6::Core
    Qt6::Gui
    Qt6::Multimedia
    Qt6::Sql
    nlohmann_json::nlohmann_json
    SQLite::SQLite3
)

# Platform-specific libraries
if(WIN32)
    target_link_libraries(${PROJECT_NAME} PRIVATE winmm)
elseif(APPLE)
    find_package(AudioToolbox REQUIRED)
    target_link_libraries(${PROJECT_NAME} PRIVATE ${AUDIOTOOLBOX_LIBRARIES})
endif()

# ==================== Include Directories ====================
target_include_directories(${PROJECT_NAME} PRIVATE
    ${CMAKE_SOURCE_DIR}/src
    ${CMAKE_SOURCE_DIR}/thirdparty
    ${CMAKE_SOURCE_DIR}/src/core/ai
    ${CMAKE_SOURCE_DIR}/src/core/player
    ${CMAKE_SOURCE_DIR}/src/core/data
    ${CMAKE_SOURCE_DIR}/src/bridge
)

# ==================== Compiler Options ====================
if(MSVC)
    target_compile_options(${PROJECT_NAME} PRIVATE /W4 /WX)
else()
    target_compile_options(${PROJECT_NAME} PRIVATE -Wall -Wextra -Wpedantic)
endif()

# ==================== Windows Specific ====================
if(WIN32)
    set_target_properties(${PROJECT_NAME} PROPERTIES
        WIN32_EXECUTABLE TRUE
        OUTPUT_NAME "MelodyMind"
    )
endif()

# ==================== Version Info ====================
configure_file(
    ${CMAKE_SOURCE_DIR}/version.h.in
    ${CMAKE_CURRENT_BINARY_DIR}/version.h
ONLY
)

target_include_directories(${PROJECT_NAME} PRIVATE
    ${CMAKE_CURRENT_BINARY_DIR}
)

# ==================== Testing ====================
if(BUILD_TESTING)
    # Test sources
    file(GLOB_RECURSE TEST_SOURCES "tests/*.cpp")
    
    add_executable(${PROJECT_NAME}_tests ${TEST_SOURCES})
    
    target_link_libraries(${PROJECT_NAME}_tests PRIVATE
        Catch2::Catch2WithMain
        nlohmann_json::nlohmann_json
        Qt6::Core
        Qt6::Test
        SQLite::SQLite3
    )
    
    target_include_directories(${PROJECT_NAME}_tests} PRIVATE
        ${CMAKE_SOURCE_DIR}/src
        ${CMAKE_SOURCE_DIR}/thirdparty
    )
    
    include(CTest)
    add_test(NAME UnitTests COMMAND ${PROJECT_NAME}_tests)
endif()

# ==================== Install Rules ====================
install(TARGETS ${PROJECT_NAME}
    RUNTIME DESTINATION bin
    LIBRARY DESTINATION lib
    ARCHIVE DESTINATION lib
)

install(FILES resources/styles.qss
    DESTINATION share/${PROJECT_NAME}/resources
)

# ==================== CPack Configuration ====================
set(CPACK_PACKAGE_NAME "MelodyMind")
set(CPACK_PACKAGE_VERSION ${PROJECT_VERSION})
set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "AI-Powered Smart Music Player")
set(CPACK_PACKAGE_VENDOR "MelodyMind Team")

if(WIN32)
    set(CPACK_GENERATOR "NSIS;ZIP")
elseif(APPLE)
    set(CPACK_GENERATOR "DragNDrop;TGZ")
else()
    set(CPACK_GENERATOR "DEB;RPM;TGZ")
endif()

include(CPack)

# ==================== Summary ====================
message(STATUS "")
message(STATUS "========== MelodyMind v${PROJECT_VERSION} Build Config ==========")
message(STATUS "  Build Type:       ${CMAKE_BUILD_TYPE}")
message(STATUS "  C++ Standard:     ${CMAKE_CXX_STANDARD}")
message(STATUS "  Qt Version:       ${Qt6_VERSION}")
message(STATUS "  Install Prefix:   ${CMAKE_INSTALL_PREFIX}")
message(STATUS "  Testing:          ${BUILD_TESTING}")
message(STATUS "=======================================================")
message(STATUS "")
