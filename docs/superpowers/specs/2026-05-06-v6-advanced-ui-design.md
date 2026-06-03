# MelodyMind v6.0 高级交互功能设计方案

**日期:** 2026-05-06  
**版本:** v6.0 Design Spec  
**状态:** 待实施  

---

## 一、项目概述

### 1.1 目标
在v5.0基础上增加高级交互功能，提升用户体验至专业级音乐播放器水准：
- 集成已有的均衡器后端到UI
- 实现沉浸式全屏歌词体验
- 提供可视化播放队列管理
- 增强搜索、批量操作和用户反馈系统

### 1.2 技术栈
- **前端:** QML/Qt Quick 2.12 + 自定义组件
- **后端:** C++17 / Qt 5.12 (复用现有Equalizer类)
- **动画:** QML NumberAnimation + PropertyAnimation
- **布局:** 动态Loader + StackView + Popup

---

## 二、架构设计

### 2.1 整体架构图

```
┌─────────────────────────────────────────────────────┐
│                   AppWindow (QML)                    │
├──────────┬──────────┬───────────┬───────────────────┤
│ 主内容区  │ 底部播放栏 │ 浮层面板   │ 全屏覆盖层        │
│ (6页面)   │ (+队列按钮)│(均衡器/队列)│ (全屏歌词)       │
├──────────┴──────────┴───────────┴───────────────────┤
│              QmlBridge (C++桥接层)                    │
├──────────┬──────────┬───────────┬───────────────────┤
│ Equalizer│ Playlist │ SearchMgr │ ToastManager      │
│ (已有)   │ Manager  │ (新建)    │ (新建)            │
└──────────┴──────────┴───────────┴───────────────────┘
```

### 2.2 新增文件结构

```
src/
├── qml/
│   └── AppWindow.qml              # [修改] 添加新面板和层
├── ui/
│   └── components/
│       ├── EqualizerPanel.qml     # [新建] 均衡器UI组件
│       ├── FullscreenLyrics.qml   # [新建] 全屏歌词组件
│       ├── QueuePanel.qml         # [新建] 播放队列面板
│       └── Toast.qml              # [新建] Toast提示组件
├── bridge/
│   ├── QmlBridge_Full.h           # [修改] 新增属性/方法
│   └── QmlBridge_Full.cpp         # [修改] 集成新模块
└── core/
    ├── SearchManager.h             # [新建] 智能搜索管理器
    └── SearchManager.cpp           # [新建] 搜索逻辑实现
```

---

## 三、核心模块详细设计

### 3.1 模块1: 音频均衡器UI面板 (EqualizerPanel)

#### 3.1.1 设计目标
将已有的 `Equalizer` C++类（10频段+9预设）集成到设置页面，提供直观的音效调节界面。

#### 3.1.2 UI布局方案

```
┌─────────────────────────────────────────────────────┐
│ 🎚️ 音频均衡器                              [开关]    │
├─────────────────────────────────────────────────────┤
│                                                     │
│  预设: [Flat ▼]  [重置]                               │
│                                                     │
│  +12dB ┤                                            │
│        │              ╭──╮                         │
│        │             ╱    ╲                        │
│   0dB ┼────────────╱──────╲─────────────────────   │
│        │           ╱        ╲                     │
│        │          ╰──────────╯                     │
│  -12dB ┤                                            │
│                                                     │
│  32   64  125  250  500  1K  2K  4K  8K  16K       │
│  [══][══][══][══][══][══][══][══][══][══][══]      │
│                                                     │
│  低音 ◄────────────────────────────► 高音           │
│                                                     │
└─────────────────────────────────────────────────────┘
```

#### 3.1.3 核心功能

**频段滑块（10个）：**
- 使用 `Slider` 组件，范围 -12dB ~ +12dB
- 实时显示当前增益值
- 支持拖拽调节和双击复位

**预设选择（ComboBox）：**
- Flat, Classical, Pop, Rock, Jazz, Electronic
- Vocal, BassBoost, TrebleBoost, Live
- 切换预设时平滑过渡动画

**开关控制：**
- 启用/禁用均衡器（全局开关）
- 禁用时旁路处理，零延迟

#### 3.1.4 技术实现

```qml
// EqualizerPanel.qml (核心结构)
Rectangle {
    id: equalizerPanel
    property bool isEnabled: qmlBridge.equalizerEnabled
    property var currentPreset: "Flat"
    
    // 预设选择行
    RowLayout {
        Text { text: "预设:" }
        ComboBox {
            model: ["Flat", "Classical", "Pop", "Rock", "Jazz", 
                    "Electronic", "Vocal", "BassBoost", "TrebleBoost", "Live"]
            onActivated: qmlBridge.applyEqualizerPreset(currentText)
        }
        
        Button { text: "重置"; onClicked: qmlBridge.resetEqualizer() }
        
        Switch {
            checked: isEnabled
            onCheckedChanged: qmlBridge.setEqualizerEnabled(checked)
        }
    }
    
    // 10个频段滑块
    GridLayout {
        columns: 10
        
        Repeater {
            model: 10
            ColumnLayout {
                Slider {
                    id: bandSlider
                    from: -12; to: 12; value: 0
                    orientation: Qt.Vertical
                    onValueChanged: qmlBridge.setEqualizerBandGain(index, value)
                }
                Text { 
                    text: [32, 64, 125, 250, 500, 1000, 2000, 4000, 8000, 16000][index] + "Hz"
                    font.pixelSize: 10
                }
                Text {
                    text: Math.round(bandSlider.value) + "dB"
                    font.pixelSize: 9
                }
            }
        }
    }
}
```

#### 3.1.5 QmlBridge集成

**新增属性：**
```cpp
Q_PROPERTY(bool equalizerEnabled READ equalizerEnabled WRITE setEqualizerEnabled NOTIFY equalizerChanged)
Q_PROPERTY(QString currentPreset READ currentPreset NOTIFY presetChanged)
Q_PROPERTY(QVariantList equalizerBands READ equalizerBands NOTIFY bandsChanged)
```

**新增方法：**
```cpp
void setEqualizerEnabled(bool enabled);
void applyEqualizerPreset(const QString &presetName);
void resetEqualizer();
void setEqualizerBandGain(int bandIndex, float gainDB);
float getEqualizerBandGain(int bandIndex) const;
```

---

### 3.2 模块2: 全屏歌词模式 (FullscreenLyrics)

#### 3.2.1 设计目标
按F键触发全屏沉浸式歌词显示，支持背景模糊、字体大小调节、滚动模式切换。

#### 3.2.2 UI布局方案

```
┌──────────────────────────────────────────────────────┐
│                                                      │
│                      (模糊背景/专辑封面)               │
│                                                      │
│            我一直在黑暗中徘徊                          │
│         🎵 也许你能给我指路                           │  ← 当前行（高亮）
│            寻找那一丝光芒                             │
│                                                      │
│            I've been wandering in the dark           │
│         Maybe you can show me the way                │
│            Looking for that glimmer of light         │
│                                                      │
│                                                      │
│  ┌────────────────────────────────────────────┐      │
│  │ Blinding Lights - The Weeknd    02:34/04:12 │      │
│  └────────────────────────────────────────────┘      │
│                                                      │
│  [A-] [字体+] [单行/双行] [背景] [ESC退出]            │
│                                                      │
└──────────────────────────────────────────────────────┘
```

#### 3.2.3 核心功能

**视觉效果：**
- 背景模糊（GaussianBlur）或专辑封面暗化
- 当前歌词行放大+发光效果（Scale + Glow）
- 过渡动画（上下行淡入淡出）
- 支持纯色/渐变/图片三种背景模式

**交互控制：**
- ESC / F 键退出全屏
- +/- 调节字体大小
- A/- 切换单行/双行显示模式
- B 切换背景模式
- 鼠标移动显示控制栏，隐藏后自动淡出

**滚动模式：**
- 模式1：逐行滚动（经典卡拉OK）
- 模式2：平滑滚动（跟随进度）
- 模式3：手动翻页（适合学习）

#### 3.2.4 技术实现

```qml
// FullscreenLyrics.qml (核心结构)
Item {
    id: fullscreenLyrics
    visible: false
    anchors.fill: parent
    z: 999  // 最顶层
    
    // 背景层
    Rectangle {
        id: bgLayer
        anchors.fill: parent
        color: "#000000"
        
        // 模糊效果或封面图片
        Image {
            id: coverArt
            source: qmlBridge.currentAlbumCover || ""
            anchors.fill: parent
            fillMode: Image.PreserveAspectCrop
            opacity: 0.3
            
            // 高斯模糊
            layer.enabled: true
            layer.effect: GaussianBlur { radius: 32 }
        }
    }
    
    // 歌词显示区域
    Column {
        anchors.centerIn: parent
        spacing: 20
        
        // 前一行（半透明）
        Text {
            text: qmlBridge.previousLyricLine || ""
            font.pixelSize: fontSize * 0.8
            color: "#ffffff66"
            opacity: 0.6
        }
        
        // 当前行（高亮放大）
        Text {
            text: qmlBridge.currentLyricLine || ""
            font.pixelSize: fontSize
            font.weight: Font.Bold
            color: "#ffffff"
            
            // 发光效果
            layer.enabled: true
            layer.effect: Glow {
                radius: 16
                samples: 32
                color: themeManager.accent
            }
            
            Behavior on font.pixelSize {
                NumberAnimation { duration: 300; easing.type: Easing.OutCubic }
            }
        }
        
        // 后一行（半透明）
        Text {
            text: qmlBridge.nextLyricLine || ""
            font.pixelSize: fontSize * 0.8
            color: "#ffffff66"
            opacity: 0.6
        }
    }
    
    // 控制栏（鼠标移动时显示）
    Rectangle {
        id: controlBar
        anchors.bottom: parent.bottom
        width: parent.width
        height: 80
        color: "#ffffff11"
        visible: mouseArea.containsMouse || !autoHideTimer.running
        
        RowLayout {
            anchors.centerIn: parent
            spacing: 20
            
            Button { text: "A-"; onClicked: fontSize = Math.max(24, fontSize - 4) }
            Button { text: "字体+"; onClicked: fontSize = Math.min(72, fontSize + 4) }
            Button { text: toggleModeText; onClicked: toggleDisplayMode() }
            Button { text: "背景"; onClicked: toggleBackground() }
            Text { text: "ESC 退出" ; color: "#ffffff88" }
        }
    }
    
    property int fontSize: 48
    
    MouseArea {
        id: mouseArea
        anchors.fill: parent
        hoverEnabled: true
        onExited: autoHideTimer.restart()
    }
    
    Timer {
        id: autoHideTimer
        interval: 3000
        onTriggered: controlBar.visible = false
    }
}
```

#### 3.2.5 QmlBridge扩展

**新增属性：**
```cpp
Q_PROPERTY(bool isFullscreenLyrics READ isFullscreenLyrics WRITE setFullscreenLyrics NOTIFY fullscreenLyricsChanged)
Q_PROPERTY(QString previousLyricLine READ previousLyricLine NOTIFY lyricChanged)
Q_PROPERTY(QString nextLyricLine READ nextLyricLine NOTIFY lyricChanged)
Q_PROPERTY(QString currentAlbumCover READ currentAlbumCover NOTIFY songChanged)
```

**新增方法：**
```cpp
void setFullscreenLyrics(bool visible);
QStringList getVisibleLyricsLines(int before = 2, int after = 2);
QString getCurrentAlbumCover() const;
```

---

### 3.3 模块3: 可视化播放队列 (QueuePanel)

#### 3.3.1 设计目标
在底部播放栏提供可展开的播放队列面板，显示待播列表，支持拖拽调整顺序、删除歌曲等操作。

#### 3.3.2 UI布局方案

```
底部播放栏（折叠状态）:
┌─────────────────────────────────────────────────────┐
│ [封面] 歌曲名 - 艺术家          [▶️][🔀][⏮][⏭] 🔊70% │
│ 🎵 当前歌词...                  [===●====-----] 02:34 │
└─────────────────────────────────────────────────────┘
                                              [📋队列▴]

点击[📋队列]按钮展开:
┌─────────────────────────────────────────────────────┐
│                    播放队列 (12首)          [✕关闭]    │
├─────────────────────────────────────────────────────┤
│ #  | 歌曲名              | 艺术家      | 时长 | 操作  │
│━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━│
│ ▶ | Blinding Lights     | The Weeknd | 3:20 | ✕ 🗑️ │
│ 2 | Shape of You         | Ed Sheeran | 3:53 | ↑ ↓ ✕│
│ 3 | Dance Monkey         | Tones & I  | 2:57 | ↑ ↓ ✕│
│ 4 | Someone You Loved    | Lewis Cap. | 3:02 | ↑ ↓ ✕│
│ ...                                                 │
│                                                     │
│ [清空队列] [保存为播放列表] [随机打乱]               │
└─────────────────────────────────────────────────────┘
```

#### 3.3.3 核心功能

**队列显示：**
- 显示当前播放位置（高亮+播放图标）
- 歌曲信息：标题、艺术家、时长
- 总数统计："播放队列 (N首)"

**拖拽排序：**
- MouseArea + drag 机制
- 拖拽时显示插入位置指示线
- 释放后自动更新播放列表顺序
- 平滑过渡动画

**快捷操作：**
- 单击：立即播放该歌曲
- 双击：从该歌曲开始播放
- ✕ 按钮：移除出队列
- 🗑️ 按钮：彻底删除（带确认）
- ↑↓ 按钮：上移/下移一位

**批量操作：**
- 多选（Ctrl+Click / Shift+Click）
- 批量删除
- 批量添加到收藏
- 批量导出为播放列表文件

**队列管理：**
- 清空队列（确认对话框）
- 保存为命名播放列表
- 随机打乱顺序（Fisher-Yates算法）

#### 3.3.4 技术实现

```qml
// QueuePanel.qml (核心结构)
Popup {
    id: queuePanel
    modal: false
    y: parent.height - 150  // 从底部向上展开
    width: parent.width * 0.8
    height: 400
    clip: true
    
    enter: Transition { NumberAnimation { property: "y"; to: parent.height - 550; duration: 300 } }
    exit: Transition { NumberAnimation { property: "y"; to: parent.height - 150; duration: 200 } }
    
    header: RowLayout {
        Text { text: "播放队列 (" + queueModel.count + "首)"; font.bold: true }
        Item { Layout.fillWidth: true }
        Button { text: "✕ 关闭"; onClicked: queuePanel.close() }
    }
    
    contentItem: ListView {
        id: queueListView
        model: queueModel
        delegate: queueDelegate
        spacing: 2
        
        // 拖拽支持
        DropArea {
            keys: ["queue-item"]
            onEntered: if (drag.source !== queueItem) insertIndicator.y = drag.y
            onDropped: queueModel.move(drag.source.DelegateModel.index, index, 1)
        }
    }
    
    footer: RowLayout {
        Button { text: "清空队列"; onClicked: clearQueueDialog.open() }
        Button { text: "保存为列表"; onClicked: savePlaylistDialog.open() }
        Button { text: "随机打乱"; onClicked: qmlBridge.shuffleQueue() }
    }
    
    component queueDelegate: Rectangle {
        id: queueItem
        height: 50
        color: model.isPlaying ? themeManager.accent + "22" : "transparent"
        
        property int dragStartIndex: index
        
        MouseArea {
            id: dragMouse
            anchors.fill: parent
            drag.target: queueItem
            drag.axis: Drag.YAxis
            
            onPressed: {
                queueItem.Drag.keys = ["queue-item"]
                queueItem.Drag.active = true
                queueItem.z = 100
            }
            
            onReleased: {
                queueItem.Drag.active = false
                queueItem.z = 1
            }
            
            onClicked: qmlBridge.playQueueItem(index)
            onDoubleClicked: qmlBridge.playFromQueueIndex(index)
        }
        
        RowLayout {
            anchors.fill: parent
            anchors.margins: 8
            
            Text { text: index + 1; font.bold: model.isPlaying }
            Text { text: model.title; Layout.fillWidth: true; elide: Text.ElideRight }
            Text { text: model.artist; Layout.preferredWidth: 120; elide: Text.ElideRight }
            Text { text: formatDuration(model.duration); Layout.preferredWidth: 50 }
            
            Button { text: "↑"; onClicked: qmlBridge.moveQueueItem(index, index - 1) }
            Button { text: "↓"; onClicked: qmlBridge.moveQueueItem(index, index + 1) }
            Button { text: "✕"; onClicked: qmlBridge.removeFromQueue(index) }
        }
    }
}
```

#### 3.3.5 QmlBridge扩展

**新增属性：**
```cpp
Q_PROPERTY(QVariantList playQueue READ playQueue NOTIFY queueChanged)
Q_PROPERTY(int queuePosition READ queuePosition NOTIFY queuePositionChanged)
Q_PROPERTY(bool isQueueVisible READ isQueueVisible WRITE setQueueVisible NOTIFY queueVisibleChanged)
```

**新增方法：**
```cpp
// 队列操作
void addToQueue(const QString &title, const QString &artist, int duration, const QString &filePath);
void removeFromQueue(int index);
void clearQueue();
void moveQueueItem(int fromIndex, int toIndex);
int shuffleQueue();

// 播放控制
void playQueueItem(int index);
void playFromQueueIndex(int index);

// 导入导出
bool saveQueueAsPlaylist(const QString &playlistName);
bool loadPlaylistToQueue(const QString &playlistPath);
```

---

### 3.4 模块4: 批量操作功能 (BatchOperations)

#### 3.4.1 设计目标
在收藏列表和历史记录中添加多选能力，支持批量删除、批量添加到播放列表等操作。

#### 3.4.2 UI设计

**多选模式激活：**
- 长按条目进入多选模式
- 或通过顶部工具栏的"多选"按钮激活
- 选中的条目显示勾选框和高亮背景

**工具栏变化：**
```
正常模式: [搜索框...] [+ 添加收藏]
多选模式: [已选 3 项] [全部选中] [播放所选] [添加到收藏] [删除所选] [取消]
```

**批量操作选项：**
- 播放所选：将选中项加入播放队列并开始播放
- 添加到收藏：批量添加到收藏列表
- 删除所选：批量删除（带确认对话框）
- 导出到文件：导出为M3U/PLS播放列表文件
- 分享：复制信息到剪贴板（未来可扩展）

#### 3.4.3 技术实现要点

使用 `ListModel` 的 `checked` 属性 + `SelectionModel`：

```qml
ListView {
    model: favoritesModel
    delegate: Item {
        CheckBox {
            id: checkBox
            visible: batchMode
            checked: model.checked || false
            onCheckedChanged: model.checked = checked
        }
        
        MouseArea {
            anchors.fill: parent
            onClicked: {
                if (batchMode) {
                    checkBox.toggle()
                } else {
                    // 正常单击逻辑
                }
            }
            onPressAndHold: {
                batchMode = true
                checkBox.checked = true
            }
        }
    }
}
```

---

### 3.5 模块5: 智能搜索增强 (SearchManager)

#### 3.5.1 设计目标
增强现有搜索功能，提供实时搜索建议、搜索历史记录、多字段匹配等智能特性。

#### 3.5.2 功能清单

**实时搜索：**
- 输入即搜索（防抖300ms）
- 高亮匹配文本
- 结果计数实时更新

**搜索建议：**
- 下拉列表显示热门搜索词
- 自动补全（基于历史记录）
- 拼音首字母支持（可选）

**搜索历史：**
- 记录最近20次搜索
- 点击历史快速重新搜索
- 清除历史按钮

**多字段匹配：**
- 同时搜索：标题、艺术家、专辑、文件名
- 字段权重：标题 > 艺术家 > 其他
- 结果排序：相关度优先

**搜索范围：**
- 当前页面内搜索（默认）
- 全局搜索（跨所有数据源）
- 文件系统搜索（本地磁盘）

#### 3.5.3 UI布局

```
搜索框（聚焦状态）:
┌─────────────────────────────────────────────────────┐
│ 🔍 搜索歌曲名或艺术家...                    [×清除]  │
├─────────────────────────────────────────────────────┤
│ 🔥 热门搜索:  Blinding Lights  周杰伦  摇滚       │
│ 📜 历史:    [流行音乐] [古典] [最近播放]             │
├─────────────────────────────────────────────────────┤
│ 搜索结果 (23首)                                     │
│ ┌─────────────────────────────────────────────┐    │
│ │ <mark>Blinding</mark> Lights - The Weeknd   │    │
│ │ Blinding <mark>Lights</mark> (Remix)        │    │
│ │ The Weeknd - <mark>Blinding Lights</mark>    │    │
│ └─────────────────────────────────────────────┘    │
└─────────────────────────────────────────────────────┘
```

---

### 3.6 模块6: 操作反馈优化 (Toast & Feedback)

#### 3.6.1 设计目标
统一用户操作反馈机制，提供清晰的视觉提示，提升交互体验。

#### 3.6.2 Toast提示系统

**类型分类：**
- ✅ 成功提示（绿色）：操作成功完成
- ⚠️ 警告提示（橙色）：需要确认的操作
- ❌ 错误提示（红色）：操作失败
- ℹ️ 信息提示（蓝色）：一般性提示

**显示规则：**
- 默认显示时间：2秒（成功）、3秒（警告/错误）、1.5秒（信息）
- 同一时间只显示一个Toast
- 新Toast出现时替换旧的
- 支持堆叠（可选配置）

**UI样式：**
```
┌─────────────────────────────────────┐
│  ✓ 已添加到收藏                    │  ← 成功（绿色图标+文字）
└─────────────────────────────────────┘

┌─────────────────────────────────────┐
│  ✕ 无法播放：文件格式不支持          │  ← 错误（红色图标+文字）
└─────────────────────────────────────┘

┌─────────────────────────────────────┐
│  ⓘ 已清空全部历史记录（3项）        │  ← 信息（蓝色图标+文字）
└─────────────────────────────────────┘
```

#### 3.6.3 加载状态指示器

**场景：**
- 音乐库扫描中
- 数据加载中
- 网络请求中（未来）

**UI形式：**
- 圆形进度指示器（Spinner）
- 进度条（有明确进度时）
- 骨架屏（Skeleton）加载占位符

**位置：**
- 页面中央覆盖层
- 按钮内嵌（小尺寸）
- 列表底部（加载更多）

#### 3.6.4 技术实现

```qml
// Toast.qml (通用组件)
Rectangle {
    id: toast
    width: 320
    height: 50
    radius: 8
    color: bgColor  // 根据类型动态计算
    opacity: 0
    visible: opacity > 0
    
    property string message: ""
    property string type: "success"  // success/warning/error/info
    property int duration: 2500
    
    readonly property color bgColor: type === "success" ? "#4caf50" :
                                           type === "warning" ? "#ff9800" :
                                           type === "error" ? "#f44336" : "#2196f3"
    
    RowLayout {
        anchors.centerIn: parent
        spacing: 12
        
        Text {
            text: type === "success" ? "✓" : 
                  type === "warning" ? "⚠" : 
                  type === "error" ? "✕" : "ℹ"
            font.pixelSize: 20
            color: "white"
        }
        
        Text {
            text: toast.message
            font.pixelSize: 14
            color: "white"
            elide: Text.ElideRight
            Layout.fillWidth: true
        }
    }
    
    // 显示动画
    SequentialAnimation on opacity {
        running: toast.visible
        NumberAnimation { to: 1; duration: 300; easing.type: Easing.OutCubic }
        PauseAnimation { duration: toast.duration - 600 }
        NumberAnimation { to: 0; duration: 300; easing.type: Easing.InCubic }
    }
}

// 在AppWindow中使用
Toast {
    id: globalToast
    anchors.horizontalCenter: parent.horizontalCenter
    y: 100  // 顶部偏下
    z: 1000
}

// 调用方式
function showToast(message, type) {
    globalToast.message = message
    globalToast.type = type || "success"
    globalToast.opacity = 0  // 触发动画重启
}
```

**QmlBridge集成：**
```cpp
// 新增信号和方法
signals:
    void showToastRequested(const QString &message, const QString &type);

public slots:
    void showToastSuccess(const QString &message);
    void showError(const QString &message);
    void showWarning(const QString &message);
    void showInfo(const QString &message);
```

---

## 四、实施计划与依赖关系

### Phase A: 基础设施 (Day 1)

**Task A1: Toast提示系统 (~100行)**
- 创建 Toast.qml 通用组件
- 集成到 AppWindow
- 连接 QmlBridge 信号
- 所有现有操作添加成功/失败提示

**Task A2: 加载状态优化 (~80行)**
- 为扫描、加载等操作添加 Spinner
- 列表骨架屏占位符
- 错误状态空视图

### Phase B: 核心功能 (Day 1-2)

**Task B1: 均衡器UI面板 (~250行)**
- 创建 EqualizerPanel.qml
- 集成到设置页面
- 连接 Equalizer C++ 类
- 测试所有预设和频段调节

**Task B2: 全屏歌词模式 (~200行)**
- 创建 FullscreenLyrics.qml
- 实现F键快捷键绑定
- 背景模糊和动画效果
- 控制栏自动隐藏逻辑

**Task B3: 可视化播放队列 (~300行)**
- 创建 QueuePanel.qml
- 实现拖拽排序
- 队列增删改查操作
- 底部栏队列按钮

### Phase C: 增强功能 (Day 2-3)

**Task C1: 智能搜索增强 (~180行)**
- 创建 SearchManager C++ 类
- 实现搜索建议和历史
- 多字段匹配算法
- UI下拉面板

**Task C2: 批量操作功能 (~180行)**
- 多选模式和状态管理
- 工具栏动态切换
- 批量操作逻辑
- 确认对话框

### Phase D: 集成测试 (Day 3)

**Task D1: 编译构建**
- 更新 build_full.bat
- 编译所有新代码
- 解决链接错误

**Task D2: 功能测试**
- 逐一测试6个模块
- 边界情况验证
- 性能测试

**Task D3: 用户验收测试**
- 完整流程走查
- 收集反馈
- Bug修复

---

## 五、技术风险与缓解

| 风险 | 影响 | 概率 | 缓解措施 |
|------|------|------|----------|
| 拖拽性能问题 | 大队列卡顿 | 中 | 虚拟化ListView + 延迟渲染 |
| 全屏歌词内存占用 | 图片模糊消耗GPU | 低 | 降低模糊半径/分辨率 |
| 均衡器音频处理延迟 | 实时性要求高 | 低 | 复用已验证的Equalizer类 |
| 搜索性能（大数据量） | 响应慢 | 中 | 防抖 + 异步索引 |
| Toast遮挡重要信息 | 用户体验差 | 低 | 智能定位 + 堆叠策略 |

---

## 六、验收标准

### 功能完整性
- [ ] 均衡器：10频段可调，9预设可用，开关有效
- [ ] 全屏歌词：F键触发/退出，滚动流畅，控制可用
- [ ] 播放队列：可展开/收起，拖拽排序正常，增删改查完整
- [ ] 批量操作：多选模式可用，批量操作结果正确
- [ ] 智能搜索：实时过滤，建议显示，历史记录
- [ ] Toast提示：所有关键操作都有反馈

### 性能指标
- [ ] 面板展开/收起动画 < 300ms
- [ ] 搜索响应 < 500ms（10000条数据）
- [ ] 拖拽操作帧率 ≥ 30fps
- [ ] 全屏歌词内存增长 < 50MB

### 兼容性
- [ ] Windows 10/11 正常运行
- [ ] 中文输入法兼容
- [ ] 多显示器支持
- [ ] 高DPI屏幕适配

---

## 七、后续扩展方向 (v7.0)

- 🌐 在线歌词获取（网络API）
- 🎨 皮肤/主题编辑器
- 📊 听歌数据可视化图表
- ☁️ 云端同步服务
- 🤖 AI驱动的智能推荐升级
- 🎵 音频波形可视化

---

**文档版本:** v1.0  
**创建日期:** 2026-05-06  
**预计工作量:** ~1300行新代码 (QML: 900行, C++: 400行)  
**预估开发时间:** 2-3天
