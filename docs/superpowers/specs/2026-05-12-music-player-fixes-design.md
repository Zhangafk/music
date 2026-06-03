# MelodyMind 音乐播放器修复与增强设计文档

**日期**: 2026-05-12  
**版本**: v2.0  

---

## 一、问题概述

| # | 问题 | 根因 | 严重性 |
|---|------|------|--------|
| 1 | 推荐音乐无法播放 | OnlineMusicService 未配置默认 API 地址 + 推荐数据无 filePath | 🔴 高 |
| 2 | AI 功能无效 | DeepSeek 超时（m_baseUrl 为空）+ AI 推荐为用户手动选择而非自动 | 🔴 高 |
| 3 | 歌词显示失败 | 全屏歌词层依赖的数据源未接入在线 API | 🟡 中 |

---

## 二、修复方案

### 2.1 在线音乐播放（问题1）

**目标**: 替换失效的网易云API，使用公共代理实现开箱即用的在线搜索/播放/歌词。

**技术方案**:
- **API 源**: `https://api.music.libre.vip`（公共网易云音乐代理）
- **修改文件**: `src/core/OnlineMusicService.cpp` + `.h`
- **修改内容**:
  1. 构造函数设置默认 `m_apiServer = "https://api.music.libre.vip"`
  2. 新增 `searchAndGetUrl()` 方法：搜索 → 获取歌曲URL → 发信号
  3. 新增 `getLyric(songId)` 方法：获取在线歌词
  4. 新增信号：`songUrlReady(url, songId, title, artist, duration, albumArt, lyricId)`

**数据流**:
```
用户点击推荐
  → HomePage.qml 调用 searchOnlineMusic(title)
  → OnlineMusicService.searchWithDetails(keyword)
  → GET /cloudsearch?keywords=xxx
  → 解析搜索结果 → 对第一个结果调 GET /song/url?id=xxx
  → 解析歌曲URL → emit songUrlReady(url, ...)
  → QML 收到信号 → qmlBridge.loadUrl(url) 播放
```

### 2.2 AI 个性化推荐（问题2）

**目标**: 实现基于用户行为的自动个性化推荐，替换手动情绪/场景选择模式。

**架构**:

```
┌─────────────────────────┐
│   BehaviorTracker (新)   │  记录: 播放次数/timestamp/跳过/收藏/完成率/时段
│   src/core/ai/           │
└───────────┬─────────────┘
            │
┌───────────▼─────────────┐
│   BehaviorAnalyzer (新)  │  聚合: Top5歌手/风格/时段偏好/最近最爱/跳过模式
│   src/core/ai/           │  → 生成分析总结文本
└───────────┬─────────────┘
            │
┌───────────▼─────────────┐
│   DeepSeekService       │  输入: 分析总结 + 行为数据 → 输出: 推荐理由+搜索词
│   (已有,修复超时)        │
└───────────┬─────────────┘
            │
┌───────────▼─────────────┐
│   OnlineMusicService    │  用推荐词搜索 → 返回歌曲列表
│   (已修复)              │
└───────────┬─────────────┘
            │
┌───────────▼─────────────┐
│   HomePage / AI页面     │  渲染推荐列表 → 点击播放
└─────────────────────────┘
```

**修改文件**:
- **新增**: `src/core/ai/BehaviorTracker.h/.cpp` — 行为数据收集
- **新增**: `src/core/ai/BehaviorAnalyzer.h/.cpp` — 行为分析引擎
- **修改**: `src/bridge/QmlBridge_Full.cpp/.h` — 集成行为追踪调用
- **修改**: `build-v2/bin/qml/MelodyMind/pages/AIAssistantPage.qml` — "发现"标签

**行为数据存储** (QSettings):
```
behavior/play_<songId>     = count|lastTime|totalDuration|skipCount|favorite
behavior/history           = [id1,id2,...] (最近100首)
behavior/session_start     = timestamp
behavior/current_session   = count|morning|afternoon|evening|night
```

### 2.3 歌词显示（问题3）

**目标**: 在线播放时从 API 获取歌词，本地播放时使用 LRC 解析。

**修改文件**:
- `src/core/OnlineMusicService.cpp` — 新增 `getLyric()` 方法
- `src/bridge/QmlBridge_Full.cpp` — 新增 `onLyricFetched()` 处理
- `build-v2/bin/qml/MelodyMind/AppWindow.qml` — 已添加全屏歌词层，确认绑定正确

### 2.4 AI 助手页面改版

**目标**: AI 助手新增"发现"标签，展示基于行为的个性化推荐面板。

**页面结构**:
```
┌─────────────────────────────────┐
│ 🤖 AI 音乐助手                   │
├─────────────────────────────────┤
│ [对话]  [🎵 发现]  [📊 画像]     │  ← 标签栏
├─────────────────────────────────┤
│                                 │
│  📊 你的音乐画像                 │
│  ┌─────────────────────────┐   │
│  │ 最爱歌手: xxx, yyy       │   │
│  │ 常听风格: 流行, 摇滚      │   │
│  │ 活跃时段: 晚间 🌙         │   │
│  │ 本周播放: 128 首          │   │
│  └─────────────────────────┘   │
│                                 │
│  🎵 AI 为你推荐                 │
│  ┌──┬──┬──┐                   │
│  │歌1│歌2│歌3│  ← 推荐卡片    │
│  └──┴──┴──┘                   │
│                                 │
│  💬 与 DeepSeek 对话            │
│  ┌─────────────────────────┐   │
│  │ 对话区域...              │   │
│  └─────────────────────────┘   │
│  [输入框________________] [发送]│
└─────────────────────────────────┘
```

---

## 三、文件修改清单

### 新增文件
| 文件 | 用途 |
|------|------|
| `src/core/ai/BehaviorTracker.h` | 行为追踪器头文件 |
| `src/core/ai/BehaviorTracker.cpp` | 行为追踪器实现 |
| `src/core/ai/BehaviorAnalyzer.h` | 行为分析器头文件 |
| `src/core/ai/BehaviorAnalyzer.cpp` | 行为分析器实现 |

### 修改文件
| 文件 | 修改内容 |
|------|---------|
| `src/core/OnlineMusicService.h` | 新增 `getLyric()`, `searchAndGetUrl()`, 信号 |
| `src/core/OnlineMusicService.cpp` | 设置默认 API URL, 实现新方法 |
| `src/core/ai/DeepSeekService.cpp` | 修复 `m_baseUrl` 默认值 |
| `src/bridge/QmlBridge_Full.h` | 新增行为追踪、分析相关属性和方法 |
| `src/bridge/QmlBridge_Full.cpp` | 集成 BehaviorTracker/Analyzer, 在线歌词处理 |
| `build-v2/bin/qml/MelodyMind/pages/HomePage.qml` | 推荐点击调用在线搜索 |
| `build-v2/bin/qml/MelodyMind/pages/AIAssistantPage.qml` | 新增"发现"标签, 个性化推荐面板, DeepSeek 对话 |
| `build-v2/bin/qml/MelodyMind/AppWindow.qml` | 已修复歌词浮层 |
| `src/qml/...` | 同步 QML 到源码目录 |
| `build-v2/MelodyMind_v2_qt5.pro` | 添加新源文件 |

---

## 四、测试验证点

- [ ] 启动程序 → 查看日志确认在线 API 已配置
- [ ] 搜索歌曲 → 确认能返回搜索结果
- [ ] 点击推荐 → 确认在线搜索 → 获取 URL → 播放
- [ ] 全屏歌词 → 确认在线歌词加载显示
- [ ] 播放几首歌 → 确认行为数据记录
- [ ] 点击"发现"标签 → 确认显示用户画像 + AI 推荐
- [ ] AI 对话 → 确认 DeepSeek 正常响应
- [ ] 编译通过 → 确认无报错

---

## 五、风险与降级

| 风险 | 降级策略 |
|------|---------|
| `api.music.libre.vip` 不可用 | 显示错误提示，保留本地播放功能 |
| DeepSeek API 不可用 | 降级到本地关键词匹配推荐 |
| 行为数据为空 | 显示引导提示"多听几首歌，AI 会更了解你" |
| 歌词 API 无数据 | 显示"暂无歌词" + 提示 |