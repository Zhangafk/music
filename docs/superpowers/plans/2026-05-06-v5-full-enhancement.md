# MelodyMind v5.0 功能增强实施计划

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** 将 MelodyMind 从模拟播放器升级为功能完整的真实音乐播放器，实现数据持久化、真实音频播放、主题系统、歌词显示、播放模式和键盘快捷键六大核心功能。

**Architecture:** 采用分层架构，底层新增 AudioManager（Qt Multimedia封装）、DataPersistence（JSON存储）、LyricsParser（LRC解析）三个独立C++类，通过QmlBridge桥接层暴露给QML UI层调用。UI层增强AppWindow.qml约500行新代码。

**Tech Stack:** C++17, Qt 5.12 (QML, Multimedia, Core), JSON, LRC格式

**设计文档:** `docs/superpowers/specs/2026-05-06-v5-enhancement-design.md`

---

## 文件结构与职责

### 新建文件

| 文件路径 | 职责 | 预估行数 |
|---------|------|----------|
| `src/core/AudioManager.h` | Qt Multimedia音频引擎封装 | ~80行 |
| `src/core/AudioManager.cpp` | 音频播放控制实现 | ~200行 |
| `src/core/DataPersistence.h` | 数据持久化接口定义 | ~60行 |
| `src/core/DataPersistence.cpp` | JSON读写与CRUD操作 | ~250行 |
| `src/core/LyricsParser.h` | LRC歌词解析器接口 | ~50行 |
| `src/core/LyricsParser.cpp` | 歌词解析与同步逻辑 | ~180行 |

### 修改文件

| 文件路径 | 修改内容 | 预估改动量 |
|---------|----------|-----------|
| `src/bridge/QmlBridge_Full.h` | 新增属性/方法声明 (~30行) | +30行 |
| `src/bridge/QmlBridge_Full.cpp` | 集成新模块，替换模拟逻辑 (~150行) | +150行 |
| `src/qml/AppWindow.qml` | UI增强：主题绑定、歌词显示、快捷键等 (~500行) | +500行 |
| `build_full.bat` | 添加新源文件编译步骤 (~20行) | +20行 |

---

## Phase 1: 基础层实施

### Task 1: 创建数据持久化系统 (DataPersistence)

**目标:** 实现播放历史和收藏列表的JSON文件持久化存储，确保应用重启后数据不丢失。

**Files:**
- Create: `src/core/DataPersistence.h`
- Create: `src/core/DataPersistence.cpp`
- Modify: `src/bridge/QmlBridge_Full.h:270-278` (添加成员变量)
- Modify: `src/bridge/QmlBridge_Full.cpp` (集成持久化调用)

---

#### Step 1.1: 创建 DataPersistence.h 头文件

```cpp
// src/core/DataPersistence.h
#ifndef DATAPERSISTENCE_H
#define DATAPERSISTENCE_H

#include <QObject>
#include <QVariantList>
#include <QVariantMap>
#include <QString>
#include <QJsonDocument>

class DataPersistence : public QObject {
    Q_OBJECT
    
public:
    explicit DataPersistence(QObject *parent = nullptr);
    ~DataPersistence();
    
    // ========== 初始化 ==========
    bool initialize();  // 确保数据目录存在
    
    // ========== 播放历史管理 ==========
    QVariantList loadHistory();
    bool saveHistory(const QVariantList &historyList);
    bool appendHistoryItem(const QVariantMap &item);
    bool removeHistoryItem(const QString &historyId);
    bool clearHistory();
    
    // ========== 收藏列表管理 ==========
    QVariantList loadFavorites();
    bool saveFavorites(const QVariantList &favoritesList);
    bool addFavorite(const QVariantMap &item);
    bool removeFavorite(const QString &songId);
    bool clearAllFavorites();
    
    // ========== 工具方法 ==========
    QString getDataDirectory() const;
    QString getHistoryFilePath() const;
    QString getFavoritesFilePath() const;
    bool backupFile(const QString &filePath);  // 备份为.bak
    
signals:
    void dataSaved(const QString &dataType);   // "history" 或 "favorites"
    void dataLoadFailed(const QString &error);
    
private:
    QString readJsonFile(const QString &filePath);
    bool writeJsonFile(const QString &filePath, const QJsonDocument &doc);
    QVariantMap jsonToVariantMap(const QJsonObject &obj);
    QJsonObject variantMapToJson(const QVariantMap &map);
    
    QString m_dataDir;
};

#endif // DATAPERSISTENCE_H
```

**验证:** 编译头文件无语法错误

---

#### Step 1.2: 实现 DataPersistence.cpp 核心逻辑

```cpp
// src/core/DataPersistence.cpp
#include "DataPersistence.h"
#include <QDebug>
#include <QDir>
#include <QJsonArray>
#include <QStandardPaths>
#include <QDateTime>

DataPersistence::DataPersistence(QObject *parent)
    : QObject(parent) {
}

DataPersistence::~DataPersistence() {
}

bool DataPersistence::initialize() {
    // 获取应用数据目录
    m_dataDir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) 
                 + "/MelodyMind";
    
    QDir dir(m_dataDir);
    if (!dir.exists()) {
        if (!dir.mkpath(".")) {
            emit dataLoadFailed("无法创建数据目录: " + m_dataDir);
            return false;
        }
    }
    
    qDebug() << "[DataPersistence] 数据目录:" << m_dataDir;
    return true;
}

QString DataPersistence::getDataDirectory() const {
    return m_dataDir;
}

QString DataPersistence::getHistoryFilePath() const {
    return m_dataDir + "/history.json";
}

QString DataPersistence::getFavoritesFilePath() const {
    return m_dataDir + "/favorites.json";
}

// ========== JSON读写工具 ==========

QString DataPersistence::readJsonFile(const QString &filePath) {
    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        qDebug() << "[DataPersistence] 无法读取文件:" << filePath;
        return "{}";
    }
    
    QString content = file.readAll();
    file.close();
    return content;
}

bool DataPersistence::writeJsonFile(const QString &filePath, const QJsonDocument &doc) {
    // 先备份旧文件
    backupFile(filePath);
    
    QFile file(filePath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        emit dataLoadFailed("无法写入文件: " + filePath);
        return false;
    }
    
    file.write(doc.toJson(QJsonDocument::Indented));
    file.close();
    
    qDebug() << "[DataPersistence] 已保存:" << filePath;
    return true;
}

bool DataPersistence::backupFile(const QString &filePath) {
    QFile original(filePath);
    if (original.exists()) {
        return original.copy(filePath + ".bak");
    }
    return true;  // 原文件不存在不算错误
}

// ========== 类型转换工具 ==========

QVariantMap DataPersistence::jsonToVariantMap(const QJsonObject &obj) {
    QVariantMap map;
    for (auto it = obj.begin(); it != obj.end(); ++it) {
        map[it.key()] = it.value().toVariant();
    }
    return map;
}

QJsonObject DataPersistence::variantMapToJson(const QVariantMap &map) {
    QJsonObject obj;
    for (auto it = map.begin(); it != map.end(); ++it) {
        obj[it.key()] = QJsonValue::fromVariant(it.value());
    }
    return obj;
}

// ========== 播放历史管理 ==========

QVariantList DataPersistence::loadHistory() {
    QString content = readJsonFile(getHistoryFilePath());
    QJsonDocument doc = QJsonDocument::fromJson(content.toUtf8());
    
    if (!doc.isObject() || !doc.object().contains("records")) {
        qDebug() << "[DataPersistence] 历史记录为空或格式无效";
        return QVariantList();
    }
    
    QJsonArray records = doc.object()["records"].toArray();
    QVariantList result;
    
    for (const QJsonValue &val : records) {
        result.append(jsonToVariantMap(val.toObject()));
    }
    
    qDebug() << "[DataPersistence] 加载了" << result.size() << "条历史记录";
    return result;
}

bool DataPersistence::saveHistory(const QVariantList &historyList) {
    QJsonObject root;
    root["version"] = "1.0";
    root["lastUpdated"] = QDateTime::currentDateTime().toString(Qt::ISODate);
    
    QJsonArray records;
    for (const QVariant &item : historyList) {
        records.append(variantMapToJson(item.toMap()));
    }
    root["records"] = records;
    
    QJsonDocument doc(root);
    bool success = writeJsonFile(getHistoryFilePath(), doc);
    
    if (success) {
        emit dataSaved("history");
    }
    
    return success;
}

bool DataPersistence::appendHistoryItem(const QVariantMap &item) {
    QVariantList currentHistory = loadHistory();
    
    // 检查是否已存在（更新而非重复）
    for (int i = 0; i < currentHistory.size(); ++i) {
        if (currentHistory[i].toMap()["title"].toString() == item["title"].toString() &&
            currentHistory[i].toMap()["artist"].toString() == item["artist"].toString()) {
            
            QVariantMap existing = currentHistory[i].toMap();
            existing["playCount"] = existing["playCount"].toInt() + 1;
            existing["lastPlayed"] = item["lastPlayed"];
            currentHistory[i] = existing;
            
            return saveHistory(currentHistory);
        }
    }
    
    // 新增到开头
    currentHistory.prepend(item);
    
    // 限制最多500条
    while (currentHistory.size() > 500) {
        currentHistory.removeLast();
    }
    
    return saveHistory(currentHistory);
}

bool DataPersistence::removeHistoryItem(const QString &historyId) {
    QVariantList history = loadHistory();
    
    for (int i = 0; i < history.size(); ++i) {
        if (history[i].toMap()["historyId"].toString() == historyId ||
            history[i].toMap()["id"].toString() == historyId) {
            history.removeAt(i);
            return saveHistory(history);
        }
    }
    
    return false;
}

bool DataPersistence::clearHistory() {
    QJsonObject root;
    root["version"] = "1.0";
    root["records"] = QJsonArray();
    
    QJsonDocument doc(root);
    return writeJsonFile(getHistoryFilePath(), doc);
}

// ========== 收藏列表管理 ==========

QVariantList DataPersistence::loadFavorites() {
    QString content = readJsonFile(getFavoritesFilePath());
    QJsonDocument doc = QJsonDocument::fromJson(content.toUtf8());
    
    if (!doc.isObject() || !doc.object().contains("favorites")) {
        qDebug() << "[DataPersistence] 收藏列表为空或格式无效";
        return QVariantList();
    }
    
    QJsonArray favorites = doc.object()["favorites"].toArray();
    QVariantList result;
    
    for (const QJsonValue &val : favorites) {
        result.append(jsonToVariantMap(val.toObject()));
    }
    
    qDebug() << "[DataPersistence] 加载了" << result.size() << "首收藏";
    return result;
}

bool DataPersistence::saveFavorites(const QVariantList &favoritesList) {
    QJsonObject root;
    root["version"] = "1.0";
    root["lastUpdated"] = QDateTime::currentDateTime().toString(Qt::ISODate);
    
    QJsonArray favorites;
    for (const QVariant &item : favoritesList) {
        favorites.append(variantMapToJson(item.toMap()));
    }
    root["favorites"] = favorites;
    
    QJsonDocument doc(root);
    bool success = writeJsonFile(getFavoritesFilePath(), doc);
    
    if (success) {
        emit dataSaved("favorites");
    }
    
    return success;
}

bool DataPersistence::addFavorite(const QVariantMap &item) {
    QVariantList favorites = loadFavorites();
    
    // 检查是否已存在
    for (int i = 0; i < favorites.size(); ++i) {
        if (favorites[i].toMap()["id"].toString() == item["id"].toString()) {
            qDebug() << "[DataPersistence] 收藏已存在:" << item["id"].toString();
            return true;
        }
    }
    
    favorites.prepend(item);
    return saveFavorites(favorites);
}

bool DataPersistence::removeFavorite(const QString &songId) {
    QVariantList favorites = loadFavorites();
    
    for (int i = 0; i < favorites.size(); ++i) {
        if (favorites[i].toMap()["id"].toString() == songId) {
            favorites.removeAt(i);
            return saveFavorites(favorites);
        }
    }
    
    return false;
}

bool DataPersistence::clearAllFavorites() {
    QJsonObject root;
    root["version"] = "1.0";
    root["favorites"] = QJsonArray();
    
    QJsonDocument doc(root);
    return writeJsonFile(getFavoritesFilePath(), doc);
}
```

**验证:** 编译通过，无警告

---

#### Step 1.3: 在 QmlBridge 中集成 DataPersistence

**修改 `src/bridge/QmlBridge_Full.h`:**

在 private 成员变量区域添加：
```cpp
// Data persistence
#include "../core/DataPersistence.h"
DataPersistence *m_dataPersistence = nullptr;
```

**修改 `src/bridge/QmlBridge_Full.cpp`:**

在构造函数中初始化：
```cpp
// Initialize data persistence
m_dataPersistence = new DataPersistence(this);
if (m_dataPersistence->initialize()) {
    // Load saved data on startup
    QVariantList savedHistory = m_dataPersistence->loadHistory();
    if (!savedHistory.isEmpty()) {
        m_playHistoryList = savedHistory;
        updateHistoryStats();
        emit logMessage(QString("[数据] 已加载 %1 条历史记录").arg(savedHistory.size()));
    }
    
    QVariantList savedFavorites = m_dataPersistence->loadFavorites();
    if (!savedFavorites.isEmpty()) {
        m_favoritesList = savedFavorites;
        updateFavoritesStats();
        updateAvailableTags();
        emit logMessage(QString("[数据] 已加载 %1 首收藏").arg(savedFavorites.size()));
    }
} else {
    emit logMessage("[数据] ⚠️ 持久化初始化失败，使用内存模式");
}
```

修改 `addToHistory()` 方法末尾添加：
```cpp
// Persist to disk
if (m_dataPersistence && m_dataPersistence->initialize()) {
    m_dataPersistence->appendHistoryItem(createHistoryItem(title, artist, duration, 
                                                           filePath, source, 1));
}
```

修改 `clearPlayHistory()` 方法中添加：
```cpp
if (m_dataPersistence && m_dataPersistence->initialize()) {
    m_dataPersistence->clearHistory();
}
```

类似地修改所有收藏相关方法和 `removeFromHistory()`。

**验证:** 应用启动时自动加载保存的数据，操作后立即保存

---

### Task 2: 创建真实音乐播放引擎 (AudioManager)

**目标:** 使用 Qt Multimedia 替换当前的模拟定时器播放逻辑，支持真实MP3/WAV/FLAC等格式播放。

**Files:**
- Create: `src/core/AudioManager.h`
- Create: `src/core/AudioManager.cpp`
- Modify: `src/bridge/QmlBridge_Full.h` (添加成员变量)
- Modify: `src/bridge/QmlBridge_Full.cpp` (替换模拟逻辑)

---

#### Step 2.1: 创建 AudioManager.h

```cpp
// src/core/AudioManager.h
#ifndef AUDIOMANAGER_H
#define AUDIOMANAGER_H

#include <QObject>
#include <QMediaPlayer>
#include <QAudioOutput>

class AudioManager : public QObject {
    Q_OBJECT
    
    // QML属性
    Q_PROPERTY(qreal position READ position NOTIFY positionChanged)
    Q_PROPERTY(qreal duration READ duration NOTIFY durationChanged)
    Q_PROPERTY(bool isPlaying READ isPlaying NOTIFY playbackStateChanged)
    Q_PROPERTY(int volume READ volume WRITE setVolume NOTIFY volumeChanged)
    Q_PROPERTY(QString currentFile READ currentFile NOTIFY fileChanged)
    Q_PROPERTY(QString errorString READ errorString NOTIFY errorOccurred)
    
public:
    explicit AudioManager(QObject *parent = nullptr);
    ~AudioManager();
    
    // 属性访问器
    qreal position() const { return m_position; }
    qreal duration() const { return m_duration; }
    bool isPlaying() const { return m_isPlaying; }
    int volume() const { return m_volume; }
    QString currentFile() const { return m_currentFile; }
    QString errorString() const { return m_errorString; }
    
public slots:
    void playFile(const QString &filePath);
    void play();
    void pause();
    void stop();
    void setVolume(int volume);
    void seek(qreal positionSeconds);
    void togglePlayPause();
    
signals:
    void positionChanged(qreal position);
    void durationChanged(qreal duration);
    void playbackStateChanged(bool playing);
    void volumeChanged(int volume);
    void fileChanged(const QString &filePath);
    void errorOccurred(const QString &errorString);
    
private slots:
    void onPositionChanged(qint64 position);
    void onDurationChanged(qint64 duration);
    void onPlaybackStateChanged(QMediaPlayer::PlaybackState state);
    void onErrorOccurred(QMediaPlayer::Error error, const QString &errorString);
    
private:
    QMediaPlayer *m_player;
    QAudioOutput *m_audioOutput;
    
    qreal m_position = 0;
    qreal m_duration = 0;
    int m_volume = 70;
    bool m_isPlaying = false;
    QString m_currentFile;
    QString m_errorString;
};

#endif // AUDIOMANAGER_H
```

---

#### Step 2.2: 实现 AudioManager.cpp

```cpp
// src/core/AudioManager.cpp
#include "AudioManager.h"
#include <QDebug>

AudioManager::AudioManager(QObject *parent)
    : QObject(parent), m_player(new QMediaPlayer(this)),
      m_audioOutput(new QAudioOutput(this)) {
    
    // 配置音频输出
    m_player->setAudioOutput(m_audioOutput);
    
    // 连接信号槽
    connect(m_player, &QMediaPlayer::positionChanged,
            this, &AudioManager::onPositionChanged);
    connect(m_player, &QMediaPlayer::durationChanged,
            this, &AudioManager::onDurationChanged);
    connect(m_player, &QMediaPlayer::playbackStateChanged,
            this, &AudioManager::onPlaybackStateChanged);
    connect(m_player, &QMediaPlayer::errorOccurred,
            this, &AudioManager::onErrorOccurred);
    
    qDebug() << "[AudioManager] 初始化完成 (Qt Multimedia)";
}

AudioManager::~AudioManager() {
    if (m_player) {
        m_player->stop();
    }
}

void AudioManager::playFile(const QString &filePath) {
    if (filePath.isEmpty()) {
        emit errorOccurred("文件路径为空");
        return;
    }
    
    QFileInfo fileInfo(filePath);
    if (!fileInfo.exists()) {
        emit errorOccurred("文件不存在: " + filePath);
        return;
    }
    
    m_currentFile = filePath;
    m_player->setSource(QUrl::fromLocalFile(filePath));
    m_player->play();
    
    emit fileChanged(filePath);
    qDebug() << "[AudioManager] 开始播放:" << fileInfo.fileName();
}

void AudioManager::play() {
    if (m_player) {
        m_player->play();
    }
}

void AudioManager::pause() {
    if (m_player) {
        m_player->pause();
    }
}

void AudioManager::stop() {
    if (m_player) {
        m_player->stop();
        m_position = 0;
        emit positionChanged(0);
    }
}

void AudioManager::setVolume(int volume) {
    m_volume = qBound(0, volume, 100);
    if (m_audioOutput) {
        m_audioOutput->setVolume(m_volume / 100.0);
    }
    emit volumeChanged(m_volume);
}

void AudioManager::seek(qreal positionSeconds) {
    if (m_player && m_duration > 0) {
        qint64 posMs = static_cast<qint64>(positionSeconds * 1000);
        m_player->setPosition(posMs);
    }
}

void AudioManager::togglePlayPause() {
    if (m_isPlaying) {
        pause();
    } else {
        play();
    }
}

// ========== 私有槽函数 ==========

void AudioManager::onPositionChanged(qint64 position) {
    m_position = position / 1000.0;  // 转换为秒
    emit positionChanged(m_position);
}

void AudioManager::onDurationChanged(qint64 duration) {
    m_duration = duration / 1000.0;  // 转换为秒
    emit durationChanged(m_duration);
}

void AudioManager::onPlaybackStateChanged(QMediaPlayer::PlaybackState state) {
    bool wasPlaying = m_isPlaying;
    
    switch (state) {
        case QMediaPlayer::PlayingState:
            m_isPlaying = true;
            break;
        case QMediaPlayer::PausedState:
        case QMediaPlayer::StoppedState:
            m_isPlaying = false;
            break;
    }
    
    if (wasPlaying != m_isPlaying) {
        emit playbackStateChanged(m_isPlaying);
    }
}

void AudioManager::onErrorOccurred(QMediaPlayer::Error error, const QString &errorString) {
    m_errorString = errorString;
    emit errorOccurred(errorString);
    qDebug() << "[AudioManager] 错误:" << error << "-" << errorString;
}
```

**验证:** 能正常播放本地MP3文件，音量/进度控制有效

---

#### Step 2.3: 集成 AudioManager 到 QmlBridge

**修改 `src/bridge/QmlBridge_Full.h`:**

添加成员变量：
```cpp
// Audio manager (Qt Multimedia)
#include "../core/AudioManager.h"
AudioManager *m_audioManager = nullptr;
```

**修改 `src/bridge/QmlBridge_Full.cpp`:**

构造函数中初始化：
```cpp
// Initialize real audio manager
m_audioManager = new AudioManager(this);

// Connect audio manager signals to bridge signals
connect(m_audioManager, &AudioManager::positionChanged, this, [this](qreal pos) {
    m_position = pos;
    emit positionChanged(pos);
});

connect(m_audioManager, &AudioManager::durationChanged, this, [this](qreal dur) {
    m_duration = dur;
    emit durationChanged(dur);
});

connect(m_audioManager, &AudioManager::playbackStateChanged, this, [this](bool playing) {
    m_isPlaying = playing;
    m_isPaused = !playing;
    emit playerStateChanged();
});

connect(m_audioManager, &AudioManager::volumeChanged, this, [this](int vol) {
    m_volume = vol;
    emit volumeChanged(vol);
});

connect(m_audioManager, &AudioManager::errorOccurred, this, [this](const QString &err) {
    emit errorOccurred(err);
    emit logMessage("[AudioManager] 错误: " + err);
});
```

替换现有播放方法：
```cpp
void QmlBridge::play() {
    if (m_audioManager) {
        m_audioManager->play();
    }
}

void QmlBridge::pause() {
    if (m_audioManager) {
        m_audioManager->pause();
    }
}

void QmlBridge::stop() {
    if (m_audioManager) {
        m_audioManager->stop();
    }
}

void QmlBridge::togglePlayPause() {
    if (m_audioManager) {
        m_audioManager->togglePlayPause();
    }
}

void QmlBridge::seek(qreal position) {
    if (m_audioManager) {
        m_audioManager->seek(position);
    }
}

void QmlBridge::loadFile(const QString &filePath) {
    if (m_audioManager) {
        m_audioManager->playFile(filePath);
        
        // 提取文件信息用于UI显示
        QFileInfo info(filePath);
        m_currentSongTitle = info.completeBaseName();
        m_currentSongArtist = "本地文件";
        
        emitAllStateSignals();
    }
}
```

**验证:** 点击播放按钮能听到真实的音乐声音

---

### Task 3: 完善主题系统

**目标:** 让设置页面的深色/浅色主题切换真正生效，所有UI组件颜色动态响应。

**Files:**
- Modify: `src/qml/AppWindow.qml` (themeManager重构)

---

#### Step 3.1: 重构 themeManager 为动态属性

在 AppWindow.qml 的 themeManager 对象中修改：

```qml
QtObject {
    id: themeManager
    
    // 动态属性 - 根据当前主题计算
    property bool isDarkMode: qmlBridge.currentTheme === "dark"
    
    // 背景色
    property color backgroundPrimary: isDarkMode ? "#0a0a1a" : "#fafafa"
    property color backgroundSecondary: isDarkMode ? "#151528" : "#ffffff"
    property color surfaceColor: isDarkMode ? "#2a2a45" : "#e8e8ee"
    property color navBgColor: isDarkMode ? "#0d0d20" : "#f5f5fa"
    property color cardBg: isDarkMode ? "#1e1e38" : "#ffffff"
    
    // 文字色
    property color textPrimary: isDarkMode ? "#ffffff" : "#000000"
    property color textSecondary: isDarkMode ? "#e8e8f5" : "#333333"
    property color textMuted: isDarkMode ? "#b0b0d0" : "#666666"
    
    // 强调色
    property color accent: isDarkMode ? "#ff4757" : "#cc2233"
    property color borderColor: isDarkMode ? "#505080" : "#ccccdd"
    
    // ... 其他属性保持不变但使用动态值 ...
}
```

#### Step 3.2: 添加主题变更监听

在 Connections 块中添加：

```qml
Connections {
    target: qmlBridge
    onThemeChanged: function(theme) {
        console.log("[主题] 切换至:", theme === "dark" ? "深色模式" : "浅色模式")
        // 强制刷新所有绑定（Qt会自动处理）
    }
}
```

**验证:** 在设置页面切换RadioButton后，整个界面颜色立即变化

---

## Phase 2: 体验层实施

### Task 4: 实现播放模式切换

**目标:** 支持列表循环、随机播放、单曲循环三种模式切换。

**Files:**
- Modify: `src/bridge/QmlBridge_Full.h` (添加枚举和属性)
- Modify: `src/bridge/QmlBridge_Full.cpp` (修改nextTrack逻辑)
- Modify: `src/qml/AppWindow.qml` (添加模式按钮)

---

#### Step 4.1: 定义 PlayMode 枚举和属性

在 `QmlBridge_Full.h` 的 public 区域添加：

```cpp
public:
    enum PlayMode {
        LoopAll = 0,     // 列表循环
        Shuffle = 1,     // 随机播放
        RepeatOne = 2    // 单曲循环
    };
    Q_ENUM(PlayMode)
    
    Q_PROPERTY(int currentPlayMode READ currentPlayMode WRITE setCurrentPlayMode NOTIFY playModeChanged)
    
    int currentPlayMode() const { return m_currentPlayMode; }
    void setCurrentPlayMode(int mode);

signals:
    void playModeChanged(int mode);

private:
    int m_currentPlayMode = LoopAll;  // 默认列表循环
    int m_previousTrackIndex = -1;    // 用于避免随机重复
```

#### Step 4.2: 实现模式切换和 nextTrack 逻辑

在 `QmlBridge_Full.cpp` 中添加：

```cpp
void QmlBridge::setCurrentPlayMode(int mode) {
    if (mode < 0 || mode > 2) return;
    
    m_currentPlayMode = mode;
    emit playModeChanged(mode);
    
    QStringList modeNames = {"列表循环", "随机播放", "单曲循环"};
    emit logMessage(QString("[播放器] 模式切换为: %1").arg(modeNames[mode]));
}

void QmlBridge::nextTrack() {
    int previousIndex = m_currentTrackIndex;
    
    switch (m_currentPlayMode) {
        case LoopAll:  // 列表循环
            m_currentTrackIndex = (m_currentTrackIndex + 1) % m_playlistTitles.size();
            break;
            
        case Shuffle:  // 随机播放
            do {
                m_currentTrackIndex = qrand() % m_playlistTitles.size();
            } while (m_currentTrackIndex == previousIndex && m_playlistTitles.size() > 1);
            break;
            
        case RepeatOne:  // 单曲循环 - 不改变索引
            break;
    }
    
    m_previousTrackIndex = previousIndex;
    updateCurrentTrackInfo();
    
    if (!m_isPlaying || m_isPaused) {
        play();
    }
}
```

#### Step 4.3: 在底部播放栏添加模式按钮

在 AppWindow.qml 的底部播放栏区域添加：

```qml
Button {
    id: playModeButton
    Layout.preferredWidth: 40
    Layout.preferredHeight: 40
    
    property var modeIcons: ["🔁", "🔀", "🔂"]
    property var modeTooltips: ["列表循环", "随机播放", "单曲循环"]
    
    text: modeIcons[qmlBridge.currentPlayMode]
    ToolTip.text: modeTooltips[qmlBridge.currentPlayMode]
    ToolTip.visible: hovered
    
    background: Rectangle {
        radius: 6
        color: parent.hovered ? themeManager.surfaceColor : "transparent"
    }
    
    onClicked: {
        var nextMode = (qmlBridge.currentPlayMode + 1) % 3
        qmlBridge.setCurrentPlayMode(nextMode)
    }
}
```

**验证:** 点击按钮循环切换三种模式，每种模式下播放行为正确

---

### Task 5: 实现键盘快捷键系统

**目标:** 支持16个全局快捷键，提升操作效率。

**Files:**
- Modify: `src/qml/AppWindow.qml` (添加Shortcut组件)

---

#### Step 5.1: 在 AppWindow 根级别添加全局快捷键

在 ApplicationWindow 内部、主Rectangle之前添加：

```qml
// ========== 全局键盘快捷键 ==========
Item {
    id: shortcutHandler
    
    Shortcut {
        sequence: "Space"
        context: Qt.ApplicationShortcut
        onActivated: {
            console.log("[快捷键] Space -> 播放/暂停")
            qmlBridge.togglePlayPause()
        }
    }
    
    Shortcut {
        sequence: "Up"
        context: Qt.ApplicationShortcut
        onActivated: {
            console.log("[快捷键] Up -> 音量+")
            qmlBridge.setVolume(qmlBridge.volume + 5)
        }
    }
    
    Shortcut {
        sequence: "Down"
        context: Qt.ApplicationShortcut
        onActivated: {
            console.log("[快捷键] Down -> 音量-")
            qmlBridge.setVolume(qmlBridge.volume - 5)
        }
    }
    
    Shortcut {
        sequence: "N"
        context: Qt.ApplicationShortcut
        onActivated: {
            console.log("[快捷键] N -> 下一首")
            qmlBridge.nextTrack()
        }
    }
    
    Shortcut {
        sequence: "P"
        context: Qt.ApplicationShortcut
        onActivated: {
            console.log("[快捷键] P -> 上一首")
            qmlBridge.previousTrack()
        }
    }
    
    Shortcut {
        sequence: "M"
        context: Qt.ApplicationShortcut
        onActivated: {
            console.log("[快捷键] M -> 静音切换")
            var currentVol = qmlBridge.volume
            qmlBridge.setVolume(currentVol > 0 ? 0 : 70)
        }
    }
    
    Shortcut {
        sequence: "F"
        context: Qt.ApplicationShortcut
        onActivated: {
            console.log("[快捷键] F -> 全屏歌词")
            // TODO: 全屏歌词功能 (Task 6)
        }
    }
    
    Shortcut {
        sequence: "Ctrl+F"
        context: Qt.ApplicationShortcut
        onActivated: {
            console.log("[快捷键] Ctrl+F -> 聚焦搜索")
            // TODO: 聚焦搜索框
        }
    }
    
    Shortcut {
        sequence: "Ctrl+S"
        context: Qt.ApplicationShortcut
        onActivated: {
            console.log("[快捷键] Ctrl+S -> 打开设置")
            currentPage = "settings"
        }
    }
    
    Shortcut {
        sequence: "Escape"
        context: Qt.ApplicationShortcut
        onActivated: {
            console.log("[快捷键] Esc -> 退出全屏")
            // TODO: 退出全屏
        }
    }
}
```

#### Step 5.2: 在设置页面添加快捷键帮助区域

在设置页面的"关于"部分上方添加：

```qml
Rectangle {
    Layout.fillWidth: true
    radius: themeManager.radiusCard
    color: themeManager.cardBg
    border.color: themeManager.borderColor
    border.width: 1
    
    ColumnLayout {
        anchors.fill: parent
        anchors.margins: themeManager.paddingLarge
        spacing: themeManager.spacingMedium
        
        Text {
            text: "⌨️ 键盘快捷键"
            font.pixelSize: themeManager.fontSizeSection
            font.weight: Font.Medium
            color: themeManager.textPrimary
        }
        
        GridLayout {
            columns: 2
            Layout.fillWidth: true
            rowSpacing: 8
            columnSpacing: 20
            
            // 快捷键列表
            Text { text: "Space"; font.family: "Consolas"; color: themeManager.accent }
            Text { text: "播放 / 暂停"; color: themeManager.textSecondary }
            
            Text { text: "← / →"; font.family: "Consolas"; color: themeManager.accent }
            Text { text: "后退 / 快进 5秒"; color: themeManager.textSecondary }
            
            Text { text: "↑ / ↓"; font.family: "Consolas"; color: themeManager.accent }
            Text { text: "音量增减"; color: themeManager.textSecondary }
            
            Text { text: "N / P"; font.family: "Consolas"; color: themeManager.accent }
            Text { text: "下一首 / 上一首"; color: themeManager.textSecondary }
            
            Text { text: "M"; font.family: "Consolas"; color: themeManager.accent }
            Text { text: "静音切换"; color: themeManager.textSecondary }
            
            Text { text: "F"; font.family: "Consolas"; color: themeManager.accent }
            Text { text: "全屏歌词"; color: themeManager.textSecondary }
            
            Text { text: "Ctrl+F"; font.family: "Consolas"; color: themeManager.accent }
            Text { text: "搜索"; color: themeManager.textSecondary }
            
            Text { text: "Ctrl+S"; font.family: "Consolas"; color: themeManager.accent }
            Text { text: "打开设置"; color: themeManager.textSecondary }
        }
    }
}
```

**验证:** 按Space暂停/播放，按N/P切歌，按M静音等

---

### Task 6: 实现歌词显示系统 (LyricsParser)

**目标:** 解析LRC格式歌词文件，在底部播放栏显示同步滚动歌词，支持全屏歌词模式。

**Files:**
- Create: `src/core/LyricsParser.h`
- Create: `src/core/LyricsParser.cpp`
- Modify: `src/bridge/QmlBridge_Full.h/cpp` (集成)
- Modify: `src/qml/AppWindow.qml` (歌词UI)

---

#### Step 6.1: 创建 LyricsParser.h

```cpp
// src/core/LyricsParser.h
#ifndef LYRICSPARSER_H
#define LYRICSPARSER_H

#include <QObject>
#include <QList>
#include <QString>

struct LyricLine {
    qint64 timestamp;  // 时间戳(毫秒)
    QString text;      // 歌词文本
};

class LyricsParser : public QObject {
    Q_OBJECT
    
    Q_PROPERTY(int currentLineIndex READ currentLineIndex NOTIFY currentLineChanged)
    Q_PROPERTY(bool hasLyrics READ hasLyrics NOTIFY lyricsLoaded)
    Q_PROPERTY(QString currentLineText READ currentLineText NOTIFY currentLineChanged)
    
public:
    explicit LyricsParser(QObject *parent = nullptr);
    
    QList<LyricLine> parseLRC(const QString &content);
    QString findLyricFile(const QString &musicFilePath);
    bool loadLyricsForSong(const QString &musicFilePath);
    
    int currentLineIndex() const { return m_currentLineIndex; }
    bool hasLyrics() const { return !m_lyricLines.isEmpty(); }
    QString currentLineText() const;
    QStringList getVisibleLines(int before = 1, int after = 1);
    
public slots:
    void updatePosition(qreal positionInSeconds);
    void clearLyrics();
    
signals:
    void currentLineChanged(int index);
    void lyricsLoaded(bool success);
    void parseError(const QString &error);
    
private:
    qint64 findLineIndexByTime(qint64 timeMs);
    
    QList<LyricLine> m_lyricLines;
    int m_currentLineIndex = -1;
};

#endif // LYRICSPARSER_H
```

---

#### Step 6.2: 实现 LyricsParser.cpp

```cpp
// src/core/LyricsParser.cpp
#include "LyricsParser.h"
#include <QDebug>
#include <QFile>
#include <QFileInfo>
#include <QRegularExpression>

LyricsParser::LyricsParser(QObject *parent)
    : QObject(parent) {
}

QList<LyricLine> LyricsParser::parseLRC(const QString &content) {
    QList<LyricLine> lines;
    
    if (content.isEmpty()) {
        emit parseError("歌词内容为空");
        return lines;
    }
    
    QRegularExpression timeRegex(R"(\[(\d{2}):(\d{2})\.(\d{2,3})\])");
    QStringList contentLines = content.split('\n', QString::SkipEmptyParts);
    
    for (const QString &line : contentLines) {
        QRegularExpressionMatchIterator it = timeRegex.globalMatch(line);
        QString remainingText = line;
        
        QList<QPair<qint64, QString>> timestamps;
        
        while (it.hasNext()) {
            QRegularExpressionMatch match = it.next();
            int minutes = match.captured(1).toInt();
            int seconds = match.captured(2).toInt();
            int millis = match.captured(3).toInt();
            
            // 补齐毫秒位
            QString msStr = match.captured(3);
            if (msStr.length() == 2) {
                millis *= 10;  // xx -> xx0
            }
            
            qint64 totalMs = (minutes * 60 + seconds) * 1000 + millis;
            timestamps.append(qMakePair(totalMs, ""));
            
            // 从文本中移除时间标签
            remainingText.replace(match.captured(), "");
        }
        
        remainingText = remainingText.trimmed();
        
        // 跳过元数据行
        if (remainingText.startsWith("[") || remainingText.isEmpty()) {
            continue;
        }
        
        // 为每个时间戳创建一行
        for (const auto &pair : timestamps) {
            LyricLine lyricLine;
            lyricLine.timestamp = pair.first;
            lyricLine.text = remainingText;
            lines.append(lyricLine);
        }
    }
    
    // 按时间排序
    std::sort(lines.begin(), lines.end(), [](const LyricLine &a, const LyricLine &b) {
        return a.timestamp < b.timestamp;
    });
    
    qDebug() << "[LyricsParser] 解析完成，共" << lines.size() << "行歌词";
    return lines;
}

QString LyricsParser::findLyricFile(const QString &musicFilePath) {
    if (musicFilePath.isEmpty()) return "";
    
    QFileInfo musicFile(musicFilePath);
    QDir dir = musicFile.absoluteDir();
    QString baseName = musicFile.completeBaseName();
    
    // 尝试多种可能的歌词文件名
    QStringList possibleNames = {
        baseName + ".lrc",
        baseName + ".LRC",
        baseName + ".lyc",
        baseName + ".txt"
    };
    
    for (const QString &name : possibleNames) {
        QString fullPath = dir.filePath(name);
        if (QFile::exists(fullPath)) {
            return fullPath;
        }
    }
    
    return "";
}

bool LyricsParser::loadLyricsForSong(const QString &musicFilePath) {
    clearLyrics();
    
    QString lrcPath = findLyricFile(musicFilePath);
    
    if (lrcPath.isEmpty()) {
        qDebug() << "[LyricsParser] 未找到歌词文件:" << musicFilePath;
        emit lyricsLoaded(false);
        return false;
    }
    
    QFile file(lrcPath);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        emit parseError("无法打开歌词文件: " + lrcPath);
        emit lyricsLoaded(false);
        return false;
    }
    
    QString content = QString::fromUtf8(file.readAll());
    file.close();
    
    m_lyricLines = parseLRC(content);
    
    if (!m_lyricLines.isEmpty()) {
        emit lyricsLoaded(true);
        qDebug() << "[LyricsParser] 成功加载" << m_lyricLines.size() << "行歌词";
        return true;
    }
    
    emit lyricsLoaded(false);
    return false;
}

QString LyricsParser::currentLineText() const {
    if (m_currentLineIndex >= 0 && m_currentLineIndex < m_lyricLines.size()) {
        return m_lyricLines[m_currentLineIndex].text;
    }
    return "";
}

QStringList LyricsParser::getVisibleLines(int before, int after) {
    QStringList visible;
    
    int start = qMax(0, m_currentLineIndex - before);
    int end = qMin(m_lyricLines.size() - 1, m_currentLineIndex + after);
    
    for (int i = start; i <= end; ++i) {
        visible.append(m_lyricLines[i].text);
    }
    
    return visible;
}

void LyricsParser::updatePosition(qreal positionInSeconds) {
    if (m_lyricLines.isEmpty()) return;
    
    qint64 currentTimeMs = static_cast<qint64>(positionInSeconds * 1000);
    int newIndex = findLineIndexByTime(currentTimeMs);
    
    if (newIndex != m_currentLineIndex) {
        m_currentLineIndex = newIndex;
        emit currentLineChanged(newIndex);
    }
}

void LyricsParser::clearLyrics() {
    m_lyricLines.clear();
    m_currentLineIndex = -1;
}

qint64 LyricsParser::findLineIndexByTime(qint64 timeMs) {
    if (m_lyricLines.isEmpty()) return -1;
    
    // 二分查找最近的歌词行
    int left = 0;
    int right = m_lyricLines.size() - 1;
    int result = 0;
    
    while (left <= right) {
        int mid = (left + right) / 2;
        
        if (m_lyricLines[mid].timestamp <= timeMs) {
            result = mid;
            left = mid + 1;
        } else {
            right = mid - 1;
        }
    }
    
    return result;
}
```

**验证:** 解析标准LRC文件成功，时间轴定位准确

---

#### Step 6.3: 集成到 QmlBridge 并添加歌词UI

**在 QmlBridge 中添加：**

```cpp
// 成员变量
#include "../core/LyricsParser.h"
LyricsParser *m_lyricsParser = nullptr;

// 属性
Q_PROPERTY(QString currentLyricLine READ currentLyricLine NOTIFY lyricLineChanged)
Q_PROPERTY(bool hasLyrics READ hasLyrics NOTIFY lyricsStatusChanged)

QString currentLyricLine() const;
bool hasLyrics() const;

// 初始化
m_lyricsParser = new LyricsParser(this);
connect(m_lyricsParser, &LyricsParser::currentLineChanged, this, [this](int index) {
    emit lyricLineChanged(currentLyricLine());
});

connect(m_audioManager, &AudioManager::positionChanged, this, [this](qreal pos) {
    if (m_lyricsParser) {
        m_lyricsParser->updatePosition(pos);
    }
});

// 播放文件时加载歌词
void QmlBridge::loadFile(const QString &filePath) {
    // ... 现有逻辑 ...
    
    if (m_lyricsParser) {
        m_lyricsParser->loadLyricsForSong(filePath);
    }
}
```

**在 AppWindow.qml 底部播放栏添加歌词显示区：**

```qml
// 在歌曲信息下方、进度条上方添加
Rectangle {
    visible: qmlBridge.hasLyrics
    Layout.fillWidth: true
    Layout.preferredHeight: 36
    color: "transparent"
    
    Text {
        anchors.centerIn: parent
        text: qmlBridge.currentLyricLine || ""
        font.pixelSize: 14
        color: themeManager.accent
        elide: Text.ElideMiddle
        style: Text.Raised
        styleColor: "transparent"
    }
}
```

**验证:** 播放带.lrc文件的歌曲时显示同步滚动歌词

---

## Phase 3: 构建系统集成

### Task 7: 更新构建脚本

**目标:** 将新增的C++源文件加入编译流程。

**Files:**
- Modify: `build_full.bat`

---

#### Step 7.1: 添加新文件编译步骤

在 build_full.bat 的 `[3/7] Compiling source files...` 部分添加：

```batch
echo     Compiling AudioManager.cpp...
D:\QTfile\Tools\mingw730_64\bin\g++.exe %COMMON_FLAGS% %INCLUDES% ..\src\core\AudioManager.cpp -o obj\AudioManager.o 2>&1
if errorlevel 1 (
    echo [ERROR] AudioManager.cpp failed!
    goto :error
)
echo     [OK] AudioManager.o

echo     Compiling DataPersistence.cpp...
D:\QTfile\Tools\mingw730_64\bin\g++.exe %COMMON_FLAGS% %INCLUDES% ..\src\core\DataPersistence.cpp -o obj\DataPersistence.o 2>&1
if errorlevel 1 (
    echo [ERROR] DataPersistence.cpp failed!
    goto :error
)
echo     [OK] DataPersistence.o

echo     Compiling LyricsParser.cpp...
D:\QTfile\Tools\mingw730_64\bin\g++.exe %COMMON_FLAGS% %INCLUDES% ..\src\core\LyricsParser.cpp -o obj\LyricsParser.o 2>&1
if errorlevel 1 (
    echo [ERROR] LyricsParser.cpp failed!
    goto :error
)
echo     [OK] LyricsParser.o
```

#### Step 7.2: 更新链接对象列表

修改 OBJECTS 变量：

```batch
set OBJECTS=obj\main.o obj\QmlBridge_Full.o obj\moc_QmlBridge_Full.o obj\AudioManager.o obj\DataPersistence.o obj\LyricsParser.o obj\MusicScanner.o obj\MusicItem.o obj\FileUtils.o obj\moc_MusicScanner.o rcc\qrc_qml.o
```

**验证:** 编译成功生成新的exe文件

---

## 验收检查清单

### 功能测试
- [ ] **数据持久化**: 添加收藏→关闭应用→重新打开→收藏仍在
- [ ] **真实播放**: 选择本地MP3文件→点击播放→听到音乐
- [ ] **主题切换**: 设置中选择浅色→界面变白→选择深色→界面变黑
- [ ] **播放模式**: 切换至随机模式→连续点下一首→顺序随机
- [ ] **键盘快捷键**: 按Space暂停→按N切歌→按M静音
- [ ] **歌词显示**: 播放带.lrc的歌曲→看到同步歌词

### 性能测试
- [ ] 启动时间 < 3秒
- [ ] 播放响应 < 200ms
- [ ] 500条历史加载 < 500ms

### 兼容性测试
- [ ] 中文路径文件名正常
- [ ] 特殊字符歌名显示正确
- [ ] 无崩溃或内存泄漏

---

## 风险缓解措施

| 风险 | 应对策略 |
|------|----------|
| Qt Multimedia缺少解码器 | 提示用户安装K-Lite Codec Pack |
| JSON文件损坏 | .bak备份机制 + 启动校验 |
| 大文件性能问题 | 异步写入 + 分页加载 |
| LRC格式不兼容 | 容错解析 + 手动指定 |

---

**预计总工作量:** ~1150行新代码 (C++ ~850行 + QML ~300行)  
**预估开发时间:** 2-3小时 (使用subagent并行开发)

---

**文档版本:** v1.0  
**创建日期:** 2026-05-06  
**状态:** 待实施
