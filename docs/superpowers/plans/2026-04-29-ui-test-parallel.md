# MelodyMind v2.0 - UI完善与测试补全 并行开发计划

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** 完成剩余的UI页面实现和核心模块单元测试，使项目达到可交付状态

**Architecture:** 采用双轨并行策略 - Track A完成QML UI页面（Library/Playlist/Lyrics/Settings + 通用组件），Track B编写核心AI模块单元测试（BehaviorAnalyzer/AudioFeatureExtractor/HybridRecommender + 播放增强模块）

**Tech Stack:** QML/Qt Quick 6.x (UI), Catch2 (测试框架), C++17 (后端)

**预计代码量:** ~4,500行（UI: 2,500行 + 测试: 2,000行）

---

## 📋 项目当前状态

### ✅ 已完成的模块
- Phase 1: 数据层架构 (DatabaseManager, 4xRepository, JsonStorage)
- Phase 2-A: 播放增强功能 (Equalizer, PlaylistManager, LrcParser, LyricsDisplayEngine)
- Phase 2-B: QA基础设施 (CI/CD, 静态分析, BenchmarkRunner)
- Phase 3-A: 行为分析引擎 (BehaviorAnalyzer 完整实现)
- Phase 3-B: 音频特征提取 (AudioFeatureExtractor 24维特征)
- Phase 4: 推荐算法系统 (HybridRecommender + 4子算法 + MAB + ProfileManager)
- Phase 5-Part1: UI核心组件 (ThemeManager, AppWindow, HomePage, BottomPlayerBar, NavigationPane)

### 🔶 待完成任务
- **Track A (UI)**: LibraryPage, PlaylistPage, LyricsPage, SettingsPage, 通用组件库
- **Track B (测试)**: Agent #1/#2/#3/#4 的单元测试补全

---

## Track A: QML UI 页面完善 (~2,500行)

### Task A1: LibraryPage.qml - 音乐库页面

**Files:**
- Create: `src/qml/pages/LibraryPage.qml`
- Modify: `src/qml/AppWindow.qml` (添加导航路由)

**需求规格:**
- 实时搜索筛选（歌曲名/艺术家/专辑）
- 列表视图 / 网格视图 切换
- 排序选项：按标题/艺术家/时长/播放次数/添加时间
- 右键菜单：播放/添加到列表/查看详情/删除
- 虚拟滚动支持（>10000首歌曲）
- 批量操作：全选/批量添加/批量删除
- 筛选器栏：全部/最近添加/最常播放/未播放

**UI布局参考网易云音乐:**
```
┌─────────────────────────────────────────────┐
│ 音乐库          [搜索框________________] [⚙] │
├─────────────────────────────────────────────┤
│ [全部] [最近添加] [最常播放] [未播放]         │
│ 排序: [▼ 标题]  视图: [☰列表] [⊞网格]       │
├─────────────────────────────────────────────┤
│ ☐  歌曲名        艺术家   专辑    时长  ▼    │
│ ☐  夜空中最亮的星 逃跑计划 世界  4:04  ⋯     │
│ ☐  平凡之路      朴树     大海   4:58  ⋯     │
│ ☐  晴天         周杰伦   叶惠美 4:29  ⋯     │
│ ...                                      │
└─────────────────────────────────────────────┘
```

**关键实现点:**
```qml
// 使用 ListView + 委托组件实现虚拟滚动
// 搜索使用 Timer.delayedSearch (300ms防抖)
// 视图切换通过 delegate 属性动态切换
// 右键菜单使用 Popup + Menu
```

---

### Task A2: PlaylistPage.qml - 播放列表管理页

**Files:**
- Create: `src/qml/pages/PlaylistPage.qml`
- Create: `src/qml/components/PlaylistCardDelegate.qml` (可选复用)

**需求规格:**
- 左右分栏布局：
  - 左侧：播放列表缩略图列表（显示封面、名称、歌曲数）
  - 右侧：选中列表的歌曲详情
- 拖拽排序（Drag & Drop）
- 智能规则编辑器 Dialog：
  - 条件：genre/bpm/year/sortBy/onlyLiked/excludeRecent
  - 预设模板：RecentPlayed/MostPlayed/DiscoverWeekly/NeverPlayed
- CRUD 操作：新建/重命名/删除/复制列表
- 导入导出：M3U/PLS 格式支持

**UI布局:**
```
┌──────────────────────────────────────────────────┐
│ 播放列表              [+ 新建列表] [导入] [导出]  │
├──────────────────┬───────────────────────────────┤
│ 🎵 我喜欢的音乐   │ 1. 夜空中最亮的星  逃跑计划  │
│    (23首)        │ 2. 平凡之路        朴树       │
│ 🎵 工作专注BGM   │ 3. 晴天           周杰伦      │
│    (45首)        │ 4. 稻香           周杰伦      │
│ 🎵 运动燃曲      │ ...                            │
│    (18首)        │ [智能规则: BPM>120 & Energy>0.7]│
│ 🎵 发现周榜      │                                 │
│    (30首)        │                                 │
├──────────────────┴───────────────────────────────┤
```

**关键实现点:**
```qml
// 左右分栏使用 SplitView
// 拖拽使用 Drag.active + DropArea
// 智能规则使用自定义 Dialog + ComboBox/Slider/CheckBox
// 连接 PlaylistManager 后端 C++ 对象
```

---

### Task A3: LyricsPage.qml - 歌词显示页

**Files:**
- Create: `src/qml/pages/LyricsPage.qml`
- Create: `src/qml/components/KaraokeLyricsDelegate.qml`

**需求规格:**
- 卡拉OK滚动效果（当前行高亮+自动居中）
- 4种显示模式：
  1. 标准模式（嵌入主界面）
  2. 全屏模式（F11触发）
  3. 悬浮模式（桌面置顶窗口）
  4. 双语模式（原文+翻译并排）
- 模糊背景（基于专辑封面）
- 字体大小调节
- 进度同步（50ms定时器 + 二分查找优化）
- 无歌词时显示提示信息

**UI布局:**
```
┌─────────────────────────────────────────────┐
│                    [歌词设置] [全屏] [关闭]   │
│                                             │
│            昨天所有剩下的记忆                │ ← 灰色（已唱过）
│            今天还在眼泪里打转               │
│            我等的世界一直在我的心里          │
│    ────── ★ 我在这里啊 ☆ ──────             │ ← 当前高亮行（放大+变色）
│            就在爱的里面                     │
│            从来就没有离开                   │
│                                             │
│  [背景: 专辑封面模糊]                        │
└─────────────────────────────────────────────┘
```

**关键实现点:**
```qml
// 使用 ListView + currentIndex 实现自动滚动居中
// 高亮行使用 scale + color animation
// 全屏使用 Window.showFullScreen()
// 连接 LyricsDisplayEngine 后端
// 二分查找优化 O(log n) 定位当前歌词行
```

---

### Task A4: SettingsPage.qml - 设置页面

**Files:**
- Create: `src/qml/pages/SettingsPage.qml`
- Create: `src/qml/components/EqualizerVisualizer.qml` (EQ可视化)

**需求规格:**
- 6组折叠设置面板（GroupBox + 可展开/收起）:
  1. **通用设置**: 语言/主题/启动行为/通知
  2. **播放设置**: 输出设备/音质/跨度/淡入淡出
  3. **均衡器EQ**: 10段滑块可视化 + 预设选择
  4. **AI推荐**: 算法权重调节/画像管理/冷启动策略
  5. **数据管理**: 导入/导出/缓存清理/数据库位置
  6. **关于**: 版本信息/开源许可/检查更新
- 即时生效（无需重启）
- EQ可视化：10段实时频谱滑块 + 预设下拉框

**UI布局参考:**
```
┌─────────────────────────────────────────────┐
│ 设置                              [搜索设置] │
├─────────────────────────────────────────────┤
│ ▼ 通用设置                                  │
│    语言: [中文▼]  主题: [跟随系统▼]          │
│    启动时: [○恢复上次状态]                  │
│                                             │
│ ▼ 播放设置                                  │
│    输出: [默认设备▼]  音质: [无损▼]         │
│    跨度: [━━●━━] 10s                        │
│                                             │
│ ▼ 均衡器                                    │
│    预设: [流行▼]                             │
│    32Hz [━━━━●━━━] +2dB                     │
│    64Hz [━━━━━━●━━] 0dB                     │
│    ... (10段滑块)                           │
│                                             │
│ ▶ AI推荐 (点击展开)                          │
│ ▶ 数据管理 (点击展开)                        │
│ ▶ 关于 (点击展开)                            │
└─────────────────────────────────────────────┘
```

**关键实现点:**
```qml
// 使用 ScrollView + ColumnLayout 包裹多个 GroupBox
// 每个 GroupBox 内部使用 Collapsible 容器
// EQ滑块使用自定义 Slider + Label 显示dB值
// 设置项连接 QmlBridge 的 Q_PROPERTY
```

---

### Task A5: 通用组件库

**Files:**
- Create: `src/qml/components/MusicCard.qml` - 音乐卡片组件
- Create: `src/qml/components/SearchBar.qml` - 搜索栏组件
- Create: `src/qml/components/SongListItemDelegate.qml` - 歌曲列表项委托
- Create: `src/qml/components/ContextMenu.qml` - 右键菜单组件
- Create: `src/qml/components/CollapsiblePanel.qml` - 可折叠面板组件

**组件规格:**

#### MusicCard.qml
```qml
// 用途: LibraryPage网格视图、推荐卡片
// 尺寸: 160x160 (可配置)
// 内容: 封面图 + 标题 + 艺术家 + 时长标签
// 交互: Hover放大 + Click播放 + RightClick菜单
```

#### SearchBar.qml
```qml
// 用途: 全局搜索、页面内搜索
// 特性: 300ms防抖搜索、清除按钮、搜索图标
// 信号: searchTextChanged(string query)
```

#### SongListItemDelegate.qml
```qml
// 用途: LibraryPage列表视图、PlaylistPage右侧
// 布局: [☐] [序号] [标题] [艺术家] [专辑] [时长] [操作]
// 交互: 双击播放、右键菜单、拖拽排序
```

#### ContextMenu.qml
```qml
// 用途: 全局右键菜单
// 动态菜单项: 通过 model 属性传入
// 信号: menuActionTriggered(string actionId, var data)
```

#### CollapsiblePanel.qml
```qml
// 用途: SettingsPage折叠面板
// 属性: title, isExpanded, contentHeight
// 动画: 200ms高度过渡动画
```

---

## Track B: 单元测试补全 (~2,000行)

### Task B1: BehaviorAnalyzer 单元测试 (Agent #1)

**Files:**
- Create: `tests/unit/test_behavior_analyzer.cpp`

**测试覆盖范围:**

```cpp
TEST_CASE("BehaviorAnalyzer Event Recording", "[behavior][recording]") {
    // 1.1 正常事件记录
    // 1.2 异常值过滤（播放时长<10秒）
    // 1.3 去重逻辑（短时间内重复PlayStart）
    // 1.4 eventRecorded 信号发射验证
}

TEST_CASE("BehaviorAnalyzer Completion Rate", "[behavior][completion]") {
    // 2.1 完整播放率计算正确性
    // 2.2 除零保护（无播放记录返回0.0）
    // 2.3 时间衰减函数应用
}

TEST_CASE("BehaviorAnalyzer Repeat Count", "[behavior][repeat]") {
    // 3.1 24h窗口内重复检测
    // 3.2 区分循环播放vs随机重复
}

TEST_CASE("BehaviorAnalyzer Skip Penalty", "[behavior][skip]") {
    // 4.1 EarlySkipRate * 2.0 + MidSkipRate * 1.0 公式验证
}

TEST_CASE("BehaviorAnalyzer Temporal Preference", "[behavior][temporal]") {
    // 5.1 getHourlyDistribution 返回24维向量
    // 5.2 getWeeklyDistribution 返回7维向量
}

TEST_CASE("BehaviorAnalyzer Implicit Preferences", "[behavior][implicit]") {
    // 6.1 隐性偏好公式: explicit*0.30 + CR*0.35 + RF*0.25 - SP*0.10
    // 6.2 归一化至0-1范围
    // 6.3 Top 5偏好提取
}

TEST_CASE("BehaviorAnalyzer Cold Start Detection", "[behavior][coldstart]") {
    // 7.1 NewUser (<20首)
    // 7.2 WarmUp (20-100首)
    // 7.3 Mature (≥100首)
}

TEST_CASE("BehaviorAnalyzer Anomaly Detection", "[behavior][anomaly]") {
    // 8.1 批量操作检测 (>50首/hour)
    // 8.2 异常时段检测 (凌晨2-5点)
    // 8.3 速度异常检测 (10秒内切换>5首)
}
```

**预期代码量:** ~400行

---

### Task B2: AudioFeatureExtractor 单元测试 (Agent #2)

**Files:**
- Create: `tests/unit/test_audio_features.cpp`

**测试覆盖范围:**

```cpp
TEST_CASE("AudioFeatures Data Structure", "[features][struct]") {
    // 1.1 默认值初始化（全为0.0f或0）
    // 1.2 toVector() 返回24维向量
    // 1.3 vectorSize() == 24
}

TEST_CASE("AudioFeatureExtractor File Support", "[extractor][format]") {
    // 2.1 isSupportedFormat() 支持mp3/flac/wav/ogg/m4a
    // 2.2 不支持的格式返回false
    // 2.3 文件不存在处理
}

TEST_CASE("AudioFeatureExtractor Extraction", "[extractor][extraction]") {
    // 3.1 extractFromFile() 返回有效AudioFeatures
    // 3.2 BPM范围: 60-200
    // 3.3 Valence范围: [-1, +1]
    // 3.4 所有特征值非NaN
}

TEST_CASE("AudioFeatureExtractor Caching", "[extractor][cache]") {
    // 4.1 首次提取后isCached()返回true
    // 4.2 getCached()返回相同结果
    // 4.3 缓存命中性能 < 10ms
}

TEST_CASE("AudioFeatureExtractor Batch Processing", "[extractor][batch]") {
    // 5.1 extractBatch() 处理空列表
    // 5.2 extractionProgress 信号发射
    // 5.3 batchExtractionComplete 信号发射
}
```

**预期代码量:** ~350行

---

### Task B3: HybridRecommender + MAB 单元测试 (Agent #3)

**Files:**
- Create: `tests/unit/test_recommender.cpp`
- Create: `tests/unit/test_mab.cpp`

**test_recommender.cpp 测试覆盖:**

```cpp
TEST_CASE("CollaborativeFilter Similarity", "[recommender][cf]") {
    // 1.1 余弦相似度计算正确性
    // 1.2 Item-Based协同过滤Top-K推荐
    // 1.3 用户-物品交互矩阵构建
}

TEST_CASE("ContentBasedFilter Similarity", "[recommender][cb]") {
    // 2.1 加权欧氏距离计算
    // 2.2 findSimilarSongs() 相似度阈值过滤
    // 2.3 维度权重配置影响结果
}

TEST_CASE("ContextualRecommender Scenarios", "[recommender][context]") {
    // 3.1 时间上下文权重调整
    // 3.2 2阶马尔可夫链序列概率
    // 3.3 场景上下文参数映射
}

TEST_CASE("SerendipityEngine Surprise Injection", "[recommender][serendipity]") {
    // 4.1 意外性评分函数
    // 4.2 安全约束（质量分>0.5）
    // 4.3 风格多样性保证
}

TEST_CASE("HybridRecommender Fusion", "[recommender][hybrid]") {
    // 5.1 加权融合得分计算
    // 5.2 MMR重排序多样性
    // 5.3 去重逻辑
    // 5.4 推荐理由生成
    // 5.5 getRecommendations() 返回Top-N
}

TEST_CASE("ProfileManager Strategies", "[recommender][profile]") {
    // 6.1 7种推荐策略参数正确性
    // 6.2 画像CRUD操作
    // 6.3 自动触发规则
}
```

**test_mab.cpp 测试覆盖:**

```cpp
TEST_CASE("MultiArmedBandit UCB1 Selection", "[mab][selection]") {
    // 1.1 selectArm() 返回最高UCB分数的手臂
    // 1.2 探索-利用平衡
}

TEST_CASE("MultiArmedBandit Reward Update", "[mab][update]") {
    // 2.1 updateReward() 正确更新avgReward和playCount
    // 2.2 UCB分数重新计算
}

TEST_CASE("MultiArmedBandit Weight Normalization", "[mab][weights]") {
    // 3.1 getCurrentWeights() 归一化和为1.0
    // 3.2 权重在合理范围内 [0, 1]
    // 3.3 收敛趋势验证（模拟500次交互）
}
```

**预期代码量:** ~700行 (recommender: 500 + mab: 200)

---

### Task B4: Playlist/Lyrics/Equalizer 单元测试 (Agent #4)

**Files:**
- Create: `tests/unit/test_playlist_manager.cpp`
- Create: `tests/unit/test_lyrics_parser.cpp`
- Create: `tests/unit/test_equalizer.cpp`

**test_playlist_manager.cpp:**

```cpp
TEST_CASE("PlaylistManager CRUD", "[playlist][crud]") {
    // 1.1 createPlaylist() 创建新列表
    // 1.2 deletePlaylist() 删除列表
    // 1.3 addItem()/removeItem()/moveItem()
    // 1.4 clear() 清空列表
}

TEST_CASE("PlaylistManager Smart Rules", "[playlist][rules]") {
    // 2.1 genre过滤器
    // 2.2 bpm范围过滤器
    // 2.3 year范围过滤器
    // 2.4 onlyLiked/excludeRecent
}

TEST_CASE("PlaylistManager ImportExport", "[playlist][io]") {
    // 3.1 M3U导入导出兼容性
    // 3.2 PLS导入导出兼容性
}
```

**test_lyrics_parser.cpp:**

```cpp
TEST_CASE("LrcParser Standard Format", "[lyrics][standard]") {
    // 1.1 基本时间戳解析 [00:12.34]
    // 1.2 多行歌词解析
    // 1.3 元数据提取 ti/ar/al/by/offset
}

TEST_CASE("LrcParser Encoding Detection", "[lyrics][encoding]") {
    // 2.1 UTF-8编码识别
    // 2.2 GBK编码识别
    // 2.3 Latin-1回退
}

TEST_CASE("LyricsDisplayEngine Sync", "[lyrics][sync]") {
    // 3.1 二分查找定位当前行
    // 3.2 时间戳误差 < 100ms
    // 3.3 无歌词时优雅降级
}
```

**test_equalizer.cpp:**

```cpp
TEST_CASE("Equalizer Band Configuration", "[eq][bands]") {
    // 1.1 10段频率正确: 32/64/125/250/500/1k/2k/4k/8k/16kHz
    // 1.2 增益范围 ±12dB
}

TEST_CASE("Equalizer Presets", "[eq][presets]") {
    // 2.1 Flat预设全零
    // 2.2 Classical/Rock/Jazz/Electronic等预设区分
}

TEST_CASE("Equalizer DSP Performance", "[eq][performance]") {
    // 3.1 处理延迟 < 5ms (2048 samples)
    // 3.2 数值稳定性（无NaN/Inf输出）
}
```

**预期代码量:** ~550行 (playlist: 200 + lyrics: 200 + equalizer: 150)

---

## 📊 任务依赖关系图

```
Task A5 (通用组件库)
    ↓ 被以下任务引用
    ├→ Task A1 (LibraryPage 使用 MusicCard/SearchBar/SongListItem)
    ├→ Task A2 (PlaylistPage 使用 PlaylistCardDelegate/ContextMenu)
    ├→ Task A3 (LyricsPage 使用 KaraokeLyricsDelegate)
    └→ Task A4 (SettingsPage 使用 CollapsiblePanel/EqualizerVisualizer)

Task B1-B4 (所有测试) → 无相互依赖，完全独立可并行
```

**建议执行顺序:**
1. **先执行 Task A5** (通用组件库) - 其他UI任务的基础
2. **同时启动 Task B1-B4** (测试) - 完全独立，可最大并行
3. **然后执行 Task A1-A4** (UI页面) - 依赖A5完成后开始
4. **最后集成验证** - 编译运行确保无错误

---

## ✅ 验收标准

### Track A UI验收标准
- [ ] 4个核心页面（Library/Playlist/Lyrics/Settings）功能完备
- [ ] 所有页面符合设计稿（三栏布局 + NetEase尺寸规范）
- [ ] Light/Dark主题无缝切换（所有新页面）
- [ ] 虚拟滚动流畅（>10000首歌曲无卡顿）
- [ ] 拖拽排序响应灵敏（<100ms延迟）
- [ ] 歌词同步误差 < 100ms
- [ ] EQ滑块实时响应（无延迟感）
- [ ] QML binding warning = 0

### Track B 测试验收标准
- [ ] 所有新增测试文件编译通过
- [ ] 测试用例总数 > 80个
- [ ] 核心模块代码覆盖率 > 80%
- [ ] 关键路径覆盖率 > 95%
- [ ] 无内存泄漏（Valgrind clean）
- [ ] CI pipeline 绿色通过率 100%

---

## 🎯 执行方式选择

**计划已完成！现在有两种执行方式：**

**方式1: Subagent-Driven Development (推荐)** 
- 为每个Task分配独立的子代理执行
- 每个Task完成后进行审查
- 快速迭代，适合大规模并行开发

**方式2: Inline Execution (当前会话执行)**
- 在当前会话中按顺序执行每个Task
- 使用checkpoint机制定期审查
- 适合需要紧密控制的场景

**请选择您偏好的执行方式，我将立即开始实施！**
