# MelodyMind - AI 智能推荐音乐播放器

## 项目概述

MelodyMind 是一款基于 Qt/QML 技术栈开发的桌面端智能音乐播放器，核心特色是集成 DeepSeek 大语言模型实现个性化音乐推荐。项目采用 C++ 后端引擎 + QML 前端渲染的架构，支持本地音乐播放、在线搜索（网易云音乐 API）、AI 智能推荐、用户行为分析、评论收藏等完整功能。

- **开发周期**: 独立开发，约 3 个月
- **代码规模**: 40+ 个 C++ 类，23+ 个 QML 文件，约 15,000+ 行代码
- **技术栈**: C++17 / Qt 5.12 / QML / MinGW 64-bit / MySQL 5.6 / Redis / DeepSeek API

---

## 技术栈选型与理由

### 1. 为什么选择 Qt/QML 而不是 Electron/Web 技术？

| 维度 | Qt/QML | Electron |
|------|--------|----------|
| **内存占用** | ~50-80MB（原生渲染） | ~200-400MB（内嵌 Chromium） |
| **启动速度** | <1s 冷启动 | 3-5s 冷启动 |
| **音频处理** | 可直接调用系统音频 API（miniaudio） | 受限于 Web Audio API，延迟较高 |
| **跨平台** | Windows/macOS/Linux 原生编译 | 依赖 Node.js 运行时 |
| **UI 渲染** | GPU 加速的 Scene Graph，60fps 流畅 | Chromium 渲染层，多层嵌套性能差 |
| **C++ 集成** | 原生 C++，零序列化开销 | 通过 IPC（JSON/Protobuf）通信 |

**选型结论**: 音乐播放器对音频延迟、内存占用、启动速度要求较高，Qt/QML 能提供接近原生的性能表现。同时 QML 的声明式语法让 UI 开发效率远高于传统 Qt Widgets。

### 2. 为什么选择 miniaudio 而不是 Qt Multimedia？

- **miniaudio 是单头文件库（header-only）**: 编译集成零配置，不需要额外的 .dll/.so 依赖
- **支持更多格式**: 原生支持 MP3（通过 minimp3）、WAV、FLAC，通过 stb_vorbis 扩展支持 OGG
- **跨平台一致性**: miniaudio 在 Windows/macOS/Linux 行为完全一致，而 Qt Multimedia 在不同平台的后端差异较大（Windows 用 WMF，Linux 用 GStreamer，macOS 用 AVFoundation）
- **精细控制**: 可直接访问 PCM 数据缓冲区，便于实现均衡器和音频特效
- **许可证友好**: 公共领域（Unlicense），无商业限制

### 3. 为什么选择 C++17？

- `std::optional` / `std::variant` 处理可选值和类型安全联合体
- 结构化绑定简化多返回值
- `if constexpr` 编译期分支，替代运行时 `#ifdef`
- `std::string_view` 避免字符串拷贝

### 4. 为什么选择 DeepSeek 而不是其他 LLM？

- **API 兼容 OpenAI 格式**: 标准的 chat completions 接口，切换成本低
- **中文理解能力强**: 对中文音乐术语（如"民谣"、"摇滚"、"轻音乐"）的理解优于大部分英文模型
- **性价比高**: 推荐关键词生成只需短上下文调用，DeepSeek 的定价策略适合高频调用场景
- **流式 SSE 支持**: 可以实时展示 AI 思考过程，提升用户体验

---

## 系统架构设计

### 整体架构（分层设计）

```
┌─────────────────────────────────────────────────────┐
│                   QML UI 层                         │
│  AppWindow / HomePage / LibraryPage / ProfilePanel   │
│  BottomPlayerBar / LeftNavigationPane / SearchPage    │
├─────────────────────────────────────────────────────┤
│                 QmlBridge 桥接层                     │
│        60+ Q_PROPERTY / Q_INVOKABLE / Signals        │
│         Facade 模式统一暴露 C++ 能力给 QML            │
├─────────────────────────────────────────────────────┤
│                 C++ 核心引擎层                        │
│  ┌──────────┐ ┌───────────┐ ┌────────────┐          │
│  │ Audio    │ │ AI        │ │ Online     │          │
│  │ Player   │ │ Recommend │ │ Music      │          │
│  │(miniaudio)│ │ Pipeline  │ │ Service    │          │
│  └──────────┘ └───────────┘ └────────────┘          │
│  ┌──────────┐ ┌───────────┐ ┌────────────┐          │
│  │ Equalizer│ │ Lyrics    │ │ Music      │          │
│  │(Biquad)  │ │ Parser    │ │ Scanner    │          │
│  └──────────┘ └───────────┘ └────────────┘          │
├─────────────────────────────────────────────────────┤
│                 数据持久化层                          │
│  ┌──────┐  ┌───────┐  ┌──────┐  ┌──────────────┐  │
│  │MySQL │  │SQLite │  │Redis │  │ JSON Files   │  │
│  │用户/  │  │行为/  │  │缓存  │  │收藏/评论/    │  │
│  │评论  │  │特征  │  │会话  │  │播放历史/设置  │  │
│  └──────┘  └───────┘  └──────┘  └──────────────┘  │
└─────────────────────────────────────────────────────┘
```

### 为什么采用 Facade（门面）模式？

项目中 `QmlBridge_Full` 作为唯一的 C++/QML 桥接类，聚合了音频播放、AI 推荐、在线搜索、评论管理、收藏等 60+ 个 `Q_PROPERTY`。

**选型理由**:
- QML 只需要一个 context property 就能访问所有后端能力
- 避免了多个 QObject 同时暴露给 QML 导致的命名冲突
- 信号转发统一管理，便于调试和日志追踪
- 后端模块内部高内聚，通过 QmlBridge 低耦合暴露接口

**权衡**: QmlBridge 代码量较大（约 3600 行），在实践中如果模块继续膨胀，可以考虑拆分为多个 Context Property（如 `AudioBridge`, `RecommendBridge`, `AuthBridge`）。

---

## 核心功能模块详解

### 1. AI 智能推荐系统

#### 推荐管线架构

这是项目最核心的技术亮点，采用「DeepSeek 关键词 + 在线搜索」的混合推荐策略：

```
用户行为追踪 → 行为数据汇总 → DeepSeek 关键词生成 → 并行在线搜索 → 智能排序 → 缓存
     │                │                  │                    │              │          │
BehaviorTracker  BehaviorAnalyzer   DeepSeekService    OnlineMusicService  去重+排序  CacheManager
(QSettings)     (behaviorSummary)  (5s超时/降级)       (QNetworkAccessMgr)            (L1/L2/L3)
```

#### 具体流程

1. **行为数据收集（BehaviorTracker）**:
   - 通过 `trackPlay()`, `trackSkip()`, `trackComplete()`, `trackFavorite()`, `trackSearch()` 追踪用户行为
   - 数据持久化到 QSettings（Windows 注册表），包括播放次数、跳过次数、收藏数、搜索关键词等

2. **行为分析 + 关键词生成**:
   - `BehaviorAnalyzer` 汇总行为数据生成 `behaviorSummary` 文本（如"最近常听周杰伦、薛之谦，偏好流行和民谣"）
   - 调用 `DeepSeekService::generateRecommendationKeywords(behaviorSummary)`
   - DeepSeek 返回 5-6 个搜索友好的短关键词（如"热歌榜"、"民谣"、"周杰伦"）

3. **DeepSeek 调用的容错设计**:
   - 5 秒超时机制：通过 `QTimer` 实现，超时后立即降级到预设关键词
   - 降级关键词池：`["热歌榜", "流行", "经典", "轻音乐", "摇滚"]`
   - 错误即时降级：网络错误/API 限流等任何异常都触发降级
   - 自动重试：如果 AI 推荐结果为 0，自动用通用热门关键词重试一次

4. **并行在线搜索**:
   - 每个关键词独立发起搜索（`OnlineMusicService::searchWithDetails`）
   - 使用 `QAtomicInt m_pendingSearchCount` 追踪未完成的搜索数量
   - 所有搜索结果汇总后统一去重（按 songId）和智能排序
   - 15 秒兜底超时：`m_searchTimeoutTimer` 确保不会无限等待

5. **智能排序**:
   - 过滤空标题/空歌曲
   - VIP 歌曲标记（fee=1）但不跳过（大部分可播放）
   - 去重后截取最多 40 首

#### DeepSeek SSE 流式解析

```cpp
// 核心数据结构
struct PendingRequest {
    QString requestType;          // "chat" / "rec_keywords" / "emotion"
    QString accumulatedResponse;  // 已累积的响应
    QString lineBuffer;           // 跨 chunk 的不完整行缓冲
};
```

SSE（Server-Sent Events）返回的数据可能在一个 TCP 包中被截断，导致 JSON 行不完整。解决方案：
- 维护 `lineBuffer` 缓冲不完整的行
- 每收到新数据先追加到 `lineBuffer`
- 按换行符拆分，处理完整行，保留最后一段（可能不完整）
- 通过 `data: ` 前缀识别有效数据行

### 2. 三级缓存系统

```
读取路径: L1 内存(QVariantMap + TTL) → L2 Redis(RESP协议) → L3 JSON文件(磁盘)
写入路径: L1 内存 + L2 Redis(异步) + L3 JSON(异步)
```

| 缓存层 | 存储 | TTL | 用途 |
|--------|------|-----|------|
| L1 内存 | `QMap<QString, CacheEntry>` | 可配置 | 热数据极速访问 |
| L2 Redis | RESP 协议 + QTcpSocket | 可配置 | 分布式缓存/跨进程共享 |
| L3 JSON | 本地文件 `D:/AI/music-cache/data/` | 永久 | 离线兜底 |

**Key 命名规范**:
```
mel:mind:rec:{date}        -- AI推荐结果 (24h TTL)
mel:mind:daily:{date}      -- 每日推荐 (24h)
mel:mind:emotion:{type}    -- 情绪推荐 (6h)
mel:mind:search:{keyword}  -- 搜索结果 (30min)
mel:mind:url:{songId}      -- 歌曲播放URL (30min)
mel:mind:session:{token}   -- 用户会话 (7d)
```

**设计考量**: Redis 为可选依赖，连接失败时自动降级到 L1+L3。通过 `CacheManager::isRedisConnected()` 判断，搜索缓存和 URL 缓存优先使用 Redis（频繁读写的热数据），而收藏/评论等持久数据直接用 JSON 文件。

### 3. 自研 Redis 客户端

项目没有使用 hiredis 等第三方 Redis 客户端库，而是基于 RESP（REdis Serialization Protocol）协议自研了一个轻量级客户端：

```cpp
class RedisClient : public QObject {
    QTcpSocket *m_socket;
    QQueue<PendingCommand> m_commandQueue;  // 命令队列
public:
    void get(const QString &key, std::function<void(QByteArray)> callback);
    void set(const QString &key, const QByteArray &value, int ttlSeconds = 0);
    void del(const QString &key);
    void hset(const QString &key, const QString &field, const QByteArray &value);
    void hget(const QString &key, const QString &field, std::function<void(QByteArray)> callback);
    void hgetall(const QString &key, std::function<void(QMap<QString, QByteArray>>)> callback);
    void setJson(const QString &key, const QJsonObject &obj, int ttl = 0);
    void getJson(const QString &key, std::function<void(QJsonObject)> callback);
};
```

**关键技术点**:
- 基于 `QTcpSocket` 异步通信，命令排队执行，回调返回结果
- RESP 协议编码/解码：Simple String / Error / Integer / Bulk String / Array 五种类型
- 连接断开自动重连，连接拒绝降级为 `qDebug`（不阻塞用户）
- 支持批量操作 Pipeline 模式

**为什么自研而不是用 hiredis？**
- hiredis 需要额外编译和链接，增加构建复杂度
- 项目只需要基础的 GET/SET/HSET 操作，不需要 Pub/Sub/Lua 脚本
- 基于 Qt 的异步信号槽机制，与现有架构天然契合

### 4. 音频播放引擎

基于 miniaudio 的单头文件音频引擎实现：

```cpp
class AudioPlayer : public QObject {
    void *m_engine = nullptr;      // ma_engine
    void *m_currentSound = nullptr; // ma_sound
public:
    bool loadFile(const QString &filePath);
    void play();
    void pause();
    void stop();
    void seek(float positionInSeconds);
    void setVolume(int volume);  // 0-100
signals:
    void stateChanged(PlaybackState newState);
    void positionChanged(float positionInSeconds);  // 100ms 定时器驱动
    void durationChanged(float durationInSeconds);
    void errorOccurred(const QString &message);
    void playbackFinished();
};
```

**10 频段参数均衡器**（基于 Biquad Filter）:
- 支持三种滤波器类型：PeakingEQ（参数均衡）、LowShelf（低频搁架）、HighShelf（高频搁架）
- 10 种预设：Flat / Classical / Pop / Rock / Jazz / Bass Boost / Treble Boost / Vocal / Electronic / Custom
- JSON 导入/导出自定义 EQ 曲线

**歌词同步系统**:
- 混合模式：本地 LRC 文件优先，网易云 API 在线歌词备用
- LRC 解析器支持 UTF-8 / GBK / Latin1 编码自动检测
- 卡拉 OK 逐字时间戳支持（`KaraokeLine` + `WordTimestamp`）
- 二分查找算法实现歌词行同步（O(log n) 复杂度）
- C++ 侧主动更新 `m_currentLyricIndex`（避免 QML Timer 轮询的延迟和精度问题）

### 5. 用户认证与会话管理

```
注册/登录流程:
1. 用户输入用户名 + 密码
2. SHA-256 哈希密码（不存储明文）
3. MySQL 存储用户信息（mm_users 表）
4. 生成 UUID Token，存入 Redis（7 天 TTL）
5. QSettings 缓存 token + userId + nickname + avatarPath

会话恢复（两阶段）:
Phase 1: 应用启动 → 从 QSettings 本地缓存恢复（不依赖 MySQL，0 延迟）
Phase 2: MySQL 连接成功 → 从 DB 刷新最新用户信息 + Redis 续期
```

**两阶段会话恢复的设计考量**:
- QML `Connections` 无法接收信号发出前的历史信号
- MySQL 连接需要网络/服务启动，可能延迟数秒
- Phase 1 保证用户打开应用后立即看到已登录状态
- Phase 2 保证数据一致性（如其他设备修改了昵称/头像）

### 6. 音乐本地扫描

```cpp
class MusicScanner : public QObject {
signals:
    void scanProgress(int current, int total, int percent, const QString &currentFile);
    void scanCompleted(int totalFound);
    void scanError(const QString &error);
public:
    void startScan(const QString &directoryPath);
    void cancelScan();
};
```

- 递归扫描指定目录，支持 MP3/WAV/FLAC/OGG
- ID3v2.3/v2.4 标签解析（标题/艺术家/专辑/封面提取）
- 进度信号驱动 QML 实时进度条更新
- 支持取消扫描（`QAtomicInt m_cancelled` 原子标志）

---

## QML 前端架构

### 页面结构

```
AppWindow (ApplicationWindow)
├── LeftNavigationPane (左侧导航栏)
│   ├── Logo + 应用名
│   ├── 导航按钮 (首页/发现/音乐库/播放列表/设置)
│   └── 用户头像 + 昵称 (点击打开 ProfilePanel)
├── StackView (页面容器)
│   ├── HomePage (首页: 搜索栏 + Banner + 推荐歌单 + 每日推荐 + 最近播放)
│   ├── SearchPage (搜索: 在线搜索 + 搜索历史)
│   ├── LibraryPage (音乐库: 本地歌曲/播放历史/收藏)
│   ├── PlaylistPage (播放列表: 创建/编辑/智能规则)
│   └── SettingsPage (设置: 主题/音质/缓存/均衡器)
├── AlbumPage (专辑浮层, z:999)
├── BottomPlayerBar (底部播放栏)
│   ├── 歌曲信息 + 封面
│   ├── 播放控制 (上一首/播放暂停/下一首)
│   ├── 进度条 + 时间显示
│   ├── 音量控制
│   └── 歌词预览 + 评论按钮
├── ProfilePanel (用户面板浮层)
│   ├── 登录/注册视图
│   └── 个人资料视图 (头像/昵称/统计)
└── FullscreenLyrics (全屏歌词, z:1000, F 键触发)
```

### QML 关键设计决策

1. **Loader 异步加载**: 子页面通过 Loader 按需加载，减少首屏加载时间
2. **属性绑定而非命令式更新**: 通过 `qmlBridge.currentSongTitle` 等属性绑定自动响应数据变化
3. **ThemeManager 单例**: 统一管理颜色/字体/间距，支持深色/浅色主题切换
4. **Component.onCompleted 时序**: Loader 加载的子组件中 `onCompleted` 先于 Loader 的 `onLoaded`，需要用 `onQmlBridgeChanged` 替代

---

## 数据库设计

### MySQL（用户数据）

```sql
-- 用户表
CREATE TABLE mm_users (
    id INT AUTO_INCREMENT PRIMARY KEY,
    username VARCHAR(32) UNIQUE NOT NULL,
    password VARCHAR(64) NOT NULL,     -- SHA-256 哈希
    nickname VARCHAR(64),
    avatar_path VARCHAR(512),
    bio TEXT,
    created_at DATETIME DEFAULT CURRENT_TIMESTAMP,
    updated_at DATETIME ON UPDATE CURRENT_TIMESTAMP
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

-- 用户统计表
CREATE TABLE mm_user_stats (
    user_id INT PRIMARY KEY REFERENCES mm_users(id),
    play_count INT DEFAULT 0,
    favorite_count INT DEFAULT 0,
    comment_count INT DEFAULT 0,
    total_minutes INT DEFAULT 0
);

-- 评论表
CREATE TABLE mm_comments (
    id INT AUTO_INCREMENT PRIMARY KEY,
    user_id INT REFERENCES mm_users(id),
    song_title VARCHAR(256),
    song_artist VARCHAR(256),
    album_art VARCHAR(512),
    text TEXT,
    rating TINYINT DEFAULT 5,
    created_at DATETIME DEFAULT CURRENT_TIMESTAMP
);
```

### SQLite（本地数据，WAL 模式）

```sql
-- 播放历史
playback_history (id, song_id, user_id, started_at, ended_at,
                 playback_duration_sec, completion_percent, source);

-- 用户行为事件
user_behavior (id, event_id UNIQUE, song_id, user_id, event_type,
              timestamp, playback_progress, session_id, metadata);

-- 音频特征 (28 个维度 + 13 个 MFCC)
audio_features (song_id PK, file_path UNIQUE, file_hash, bpm, energy,
                valence, danceability, spectral_centroid, mfcc_0..mfcc_12);

-- 用户画像
user_profiles (profile_id PK, name, strategy_type, params_json, trigger_rules_json);

-- 推荐缓存
recommendations_cache (cache_key PK, data_json, created_at, expires_at);
```

### JSON 文件存储

| 文件 | 用途 |
|------|------|
| `favorites_{userId}.json` | 按用户隔离的收藏列表 |
| `comments.json` | 评论数据（带 userId + commentId） |
| `play_history.json` | 播放历史记录 |
| `settings.json` | 用户设置（主题/音质/音量） |

---

## 解决的技术难题

### 1. QML 信号时序问题

**问题**: Loader 异步加载子页面时，子页面的 `Component.onCompleted` 在 `qmlBridge` context property 赋值之前执行，导致 `qmlBridge.xxx` 调用失败（null 引用）。

**解决方案**: 使用 `onQmlBridgeChanged` 属性变化处理器替代 `onCompleted`，并添加 `__hasInitialized` 标志防止重复初始化。

### 2. AI 推荐 + 每日推荐竞态条件

**问题**: `AppWindow.onCompleted` 调用 `generateAIRecommendations()` 和 `HomePage` 的 `onQmlBridgeChanged` 调用 `generateDailyRecommendations()` 同时运行，共享 `m_pendingSearchCount` 原子计数器，导致计数错乱、搜索结果丢失。

**解决方案**:
- 移除 AppWindow 的 AI 推荐调用，让 HomePage 统一触发
- 在 `generateDailyRecommendations()` 开头重置所有搜索标志和 `m_pendingSearchCount`
- 用可取消的 `m_searchTimeoutTimer` 替代 `QTimer::singleShot`

### 3. SSE 流式响应的跨 Chunk 行解析

**问题**: DeepSeek SSE 响应通过 `QNetworkReply::readyRead` 分块到达，JSON 行可能在 TCP 包边界被截断。

**解决方案**: 维护 `lineBuffer` 字符串缓冲区，每次收到新数据先追加，再按 `\n` 分割处理完整行，保留最后一段不完整部分。

### 4. 登录状态持久化

**问题**: 应用关闭后重新打开需要重新登录。

**根因**: 三个叠加问题 —— `checkSession()` 依赖 MySQL 连接；`authStateChanged` 信号在 QML 加载前发出；ProfilePanel 默认显示登录视图。

**解决方案**: 两阶段会话恢复（QSettings 即时恢复 + MySQL 延迟刷新）+ QML 属性绑定自动切换视图。

### 5. 封面图片格式兼容

**问题**: 网易云 CDN 返回的封面图可能是 WebP/PNG 格式，但缓存代码只接受 JPEG，导致所有非 JPEG 封面被丢弃。

**解决方案**: 实现 `detectImageFormat()` 函数，通过 magic bytes（文件头字节）识别 JPEG（`FF D8`）、PNG（`89 50 4E 47`）、WebP（`RIFF...WEBP`）、GIF（`47 49 46`）、BMP（`42 4D`），保存时使用正确的文件扩展名。

---

## 优化方向

### 性能优化

1. **QAbstractListModel 替代 QVariantList**: 当前歌曲列表/推荐列表使用 `QVariantList` 作为 QML model，每次数据变化都重新创建整个列表。改用 `QAbstractListModel` 可以实现增量更新（`beginInsertRows/endInsertRows`），大幅减少 QML 重绘开销。

2. **图片异步加载 + 缩略图缓存**: 当前封面图片同步加载，列表滚动时可能卡顿。应实现异步加载 + QCache 缩略图缓存 + 占位图机制。

3. **QmlBridge 拆分**: 单一 QmlBridge 3600+ 行代码维护困难，建议按功能域拆分为多个 Context Property（AudioBridge / RecommendBridge / AuthBridge / LibraryBridge）。

4. **编译优化**: C++ 单元编译耗时较长，可以引入 CMake + Ninja 构建系统替代 qmake，开启 ccache 和 PCH（预编译头）。

### 功能优化

5. **音频特征分析**: 集成 KissFFT 库分析本地音乐的 BPM、能量、频谱等特征，为推荐算法提供更精准的输入（已设计 `audio_features` 表和 `FeatureRepository`，待实现）。

6. **协同过滤推荐**: 当前推荐仅基于用户自身行为，可引入基于相似用户的协同过滤，利用 `audio_features` 的余弦相似度匹配相似歌曲。

7. **离线模式增强**: 在线搜索失败时，基于本地音乐库的标签/流派信息提供本地推荐。

8. **播放列表智能规则**: `PlaylistManager` 已设计了 SmartAuto 类型（基于规则自动生成播放列表），可以实现如"最近 7 天高频歌曲"、"BPM > 120 的运动歌曲"等规则。

### 架构优化

9. **从 Qt 5.12 升级到 Qt 6**: Qt 6 的 QML 引擎（QML Compiler + AOT 编译）性能显著提升，且支持现代 C++20 特性。

10. **微服务化推荐引擎**: 将 AI 推荐管线抽离为独立服务（gRPC/REST API），支持多端共享推荐能力。

11. **测试覆盖**: 引入 Catch2 单元测试框架（已配置但未实现），对核心模块（AudioPlayer、CacheManager、DeepSeekService）编写测试用例。

---

## 项目文件结构

```
MelodyMind/
├── src/
│   ├── main.cpp                          # 入口
│   ├── core/                             # 核心引擎层
│   │   ├── AudioPlayer.h/.cpp            # miniaudio 音频播放器
│   │   ├── OnlineMusicService.h/.cpp     # 网易云音乐 API
│   │   ├── MusicScanner.h/.cpp           # 本地音乐扫描
│   │   ├── Id3TagReader.h/.cpp           # ID3v2 标签解析
│   │   ├── LyricsParser.h/.cpp           # LRC 歌词解析
│   │   ├── RedisClient.h/.cpp            # 自研 Redis 客户端
│   │   ├── CacheManager.h/.cpp           # 三级缓存管理
│   │   ├── CommentManager.h/.cpp         # 评论管理
│   │   ├── ai/                            # AI 模块
│   │   │   ├── DeepSeekService.h/.cpp    # DeepSeek API (SSE)
│   │   │   ├── BehaviorTracker.h/.cpp    # 用户行为追踪
│   │   │   ├── BehaviorAnalyzer.h/.cpp   # 行为分析 + AI 协同
│   │   │   ├── EmotionAnalyzer.h/.cpp    # 情绪分析 (5 种)
│   │   │   ├── NLPEngine.h/.cpp          # 自然语言意图识别
│   │   │   ├── ScenarioManager.h/.cpp    # 8 种场景播放列表
│   │   │   └── PersonalizationEngine.h/.cpp # 时段偏好学习
│   │   ├── player/                        # 播放器增强
│   │   │   ├── Equalizer.h/.cpp          # 10 频段均衡器
│   │   │   ├── LrcParser.h/.cpp          # 增强版歌词解析
│   │   │   ├── LyricsDisplayEngine.h/.cpp # 歌词同步引擎
│   │   │   └── PlaylistManager.h/.cpp    # 播放列表管理
│   │   ├── data/                          # 数据访问层
│   │   │   ├── DatabaseManager.h/.cpp     # SQLite (WAL 模式)
│   │   │   ├── BehaviorRepository.h/.cpp  # 行为事件 CRUD
│   │   │   └── JsonStorage.h/.cpp         # JSON 原子写入
│   │   └── auth/                          # 认证模块
│   │       ├── AuthService.h/.cpp        # 登录/注册/会话
│   │       └── DatabaseService.h/.cpp     # MySQL 连接
│   ├── bridge/                            # C++/QML 桥接层
│   │   └── QmlBridge_Full.h/.cpp         # Facade 桥接 (60+ Q_PROPERTY)
│   ├── qml/                               # QML 前端
│   │   ├── AppWindow.qml                  # 主窗口
│   │   ├── theme/ThemeManager.qml         # 主题管理
│   │   ├── pages/                         # 页面
│   │   │   ├── HomePage.qml               # 首页
│   │   │   ├── LibraryPage.qml            # 音乐库
│   │   │   ├── PlaylistPage.qml           # 播放列表
│   │   │   ├── SettingsPage.qml           # 设置
│   │   │   ├── SearchPage.qml             # 搜索
│   │   │   └── AIAssistantPage.qml        # AI 助手
│   │   ├── widgets/                       # 控件
│   │   │   ├── BottomPlayerBar.qml        # 底部播放栏
│   │   │   ├── LeftNavigationPane.qml     # 左侧导航
│   │   │   └── ProfilePanel.qml          # 用户面板
│   │   └── components/                    # 组件
│   │       ├── MusicCard.qml              # 音乐卡片
│   │       ├── SongListItemDelegate.qml   # 歌曲列表项
│   │       └── RecommendationCardDelegate.qml
│   └── models/                            # 数据模型
│       ├── MusicItem.h                    # 歌曲实体
│       └── UserProfile.h/.cpp            # 用户画像
├── build-v2/
│   ├── MelodyMind_v2_qt5.pro              # 实际构建的 .pro 文件
│   ├── build_release.bat                  # 编译脚本
│   └── bin/MelodyMind.exe                 # 编译输出
└── docs/
    └── decisions/                          # 架构决策记录 (ADR 1-7)
```

---

## 面试高频问题参考

### Q: 为什么要自己实现 Redis 客户端？
A: 项目只需要基础的 GET/SET/HSET 操作，不需要 Pub/Sub、Lua 脚本等高级功能。 hiredis 需要额外编译链接增加构建复杂度，而自研客户端基于 Qt 的 QTcpSocket + 信号槽机制，与现有架构天然契合，代码量仅 300 行左右，维护成本低。RESP 协议本身非常简洁（5 种数据类型 + CRLF 分隔），实现难度不大。

### Q: SSE 流式响应怎么处理跨 Chunk 的不完整行？
A: 维护一个 `lineBuffer` 字符串缓冲区。每次 `readyRead` 回调将新数据追加到 buffer，然后按 `\n` 分割处理完整行，保留最后一段可能不完整的部分。SSE 数据行以 `data: ` 前缀标识，提取后解析 JSON。

### Q: 为什么推荐系统用 DeepSeek 关键词 + 在线搜索，而不是直接让 LLM 返回歌曲列表？
A: 三个原因：(1) LLM 的训练数据截止时间导致无法获取最新歌曲信息；(2) DeepSeek 按输入/输出 token 计费，让 LLM 生成完整歌曲列表成本远高于只生成搜索关键词；(3) 关键词方案可以对接真实的音乐搜索 API，返回有版权、有音频资源的真实歌曲。

### Q: QmlBridge Facade 模式的优缺点？
A: 优点：QML 只需一个 context property 就能访问所有后端能力，信号转发统一管理，便于日志和调试。缺点：单文件代码量大（3600+ 行），修改任何模块都需要重编整个桥接类。如果项目继续扩展，建议按功能域拆分为 AudioBridge、RecommendBridge、AuthBridge 等。

### Q: 三级缓存的设计思路？
A: 参考了 CPU 缓存的层次设计理念。L1 内存缓存提供纳秒级访问（热数据）；L2 Redis 提供跨进程/跨实例共享（如多窗口、多用户）；L3 JSON 文件作为最终兜底保证离线可用。Redis 为可选依赖，连接失败时自动降级到 L1+L3，不影响核心功能。

### Q: 为什么选择 SHA-256 而不是 bcrypt/Argon2 做密码哈希？
A: 这是一个桌面应用而非 Web 服务，密码验证发生在本地而非网络传输。SHA-256 配合盐值已经足够防止彩虹表攻击。bcrypt/Argon2 的计算开销（故意设计为慢）在本地应用中会影响用户体验。如果是 Web 服务端，我会选择 bcrypt。
