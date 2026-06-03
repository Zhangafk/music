QT += core gui widgets

CONFIG += c++17 warn_on console

TARGET = MelodyMind
TEMPLATE = app

# 启用 miniaudio 音频库
DEFINES += MINIAUDIO_IMPLEMENTATION

# Windows 音频库依赖
win32 {
    LIBS += -lwinmm
}

# 添加源码目录到 include 路径
INCLUDEPATH += src

SOURCES += \
    src/main.cpp \
    src/MainWindow.cpp \
    src/models/MusicItem.cpp \
    src/models/UserPreferences.cpp \
    src/utils/JsonHelper.cpp \
    src/utils/FileUtils.cpp \
    src/core/MusicScanner.cpp \
    src/core/AudioPlayer.cpp \
    src/core/GenreTagger.cpp \
    src/core/Recommender.cpp \
    src/core/DataManager.cpp \
    src/widgets/HomeTab.cpp \
    src/widgets/LibraryTab.cpp \
    src/widgets/RecommendTab.cpp \
    src/widgets/SettingsTab.cpp \
    src/widgets/BottomTabBar.cpp \
    src/widgets/PlayerControlBar.cpp

HEADERS += \
    src/MainWindow.h \
    src/models/MusicItem.h \
    src/models/UserPreferences.h \
    src/utils/JsonHelper.h \
    src/utils/FileUtils.h \
    src/core/MusicScanner.h \
    src/core/AudioPlayer.h \
    src/core/GenreTagger.h \
    src/core/Recommender.h \
    src/core/DataManager.h \
    src/widgets/HomeTab.h \
    src/widgets/LibraryTab.h \
    src/widgets/RecommendTab.h \
    src/widgets/SettingsTab.h \
    src/widgets/BottomTabBar.h \
    src/widgets/PlayerControlBar.h

RESOURCES += \
    resources/styles.qss

# Windows specific (图标可选)
# win32 {
#     RC_ICONS = resources/app.ico
# }
