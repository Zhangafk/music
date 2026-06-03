# MelodyMind v5.0 功能增强设计方案

**日期:** 2026-05-06  
**版本:** v5.0 Design Spec  
**状态:** 已批准，待实施  

---

## 一、项目概述

### 1.1 目标
将 MelodyMind 从模拟播放器升级为功能完整的真实音乐播放器，包含：
- 真实音频播放能力 (Qt Multimedia)
- 数据持久化存储 (JSON)
- 完善的主题系统
- 歌词显示功能
- 播放模式管理
- 键盘快捷键支持

### 1.2 技术栈
- **前端:** QML/Qt Quick 2.12
- **后端:** C++17 / Qt 5.12
- **音频引擎:** Qt Multimedia (QMediaPlayer + QAudioOutput)
- **数据格式:** JSON + QSettings
- **歌词格式:** LRC标准格式

---

## 二、架构设计

### 2.1 整体架构图

```
┌─────────────────────────────────────────────────┐
│                  AppWindow (QML)                 │
├──────────────┬──────────────┬───────────────────┤
│  播放器UI    │   页面内容    │   歌词/均衡器面板 │
│  (底部栏)    │ (6个页面)     │   (可折叠)        │
├──────────────┴──────────────┴───────────────────┤
│              QmlBridge (C++桥接层)               │
├──────────────┬──────────────┬───────────────────┤
│ AudioManager │ DataPersist  │ ThemeManager      │
│ (Qt多媒体)   │ (JSON存储)   │ (主题切换)         │
│ LyricsParser │ PlaylistMgr  │ ShortcutManager   │
│ (LRC解析)   │ (播放队列)   │ (快捷键)          │
└──────────────┴──────────────┴───────────────────┘
```

### 2.2 文件结构

```
src/
├── bridge/
│   ├── QmlBridge_Full.h          # 主桥接类 (扩展)
│   └── QmlBridge_Full.cpp        # 实现 (扩展)
├── core/
│   ├── AudioManager.h            # [新增] 音频管理器
│   ├── AudioManager.cpp          # [新增] Qt Multimedia封装
│   ├── DataPersistence.h         # [新增] 数据持久化
│   ├── DataPersistence.cpp       # [新增] JSON读写
│   ├── LyricsParser.h            # [新增] LRC解析器
│   └── LyricsParser.cpp          # [新增] 歌词处理
└── qml/
    └── AppWindow.qml             # UI增强 (~500行新代码)

docs/
└── superpowers/
    └── specs/
        └── 2026-05-06-v5-enhancement-design.md  # 本文档
```

---

## 三、核心模块详细设计

### 3.1 模块1: 真实音乐播放引擎 (AudioManager)

#### 3.1.1 类定义

```cpp
// AudioManager.h
#ifndef AUDIOMANAGER_H
#define AUDIOMANAGER_H

#include <QObject>
#include <QMediaPlayer>
#include <QAudioOutput>

class AudioManager : public QObject {
    Q_OBJECT
    
    // 暴露给QML的属性
    Q_PROPERTY(qreal position READ position NOTIFY positionChanged)
    Q_PROPERTY(qreal duration READ duration NOTIFY durationChanged)
    Q_PROPERTY(bool isPlaying READ isPlaying NOTIFY playbackStateChanged)
    Q_PROPERTY(int volume READ volume WRITE setVolume NOTIFY volumeChanged)
    Q_PROPERTY(QString currentFile READ currentFile NOTIFY fileChanged)
    
public:
    explicit AudioManager(QObject *parent = nullptr);
    ~AudioManager();
    
    // 属性访问器
    qreal position() const;
    qreal duration() const;
    bool isPlaying() const;
    int volume() const;
    QString currentFile() const;
    
public slots:
    void playFile(const QString &filePath);     // 播放本地文件
    void play();                                 // 继续/开始播放
    void pause();                                // 暂停
    void stop();                                 // 停止
    void setVolume(int volume);                  // 设置音量(0-100)
    void seek(qreal position);                   // 跳转到指定位置(秒)
    void togglePlayPause();                      // 切换播放/暂停
    
signals:
    void positionChanged(qreal position);
    void durationChanged(qreal duration);
    void playbackStateChanged(bool playing);
    void volumeChanged(int volume);
    void fileChanged(const QString &filePath);
    void errorOccurred(const QString &errorMessage);
    
private:
    QMediaPlayer *m_player;
    QAudioOutput *m_audioOutput;
    qreal m_currentPosition = 0;
    qreal m_currentDuration = 0;
    int m_volume = 70;
    QString m_currentFile;
    
private slots:
    void onPositionChanged(qint64 position);
    void onDurationChanged(qint64 duration);
    void onPlaybackStateChanged(QMediaPlayer::PlaybackState state);
    void onErrorOccurred(QMediaPlayer::Error error, const QString &errorString);
};

#endif // AUDIOMANAGER_H
```

#### 3.1.2 关键实现细节

**初始化流程:**
```cpp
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
}
```

**播放文件:**
```cpp
void AudioManager::playFile(const QString &filePath) {
    if (!QFile::exists(filePath)) {
        emit errorOccurred("文件不存在: " + filePath);
        return;
    }
    
    m_currentFile = filePath;
    m_player->setSource(QUrl::fromLocalFile(filePath));
    m_player->play();
    
    emit fileChanged(filePath);
}
```

**集成方式:**
- 在 `QmlBridge` 中持有 `AudioManager` 实例
- `QmlBridge::play()` 委托给 `m_audioManager->play()`
- 保持现有公共API不变，内部实现替换

---

### 3.2 模块2: 数据持久化系统 (DataPersistence)

#### 3.2.1 存储位置与结构

```
%APPDATA%/MelodyMind/  (Windows)
~/.config/MelodyMind/   (Linux/macOS)

├── config.ini           # QSettings (主题、音量等配置)
├── history.json         # 播放历史记录
├── favorites.json       # 收藏列表
└── playlists.json       # 自定义播放列表 (可选)
```

#### 3.2.2 JSON数据结构

**history.json 示例:**
```json
{
  "version": "1.0",
  "metadata": {
    "created": "2026-04-01T00:00:00",
    "lastUpdated": "2026-05-06T10:30:00",
    "totalRecords": 156
  },
  "records": [
    {
      "id": "hist_20260506103000_1234",
      "title": "Blinding Lights",
      "artist": "The Weeknd",
      "duration": 200,
      "filePath": "C:/Music/TheWeeknd/BlindingLights.mp3",
      "source": "library",
      "playCount": 15,
      "firstPlayed": "2026-04-01T14:20:00",
      "lastPlayed": "2026-05-06T10:30:00",
      "completionRate": 85
    }
  ]
}
```

**favorites.json 示例:**
```json
{
  "version": "1.0",
  "favorites": [
    {
      "id": "fav_Blinding Lights - The Weeknd",
      "title": "Blinding Lights",
      "artist": "The Weeknd",
      "duration": 200,
      "filePath": "C:/Music/TheWeeknd/BlindingLights.mp3",
      "addedDate": "2026-04-15",
      "tags": ["高能量", "傍晚", "最近添加"],
      "playCount": 8,
      "completionRate": 92
    }
  ]
}
```

#### 3.2.3 核心API设计

```cpp
// DataPersistence.h
class DataPersistence : public QObject {
    Q_OBJECT
    
public:
    explicit DataPersistence(QObject *parent = nullptr);
    
    // ========== 播放历史 ==========
    QVariantList loadHistory();
    bool saveHistory(const QVariantList &historyList);
    bool appendHistoryItem(const QVariantMap &item);
    bool removeHistoryItem(const QString &id);
    bool clearHistory();
    
    // ========== 收藏 ==========
    QVariantList loadFavorites();
    bool saveFavorites(const QVariantList &favoritesList);
    bool addFavorite(const QVariantMap &item);
    bool removeFavorite(const QString &id);
    bool clearAllFavorites();
    
    // ========== 工具方法 ==========
    QString getDataPath();           // 获取数据目录路径
    bool ensureDataDirExists();      // 确保目录存在
    void backupData();              // 备份当前数据
    
signals:
    void dataSaved(const QString &dataType);
    void dataLoadFailed(const QString &error);
    
private:
    QString readJsonFile(const QString &fileName);
    bool writeJsonFile(const QString &fileName, const QJsonDocument &doc);
    QString m_dataDir;
};
```

#### 3.2.4 自动保存策略

- **触发时机:** 每次 `addToHistory()` / `addToFavorites()` 后立即保存
- **写入方式:** 异步写入（使用 `QTimer::singleShot(0, ...)`）
- **防丢失机制:** 写入前先备份旧文件为 `.bak`
- **容量限制:** 历史500条，收藏无限制（但UI分页）

---

### 3.3 模块3: 主题系统完善

#### 3.3.1 当前问题分析

**问题1:** 设置页可选择"深色/浅色"，但颜色硬编码在 `themeManager` 对象中  
**问题2:** 切换主题后未触发UI重绘  
**问题3:** 缺少多套配色方案支持  

#### 3.3.2 解决方案

**方案A: 动态属性绑定（推荐）**

```qml
// AppWindow.qml
QtObject {
    id: themeManager
    
    // 动态计算属性
    property bool isDarkMode: qmlBridge.currentTheme === "dark"
    
    property color backgroundPrimary: isDarkMode ? "#0a0a1a" : "#fafafa"
    property color backgroundSecondary: isDarkMode ? "#151528" : "#ffffff"
    property color surfaceColor: isDarkMode ? "#2a2a45" : "#e8e8ee"
    property color textPrimary: isDarkMode ? "#ffffff" : "#000000"
    property color textSecondary: isDarkMode ? "#e8e8f5" : "#333333"
    property color accent: isDarkMode ? "#ff4757" : "#cc2233"
    // ... 其他属性
}

// 监听主题变更
Connections {
    target: qmlBridge
    onThemeChanged: function(theme) {
        console.log("[主题] 切换至:", theme === "dark" ? "深色" : "浅色")
        // 强制所有绑定重新求值
    }
}
```

**方案B: 主题预设对象（扩展）**

```qml
// 支持多套主题
property var themes: ({
    "dark": { bg: "#0a0a1a", text: "#fff", accent: "#ff4757" },
    "light": { bg: "#fafafa", text: "#000", accent: "#cc2233" },
    "ocean": { bg: "#0a1628", text: "#e0f7fa", accent: "#00bcd4" },  // 未来
    "forest": { bg: "#1a2f1a", text: "#c8e6c9", accent: "#4caf50" }   // 未来
})
```

#### 3.3.3 实施步骤

1. 将所有硬编码颜色替换为 `themeManager.xxx` 属性引用
2. 在设置页面切换RadioButton时触发 `qmlBridge.setCurrentTheme()`
3. 测试深色/浅色模式下的视觉效果
4. （可选）添加过渡动画效果

---

### 3.4 模块4: 歌词显示系统 (LyricsParser)

#### 3.4.1 支持的歌词格式

**标准LRC格式示例:**
```
[ti:Blinding Lights]
[ar:The Weeknd]
[al:After Hours]
[by:MelodyMind]
[00:12.34]I've been tryna call
[00:16.78]I've been on my own for long enough
[00:22.50]Maybe you can show me how to love, maybe
[00:28.90]I'm going through withdrawals
...
```

#### 3.4.2 解析器设计

```cpp
// LyricsParser.h
struct LyricLine {
    qint64 timestamp;  // 时间戳(毫秒)
    QString text;      // 歌词文本
};

class LyricsParser : public QObject {
    Q_OBJECT
    
    Q_PROPERTY(int currentLineIndex READ currentLineIndex NOTIFY currentLineChanged)
    Q_PROPERTY(bool hasLyrics READ hasLyrics NOTIFY lyricsLoaded)
    
public:
    explicit LyricsParser(QObject *parent = nullptr);
    
    QList<LyricLine> parseLRC(const QString &content);
    QString findLyricFile(const QString &musicFilePath);  // 自动匹配.lrc文件
    bool loadLyricsForSong(const QString &musicFilePath);
    
    int currentLineIndex() const;
    bool hasLyrics() const;
    QString getCurrentLineText() const;
    QStringList getVisibleLines(int before = 2, int after = 2);  // 获取可见行
    
public slots:
    void updatePosition(qreal positionInSeconds);  // 更新当前位置
    
signals:
    void currentLineChanged(int index);
    void lyricsLoaded(bool success);
    void parseError(const QString &error);
    
private:
    QList<LyricLine> m_lyricLines;
    int m_currentLineIndex = -1;
    qint64 findLineIndexByTime(qint64 timeMs);
};
```

#### 3.4.3 UI布局设计

**底部播放栏增强版:**
```
┌──────────────────────────────────────────────────────┐
│ [封面]  歌曲名 - 艺术家                    [❤️][📝]  │
│         🎵 我一直在尝试呼唤                          │
│              也许你可以教我如何去爱                   │
├──────────────────────────────────────────────────────┤
│ ▌▌▌▌▌▌▌▌▌▌▌▌▌▌▌▌▌▌░░░░░░░░  02:34 / 04:12  🔊 70%│
│ [⏮][🔀][▶️][🔁][⏭]                        [🔀模式] │
└──────────────────────────────────────────────────────┘
```

**全屏歌词模式（按F键触发）:**
```
┌────────────────────────────────────────────┐
│                                            │
│                                            │
│          我无法入睡，直到感觉到你           │
│              🎵 我一直在呼唤                │  ← 高亮行(大字号+发光)
│          我一直在黑暗中徘徊                 │
│              也许你能给我指路               │
│                                            │
│                                            │
│                    Blinding Lights          │
│                    The Weeknd              │
│                                            │
└────────────────────────────────────────────┘
```

---

### 3.5 模块5: 播放模式管理

#### 3.5.1 三种模式定义

| 模式 | 枚举值 | 图标 | 行为描述 |
|------|--------|------|----------|
| 列表循环 | `LoopAll` | 🔁 | 播完最后一首后回到第一首继续 |
| 随机播放 | `Shuffle` | 🔀 | 从剩余歌曲中随机选择下一首 |
| 单曲循环 | `RepeatOne` | 🔂 | 当前歌曲结束后立即重新播放 |

#### 3.5.2 状态管理实现

```cpp
// QmlBridge 新增属性和枚举
enum PlayMode {
    LoopAll = 0,
    Shuffle = 1,
    RepeatOne = 2
};
Q_ENUMS(PlayMode)

Q_PROPERTY(int currentPlayMode READ currentPlayMode WRITE setCurrentPlayMode NOTIFY playModeChanged)

// nextTrack() 方法修改
void QmlBridge::nextTrack() {
    switch (m_currentPlayMode) {
        case LoopAll:
            m_currentTrackIndex = (m_currentTrackIndex + 1) % m_playlistTitles.size();
            break;
            
        case Shuffle:
            m_currentTrackIndex = qrand() % m_playlistTitles.size();
            while (m_currentTrackIndex == m_previousIndex && m_playlistTitles.size() > 1) {
                m_currentTrackIndex = qrand() % m_playlistTitles.size();
            }
            break;
            
        case RepeatOne:
            // 不改变索引，重新播放当前歌曲
            break;
    }
    
    updateCurrentTrackInfo();
    play();  // 自动播放
}

// UI按钮组 (三选一RadioButton或图标按钮循环切换)
```

#### 3.5.3 UI交互设计

**位置:** 底部播放栏，上一首/下一首按钮中间  
**样式:** 图标按钮，点击循环切换三种模式  
**视觉反馈:** 当前模式图标高亮显示  

---

### 3.6 模块6: 键盘快捷键系统

#### 3.6.1 快捷键映射表

| 快捷键 | 功能 | 目标方法 | 全局响应 |
|--------|------|----------|----------|
| `Space` | 播放/暂停 | `togglePlayPause()` | ✅ |
| `←` | 后退5秒 | `seek(pos - 5)` | ❌ 需焦点 |
| `→` | 快进5秒 | `seek(pos + 5)` | ❌ 需焦点 |
| `↑` | 音量+5% | `setVolume(vol + 5)` | ✅ |
| `↓` | 音量-5% | `setVolume(vol - 5)` | ✅ |
| `N` | 下一首 | `nextTrack()` | ✅ |
| `P` | 上一首 | `previousTrack()` | ✅ |
| `M` | 静音切换 | `toggleMute()` | ✅ |
| `F` | 全屏歌词 | `toggleFullscreenLyrics()` | ✅ |
| `Ctrl+F` | 聚焦搜索框 | `focusSearchBar()` | ✅ |
| `Ctrl+S` | 打开设置 | `openSettings()` | ✅ |
| `Esc` | 退出全屏 | `exitFullscreen()` | ✅ |

#### 3.6.2 实现方式

**全局快捷键 (推荐):**
```qml
// AppWindow.qml 根级别
Shortcut {
    sequence: "Space"
    context: Qt.ApplicationShortcut
    onActivated: qmlBridge.togglePlayPause()
}

Shortcut {
    sequence: "Up"
    context: Qt.ApplicationShortcut
    onActivated: qmlBridge.setVolume(qmlBridge.volume + 5)
}

// ... 其他快捷键
```

**需要焦点的快捷键:**
```qml
// 在特定组件内
Keys.onLeftPressed: qmlBridge.seek(qmlBridge.position - 5)
Keys.onRightPressed: qmlBridge.seek(qmlBridge.position + 5)
```

#### 3.6.3 快捷键提示界面

在设置页面增加"快捷键说明"区域：
```
┌─────────────────────────────────────┐
│ ⌨️ 键盘快捷键                       │
├─────────────────────────────────────┤
│ Space    播放/暂停                  │
│ ← / →    后退/快进 5秒             │
│ ↑ / ↓    音量增减                   │
│ N / P     下一首 / 上一首           │
│ M        静音切换                   │
│ F        全屏歌词                   │
│ Ctrl+F   搜索                      │
│ Ctrl+S   设置                      │
└─────────────────────────────────────┘
```

---

## 四、实施计划

### Phase 1: 基础层 (预计 ~600行代码)

**任务1.1: 数据持久化系统** (~250行 C++)
- [ ] 创建 `DataPersistence` 类
- [ ] 实现 JSON 读写工具方法
- [ ] 实现历史记录的加载/保存/追加/删除
- [ ] 实现收藏列表的 CRUD 操作
- [ ] 集成到 `QmlBridge` 的现有方法中
- [ ] 应用启动时自动加载数据
- [ ] 单元测试：验证数据完整性

**任务1.2: 真实音乐播放引擎** (~200行 C++)
- [ ] 创建 `AudioManager` 类 (基于 Qt Multimedia)
- [ ] 封装 QMediaPlayer 和 QAudioOutput
- [ ] 实现播放/暂停/停止/seek/volume 接口
- [ ] 处理错误情况（文件不存在、格式不支持等）
- [ ] 替换 `QmlBridge` 中的模拟定时器逻辑
- [ ] 测试本地 MP3/WAV 文件播放

**任务1.3: 主题系统完善** (~150行 QML修改)
- [ ] 重构 `themeManager` 为动态属性
- [ ] 替换所有硬编码颜色引用
- [ ] 实现主题切换信号响应
- [ ] 测试深色/浅色模式视觉效果
- [ ] （可选）添加主题过渡动画

### Phase 2: 体验层 (预计 ~550行代码)

**任务2.1: 播放模式切换** (~80行 C++ + ~40行 QML)
- [ ] 定义 `PlayMode` 枚举
- [ ] 修改 `nextTrack()` 逻辑支持三种模式
- [ ] 在底部播放栏添加模式切换按钮
- [ ] 实现按钮图标循环切换动画
- [ ] 测试各模式下的播放行为

**任务2.2: 键盘快捷键** (~120行 QML)
- [ ] 定义全局 Shortcut 组件集合
- [ ] 实现所有16个快捷键映射
- [ ] 处理快捷键冲突（如输入框内不响应）
- [ ] 在设置页面添加快捷键帮助文档
- [ ] 测试各快捷键响应

**任务2.3: 歌词显示系统** (~160行 C++ + ~150行 QML)
- [ ] 创建 `LyricsParser` 类
- [ ] 实现 LRC 格式解析算法
- [ ] 实现自动匹配 .lrc 文件逻辑
- [ ] 实现时间轴同步定位算法
- [ ] 在底部播放栏嵌入歌词显示区（2-3行）
- [ ] 实现全屏歌词模式（按F键触发）
- [ ] 实现歌词滚动和高亮动画
- [ ] 测试多种LRC文件兼容性

### Phase 3: 优化与测试

**任务3.1: 性能优化**
- [ ] 大文件JSON异步写入优化
- [ ] 歌词解析缓存机制
- [ ] 内存占用监控

**任务3.2: 错误处理完善**
- [ ] 文件读取失败友好提示
- [ ] 音频解码错误恢复机制
- [ ] 数据损坏自动修复

**任务3.3: 用户体验打磨**
- [ ] 加载状态指示器
- [ ] 操作成功/失败Toast提示
- [ ] 边界情况测试（空列表、超大文件等）

---

## 五、风险评估与缓解

| 风险 | 影响 | 概率 | 缓解措施 |
|------|------|------|----------|
| Qt Multimedia编解码器缺失 | 无法播放某些格式 | 中 | 提前检测并提示用户安装K-Lite Codec Pack |
| JSON文件损坏导致数据丢失 | 用户历史/收藏清空 | 低 | .bak备份机制 + 启动时校验 |
| 性能问题（大量历史记录） | UI卡顿 | 低 | 分页加载 + 虚拟化ListView |
| LRC格式不统一 | 解析失败 | 中 | 容错解析 + 手动指定歌词文件 |
| 快捷键冲突 | 与系统或其他应用冲突 | 低 | 可自定义快捷键映射表 |

---

## 六、验收标准

### 功能验收
- [ ] 能正常播放本地 MP3/WAV/FLAC 文件
- [ ] 重启应用后历史记录和收藏保留
- [ ] 深色/浅色主题切换即时生效
- [ ] 三种播放模式行为正确
- [ ] 所有快捷键可正常工作
- [ ] LRC歌词同步显示准确（误差<100ms）

### 性能验收
- [ ] 应用启动时间 < 3秒（含数据加载）
- [ ] 播放/暂停响应 < 100ms
- [ ] 500条历史记录加载 < 500ms
- [ ] 内存占用 < 150MB

### 兼容性验收
- [ ] Windows 10/11 正常运行
- [ ] 中文路径/文件名支持
- [ ] 特殊字符歌名正确显示

---

## 七、后续扩展方向 (v6.0规划)

- ☁️ 云端同步（用户账户系统）
- 🎵 在线音乐流媒体接入（网易云/QQ音乐API）
- 🤖 AI智能推荐升级（真实机器学习模型）
- 📊 听歌统计可视化图表
- 🎨 主题商店（用户自制主题分享）
- 🔌 插件系统（第三方扩展）

---

**文档版本历史:**
- v1.0 (2026-05-06): 初始设计方案，包含6个核心模块
- 待审批后进入实施阶段
