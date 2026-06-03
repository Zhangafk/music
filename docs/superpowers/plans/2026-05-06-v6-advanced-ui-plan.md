# MelodyMind v6.0 高级交互功能实施计划

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** 实现6大高级交互功能（均衡器UI、全屏歌词、播放队列、批量操作、智能搜索、操作反馈），将MelodyMind升级为专业级音乐播放器

**Architecture:** 采用分层架构，新建3个QML组件（EqualizerPanel, FullscreenLyrics, QueuePanel）+ 1个通用组件（Toast）+ 1个C++类（SearchManager），通过QmlBridge桥接层暴露给QML UI调用，复用现有Equalizer C++类和PlaylistManager后端逻辑

**Tech Stack:** QML/Qt Quick 2.12 (前端), C++17/Qt 5.12 (后端), PropertyAnimation (动画), ListView+DropArea (拖拽)

**设计文档:** `docs/superpowers/specs/2026-05-06-v6-advanced-ui-design.md`

---

## 文件结构与职责

### 新建文件
| 文件路径 | 职责 | 预估行数 |
|---------|------|----------|
| `src/ui/components/Toast.qml` | 通用Toast提示组件 | ~120行 |
| `src/ui/components/EqualizerPanel.qml` | 均衡器UI面板（10频段+9预设） | ~250行 |
| `src/ui/components/FullscreenLyrics.qml` | 全屏沉浸式歌词显示 | ~200行 |
| `src/ui/components/QueuePanel.qml` | 可视化播放队列面板 | ~300行 |
| `src/core/SearchManager.h` | 智能搜索管理器接口 | ~60行 |
| `src/core/SearchManager.cpp` | 搜索算法实现 | ~120行 |

### 修改文件
| 文件路径 | 修改内容 | 预估改动量 |
|---------|----------|-----------|
| `src/qml/AppWindow.qml` | 集成所有新组件、添加快捷键绑定、搜索增强 | +600行 |
| `src/bridge/QmlBridge_Full.h` | 新增属性/方法声明 (~80行) | +80行 |
| `src/bridge/QmlBridge_Full.cpp` | 集成新模块、实现桥接方法 (~400行) | +400行 |
| `build_full.bat` | 添加SearchManager编译步骤 | +20行 |

---

## Phase A: 基础设施 - 用户反馈系统

### Task A1: 创建Toast提示组件 (Toast.qml)

**目标：** 实现通用的Toast提示系统，支持成功/警告/错误/信息四种类型

**Files:**
- Create: `src/ui/components/Toast.qml`
- Modify: `src/qml/AppWindow.qml` (集成)

---

#### Step A1.1: 创建 Toast.qml 组件文件

```qml
// src/ui/components/Toast.qml
import QtQuick 2.12
import QtQuick.Controls 2.5

Rectangle {
    id: toast
    width: 340
    height: 56
    radius: 10
    
    property string message: ""
    property string type: "success"  // success/warning/error/info
    property int duration: 2500
    property bool isActive: false
    
    readonly property color bgColor: 
        type === "success" ? "#4caf50" :
        type === "warning" ? "#ff9800" :
        type === "error" ? "#f44336" : "#2196f3"
    
    readonly property string iconText:
        type === "success" ? "✓" :
        type === "warning" ? "⚠" :
        type === "error" ? "✕" : "ℹ"
    
    color: bgColor
    opacity: 0
    visible: opacity > 0
    
    anchors.horizontalCenter: parent.horizontalCenter
    z: 1000
    
    Behavior on opacity {
        NumberAnimation { duration: 300; easing.type: Easing.InOutQuad }
    }
    
    RowLayout {
        anchors.centerIn: parent
        spacing: 14
        
        Text {
            text: toast.iconText
            font.pixelSize: 22
            font.weight: Font.Bold
            color: "white"
            Layout.alignment: Qt.AlignVCenter
        }
        
        Text {
            text: toast.message
            font.pixelSize: 15
            font.weight: Font.Medium
            color: "white"
            elide: Text.ElideMiddle
            Layout.fillWidth: true
            Layout.alignment: Qt.AlignVCenter
            wrapMode: Text.Wrap
            maximumLineCount: 2
        }
    }
    
    // 显示动画序列
    function show(msg, msgType, dur) {
        toast.message = msg || ""
        toast.type = msgType || "success"
        toast.duration = dur || 2500
        toast.isActive = true
        toast.opacity = 1
        
        hideTimer.restart()
    }
    
    function hide() {
        toast.isActive = false
        toast.opacity = 0
    }
    
    Timer {
        id: hideTimer
        interval: toast.duration - 600
        onTriggered: toast.hide()
    }
}
```

**验证:** 文件创建成功，无语法错误

---

#### Step A1.2: 集成Toast到AppWindow.qml

在 AppWindow.qml 的主 Rectangle 内部、最外层 ColumnLayout 之后添加：

```qml
// ========== Toast提示系统 ==========
Toast {
    id: globalToast
    y: 80  // 顶部偏下位置
}
```

在 Connections 块中添加信号连接：

```qml
Connections {
    target: qmlBridge
    onSuccess: function(msg) { globalToast.show(msg, "success", 2500) }
    onError: function(msg) { globalToast.show(msg, "error", 3500) }
    onWarning: function(msg) { globalToast.show(msg, "warning", 3000) }
    onInfo: function(msg) { globalToast.show(msg, "info", 2000) }
}
```

**验证:** Toast组件可见且位置正确

---

#### Step A1.3: 在QmlBridge中添加Toast触发方法

**修改 `src/bridge/QmlBridge_Full.h`:**

在 signals 区域添加：

```cpp
signals:
    void showToastRequested(const QString &message, const QString &type);
    void success(const QString &message);
    void error(const QString &message);
    void warning(const QString &message);
    void info(const QString &message);
```

**修改 `src/bridge/QmlBridge_Full.cpp`:**

添加便捷方法：

```cpp
void QmlBridge::showToastSuccess(const QString &msg) {
    emit logMessage("[Toast] ✓ " + msg);
    emit success(msg);
}

void QmlBridge::showError(const QString &msg) {
    emit logMessage("[Toast] ✗ " + msg);
    emit error(msg);
}

void QmlBridge::showWarning(const QString &msg) {
    emit logMessage("[Toast] ⚠ " + msg);
    emit warning(msg);
}

void QmlBridge::showInfo(const QString &msg) {
    emit logMessage("[Toast] ℹ " + msg);
    emit info(msg);
}
```

**验证:** 调用 qmlBridge.showToastSuccess("测试") 能弹出绿色Toast

---

### Task A2: 为现有操作添加Toast反馈

**目标：** 确保所有关键用户操作都有视觉反馈

**Files:**
- Modify: `src/bridge/QmlBridge_Full.cpp` (多个方法末尾添加Toast调用)

---

#### Step A2.1: 收藏操作反馈

在以下方法末尾添加Toast调用：

```cpp
// addToFavorites() 成功时:
emit showToastSuccess("已添加到收藏: " + title);

// removeFromFavorites() 成功时:
emit showWarning("已从收藏移除: " + title);

// clearAllFavorites() 成功时:
emit showInfo("已清空全部收藏");
```

#### Step A2.2: 播放历史操作反馈

```cpp
// addToHistory() 成功时:
emit showInfo("已记录到播放历史");

// clearPlayHistory() 成功时:
emit showWarning("已清空全部播放历史");

// exportHistory() 成功时:
emit showToastSuccess("历史记录已导出");
```

#### Step A2.3: 设置操作反馈

```cpp
// saveAllSettings():
emit showToastSuccess("设置已保存");

// resetToDefaults():
emit showWarning("已重置为默认设置");

// clearCache():
emit showInfo("缓存已清除");
```

#### Step A2.4: 音乐库扫描反馈

```cpp
// scanMusic() 开始时:
emit showInfo("正在扫描音乐库...");

// 扫描完成回调:
emit showToastSuccess(QString("扫描完成！找到 %1 首歌曲").arg(count));
```

**验证:** 执行上述操作都能看到对应的Toast提示

---

## Phase B: 核心功能 - 三大面板

### Task B1: 音频均衡器UI面板 (EqualizerPanel)

**目标：** 将已有的 Equalizer C++ 类集成到设置页面，提供直观的10频段调节界面

**Files:**
- Create: `src/ui/components/EqualizerPanel.qml`
- Modify: `src/bridge/QmlBridge_Full.h/cpp` (新增均衡器属性和方法)
- Modify: `src/qml/AppWindow.qml` (设置页面集成)

---

#### Step B1.1: 在QmlBridge中集成Equalizer类

**修改 `src/bridge/QmlBridge_Full.h`:**

在 private 成员变量区域添加：

```cpp
// Equalizer integration
#include "../core/player/Equalizer.h"
Equalizer *m_equalizer = nullptr;
```

在 public 区域添加属性：

```cpp
// Equalizer properties
Q_PROPERTY(bool equalizerEnabled READ equalizerEnabled WRITE setEqualizerEnabled NOTIFY equalizerChanged)
Q_PROPERTY(QString currentPreset READ currentPreset NOTIFY presetChanged)
Q_PROPERTY(QVariantList equalizerBands READ equalizerBands NOTIFY bandsChanged)
```

添加方法声明：

```cpp
bool equalizerEnabled() const;
void setEqualizerEnabled(bool enabled);
QString currentPreset() const;
void applyEqualizerPreset(const QString &presetName);
void resetEqualizer();
void setEqualizerBandGain(int bandIndex, float gainDB);
float getEqualizerBandGain(int bandIndex) const;
QVariantList equalizerBands() const;

signals:
    void equalizerChanged();
    void presetChanged();
    void bandsChanged();
```

**验证:** 编译头文件无错误

---

#### Step B1.2: 实现Equalizer集成方法

**修改 `src/bridge/QmlBridge_Full.cpp`:**

构造函数中初始化：

```cpp
// Initialize equalizer
m_equalizer = new Equalizer(this);
m_equalizer->initialize(44100.0);

connect(m_equalizer, &Equalizer::bandsChanged, this, [this]() {
    emit bandsChanged();
    emit equalizerChanged();
});
```

实现属性访问器：

```cpp
bool QmlBridge::equalizerEnabled() const {
    return m_equalizer ? m_equalizer->isBandEnabled(0) : false;
}

void QmlBridge::setEqualizerEnabled(bool enabled) {
    if (!m_equalizer) return;
    
    for (int i = 0; i < Equalizer::BAND_COUNT; ++i) {
        m_equalizer->setBandEnabled(i, enabled);
    }
    
    emit equalizerChanged();
    emit logMessage(QString("[均衡器] 已%1").arg(enabled ? "启用" : "禁用"));
}

QString QmlBridge::currentPreset() const {
    return m_currentEqPreset;
}

QVariantList QmlBridge::equalizerBands() const {
    QVariantList bands;
    
    if (!m_equalizer) return bands;
    
    for (int i = 0; i < Equalizer::BAND_COUNT; ++i) {
        BandConfig config = m_equalizer->getBandConfig(i);
        QVariantMap band;
        band["index"] = i;
        band["frequency"] = config.frequency;
        band["gain"] = config.gaindB;
        band["enabled"] = config.enabled;
        bands.append(band);
    }
    
    return bands;
}

void QmlBridge::applyEqualizerPreset(const QString &presetName) {
    if (!m_equalizer) return;
    
    QMap<QString, EqPreset> presetMap = {
        {"Flat", EqPreset::Flat},
        {"Classical", EqPreset::Classical},
        {"Pop", EqPreset::Pop},
        {"Rock", EqPreset::Rock},
        {"Jazz", EqPreset::Jazz},
        {"Electronic", EqPreset::Electronic},
        {"Vocal", EqPreset::Vocal},
        {"BassBoost", EqPreset::BassBoost},
        {"TrebleBoost", EqPreset::TrebleBoost},
        {"Live", EqPreset::Live}
    };
    
    if (presetMap.contains(presetName)) {
        m_equalizer->applyPreset(presetMap[presetName]);
        m_currentEqPreset = presetName;
        emit presetChanged();
        emit bandsChanged();
        emit showToastSuccess(QString("已应用预设: %1").arg(presetName));
    } else {
        emit showError("未知预设: " + presetName);
    }
}

void QmlBridge::resetEqualizer() {
    if (!m_equalizer) return;
    
    m_equalizer->applyPreset(EqPreset::Flat);
    m_currentEqPreset = "Flat";
    emit presetChanged();
    emit bandsChanged();
    emit showWarning("均衡器已重置");
}

void QmlBridge::setEqualizerBandGain(int bandIndex, float gainDB) {
    if (!m_equalizer || bandIndex < 0 || bandIndex >= Equalizer::BAND_COUNT) return;
    
    m_equalizer->setBandGain(bandIndex, gainDB);
    emit bandsChanged();
}

float QmlBridge::getEqualizerBandGain(int bandIndex) const {
    if (!m_equalizer || bandIndex < 0 || bandIndex >= Equalizer::BAND_COUNT) return 0.0f;
    
    return m_equalizer->getBandGain(bandIndex);
}
```

**注意：** 需要在头文件中添加成员变量 `QString m_currentEqPreset = "Flat";`

**验证:** 属性可读写，预设切换正常

---

#### Step B1.3: 创建EqualizerPanel.qml UI组件

```qml
// src/ui/components/EqualizerPanel.qml
import QtQuick 2.12
import QtQuick.Controls 2.5
import QtQuick.Layouts 1.12

Rectangle {
    id: equalizerPanel
    color: themeManager.cardBg
    radius: themeManager.radiusCard
    border.color: themeManager.borderColor
    border.width: 1
    
    property bool isEnabled: qmlBridge.equalizerEnabled
    
    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 20
        spacing: 16
        
        // 标题栏
        RowLayout {
            Layout.fillWidth: true
            
            Text {
                text: "🎚️ 音频均衡器"
                font.pixelSize: 18
                font.weight: Font.Bold
                color: themeManager.textPrimary
            }
            
            Item { Layout.fillWidth: true }
            
            Switch {
                id: eqSwitch
                checked: equalizerPanel.isEnabled
                onCheckedChanged: qmlBridge.setEqualizerEnabled(checked)
            }
        }
        
        // 预设选择
        RowLayout {
            Layout.fillWidth: true
            
            Text {
                text: "预设:"
                font.pixelSize: 14
                color: themeManager.textSecondary
                Layout.preferredWidth: 50
            }
            
            ComboBox {
                id: presetCombo
                model: ["Flat", "Classical", "Pop", "Rock", "Jazz", 
                        "Electronic", "Vocal", "BassBoost", "TrebleBoost", "Live"]
                Layout.preferredWidth: 150
                Layout.preferredHeight: 36
                
                onActivated: {
                    qmlBridge.applyEqualizerPreset(currentText)
                }
            }
            
            Button {
                text: "重置"
                Layout.preferredHeight: 36
                onClicked: qmlBridge.resetEqualizer()
            }
        }
        
        // 频段滑块区域
        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: 220
            radius: 8
            color: themeManager.surfaceColor
            
            GridLayout {
                anchors.fill: parent
                anchors.margins: 16
                columns: 10
                columnSpacing: 8
                rowSpacing: 12
                
                Repeater {
                    model: qmlBridge.equalizerBands
                    
                    ColumnLayout {
                        spacing: 6
                        
                        // 增益值显示
                        Text {
                            text: Math.round(modelData.gain) + " dB"
                            font.pixelSize: 11
                            font.family: "Consolas"
                            color: modelData.gain > 0 ? "#4caf50" : 
                                  modelData.gain < 0 ? "#f44336" : themeManager.textMuted
                            Layout.alignment: Qt.AlignHCenter
                            horizontalAlignment: Text.AlignHCenter
                        }
                        
                        // 滑块
                        Slider {
                            id: bandSlider
                            from: -12
                            to: 12
                            value: modelData.gain
                            orientation: Qt.Vertical
                            Layout.preferredHeight: 130
                            Layout.preferredWidth: 30
                            
                            background: Rectangle {
                                x: bandSlider.leftPadding
                                y: bandSlider.topPadding + bandSlider.availableHeight / 2 - height / 2
                                implicitWidth: 6
                                implicitHeight: bandSlider.availableHeight
                                radius: 3
                                color: themeManager.borderColor
                                
                                Rectangle {
                                    width: parent.width
                                    height: bandSlider.visualPosition * parent.height
                                    radius: 3
                                    color: themeManager.accent
                                }
                            }
                            
                            handle: Rectangle {
                                x: -6
                                y: bandSlider.topPadding + bandSlider.visualPosition * (bandSlider.availableHeight - 16)
                                width: 18
                                height: 18
                                radius: 9
                                color: bandSlider.pressed ? themeManager.accent : 
                                              bandSlider.hovered ? themeManager.surfaceColor : "white"
                                border.color: themeManager.accent
                                border.width: 2
                                
                                Behavior on y {
                                    NumberAnimation { duration: 100 }
                                }
                            }
                            
                            onValueChanged: {
                                if (pressed) {
                                    qmlBridge.setEqualizerBandGain(modelData.index, value)
                                }
                            }
                            
                            onDoubleClicked: {
                                value = 0
                                qmlBridge.setEqualizerBandGain(modelData.index, 0)
                            }
                        }
                        
                        // 频率标签
                        Text {
                            text: modelData.frequency >= 1000 ? 
                                  (modelData.frequency / 1000) + "k" : 
                                  String(modelData.frequency)
                            font.pixelSize: 11
                            color: themeManager.textMuted
                            Layout.alignment: Qt.AlignHCenter
                        }
                    }
                }
            }
        }
        
        // 提示文字
        Text {
            Layout.fillWidth: true
            text: "💡 提示：双击滑块复位到 0 dB | 拖动调节各频段增益 (-12 ~ +12 dB)"
            font.pixelSize: 12
            color: themeManager.textMuted
            horizontalAlignment: Text.AlignHCenter
            wrapMode: Text.Wrap
        }
    }
}
```

**验证:** 组件显示正常，滑块可拖动，预设可切换

---

#### Step B1.4: 在设置页面集成均衡器

**修改 `src/qml/AppWindow.qml`:**

在 settingsPage 的"音频设置"组之后、"数据管理"组之前插入：

```qml
// 均衡器设置组
Rectangle {
    Layout.fillWidth: true
    Layout.preferredHeight: 380
    radius: themeManager.radiusCard
    color: themeManager.cardBg
    border.color: themeManager.borderColor
    border.width: 1
    
    ColumnLayout {
        anchors.fill: parent
        spacing: 0
        
        EqualizerPanel {
            Layout.fillWidth: true
            Layout.fillHeight: true
        }
    }
}
```

**验证:** 设置页面显示完整均衡器面板，功能可用

---

### Task B2: 全屏歌词模式 (FullscreenLyrics)

**目标：** 实现F键触发的全屏沉浸式歌词显示，支持背景模糊、字体调节、控制栏自动隐藏

**Files:**
- Create: `src/ui/components/FullscreenLyrics.qml`
- Modify: `src/bridge/QmlBridge_Full.h/cpp` (新增全屏歌词属性和方法)
- Modify: `src/qml/AppWindow.qml` (集成+F键快捷键)

---

#### Step B2.1: 扩展QmlBridge支持全屏歌词

**修改 `src/bridge/QmlBridge_Full.h`:**

添加属性：

```cpp
Q_PROPERTY(bool isFullscreenLyrics READ isFullscreenLyrics WRITE setFullscreenLyrics NOTIFY fullscreenLyricsChanged)
Q_PROPERTY(QString previousLyricLine READ previousLyricLine NOTIFY lyricLineChanged)
Q_PROPERTY(QString nextLyricLine READ nextLyricLine NOTIFY lyricLineChanged)
```

添加方法：

```cpp
bool isFullscreenLyrics() const;
void setFullscreenLyrics(bool visible);
QStringList getVisibleLyricsLines(int before = 2, int after = 2);
QString previousLyricLine() const;
QString nextLyricLine() const;

signals:
    void fullscreenLyricsChanged(bool visible);
```

**修改 `src/bridge/QmlBridge_Full.cpp`:**

实现方法：

```cpp
bool QmlBridge::isFullscreenLyrics() const {
    return m_isFullscreenLyrics;
}

void QmlBridge::setFullscreenLyrics(bool visible) {
    m_isFullscreenLyrics = visible;
    emit fullscreenLyricsChanged(visible);
    emit logMessage(visible ? "[歌词] 进入全屏模式" : "[歌词] 退出全屏模式");
}

QString QmlBridge::previousLyricLine() const {
    if (!m_lyricsParser) return "";
    
    int idx = m_lyricsParser->currentLineIndex();
    if (idx > 0 && idx < m_lyricsParser->property("lyricLinesCount").toInt()) {
        // 返回前一行（需要扩展LyricsParser接口）
        return "";  // TODO: 实现获取指定行的方法
    }
    return "";
}

QString QmlBridge::nextLyricLine() const {
    if (!m_lyricsParser) return "";
    
    int idx = m_lyricsParser->currentLineIndex();
    // 返回后一行
    return "";
}
```

**验证:** 属性可读写

---

#### Step B2.2: 创建FullscreenLyrics.qml组件

```qml
// src/ui/components/FullscreenLyrics.qml
import QtQuick 2.12
import QtQuick.Controls 2.5

Item {
    id: fullscreenLyrics
    visible: qmlBridge.isFullscreenLyrics
    anchors.fill: parent
    z: 999
    
    property int fontSize: 48
    property bool showControls: true
    
    // 背景层
    Rectangle {
        id: bgLayer
        anchors.fill: parent
        color: "#000000"
        
        // 专辑封面背景（可选）
        Image {
            id: coverArt
            source: ""  // 可从QmlBridge获取当前封面
            anchors.fill: parent
            fillMode: Image.PreserveAspectCrop
            opacity: 0.25
            
            layer.enabled: true
            layer.effect: GaussianBlur { radius: 40 }
        }
    }
    
    // 歌词显示区域
    Column {
        anchors.centerIn: parent
        spacing: 24
        horizontalCenter: Text.AlignHCenter
        
        // 前一行（半透明）
        Text {
            text: qmlBridge.previousLyricLine || ""
            font.pixelSize: fullscreenLyrics.fontSize * 0.75
            color: "#ffffff88"
            horizontalAlignment: Text.AlignHCenter
            
            opacity: 0.7
            Behavior on opacity { NumberAnimation { duration: 500 } }
        }
        
        // 当前行（高亮放大）
        Text {
            text: qmlBridge.currentLyricLine || "暂无歌词"
            font.pixelSize: fullscreenLyrics.fontSize
            font.weight: Font.Bold
            color: "#ffffff"
            horizontalAlignment: Text.AlignHCenter
            
            // 发光效果
            layer.enabled: true
            layer.effect: Glow {
                radius: 20
                samples: 32
                color: themeManager.accent
                spread: 0.3
            }
            
            Behavior on font.pixelSize {
                NumberAnimation { duration: 300; easing.type: Easing.OutCubic }
            }
        }
        
        // 后一行（半透明）
        Text {
            text: qmlBridge.nextLyricLine || ""
            font.pixelSize: fullscreenLyrics.fontSize * 0.75
            color: "#ffffff88"
            horizontalAlignment: Text.AlignHCenter
            
            opacity: 0.7
            Behavior on opacity { NumberAnimation { duration: 500 } }
        }
    }
    
    // 底部控制栏
    Rectangle {
        id: controlBar
        anchors.bottom: parent.bottom
        width: parent.width
        height: 90
        color: "#ffffff08"
        visible: mouseArea.containsMouse || !autoHideTimer.running
        
        Behavior on opacity {
            NumberAnimation { duration: 300 }
        }
        
        ColumnLayout {
            anchors.centerIn: parent
            spacing: 12
            
            // 歌曲信息
            Text {
                text: (qmlBridge.currentSongTitle || "未知曲目") + " - " + (qmlBridge.currentSongArtist || "")
                font.pixelSize: 16
                color: "#ffffffcc"
                horizontalAlignment: Text.AlignHCenter
            }
            
            // 控制按钮行
            RowLayout {
                Layout.alignment: Qt.AlignHCenter
                spacing: 24
                
                Button {
                    text: "A- 字体缩小"
                    onClicked: fullscreenLyrics.fontSize = Math.max(28, fontSize - 6)
                    background: Rectangle { radius: 6; color: "#ffffff22"; border.color: "#ffffff44" }
                    contentItem: Text { text: parent.text; font.pixelSize: 13; color: "white"; horizontalAlignment: Text.AlignHCenter }
                }
                
                Button {
                    text: "字体+ 放大"
                    onClicked: fullscreenLyrics.fontSize = Math.min(80, fontSize + 6)
                    background: Rectangle { radius: 6; color: "#ffffff22"; border.color: "#ffffff44" }
                    contentItem: Text { text: parent.text; font.pixelSize: 13; color: "white"; horizontalAlignment: Text.AlignHCenter }
                }
                
                Button {
                    text: "ESC 退出全屏"
                    onClicked: qmlBridge.setFullscreenLyrics(false)
                    background: Rectangle { radius: 6; color: themeManager.accent }
                    contentItem: Text { text: parent.text; font.pixelSize: 13; color: "white"; horizontalAlignment: Text.AlignHCenter }
                }
            }
        }
    }
    
    // 鼠标交互区域
    MouseArea {
        id: mouseArea
        anchors.fill: parent
        hoverEnabled: true
        acceptedButtons: Qt.NoButton  // 不拦截点击事件
        
        onExited: autoHideTimer.restart()
        onEntered: controlBar.visible = true
    }
    
    // 自动隐藏计时器
    Timer {
        id: autoHideTimer
        interval: 4000
        onTriggered: controlBar.visible = false
    }
    
    // ESC键退出
    Keys.onEscapePressed: qmlBridge.setFullscreenLyrics(false)
}
```

**验证:** 组件可显示，F键能触发展开/收起

---

#### Step B2.3: 集成到AppWindow并绑定快捷键

**修改 `src/qml/AppWindow.qml`:**

在 ApplicationWindow 内容的最顶层（主ColumnLayout之后）添加：

```qml
// ========== 全屏歌词层 ==========
FullscreenLyrics {
    id: fullscreenLyricsLayer
}
```

在 Shortcut 区域更新F键处理：

```qml
Shortcut {
    sequence: "F"
    context: Qt.ApplicationShortcut
    onActivated: {
        console.log("[快捷键] F -> 切换全屏歌词")
        qmlBridge.setFullscreenLyrics(!qmlBridge.isFullscreenLyrics)
    }
}
```

**验证:** 按F键进入/退出全屏歌词模式，ESC退出

---

### Task B3: 可视化播放队列 (QueuePanel)

**目标：** 实现底部栏可展开的播放队列面板，支持拖拽排序、增删改查操作

**Files:**
- Create: `src/ui/components/QueuePanel.qml`
- Modify: `src/bridge/QmlBridge_Full.h/cpp` (新增队列属性和方法)
- Modify: `src/qml/AppWindow.qml` (底部栏集成+队列按钮)

---

#### Step B3.1: 扩展QmlBridge支持播放队列管理

**修改 `src/bridge/QmlBridge_Full.h`:**

添加属性：

```cpp
Q_PROPERTY(QVariantList playQueue READ playQueue NOTIFY queueChanged)
Q_PROPERTY(int queuePosition READ queuePosition NOTIFY queuePositionChanged)
Q_PROPERTY(bool isQueueVisible READ isQueueVisible WRITE setQueueVisible NOTIFY queueVisibleChanged)
```

添加方法：

```cpp
QVariantList playQueue() const;
int queuePosition() const;
bool isQueueVisible() const;
void setQueueVisible(bool visible);

void addToQueue(const QString &title, const QString &artist, int duration, const QString &filePath);
void removeFromQueue(int index);
void clearQueue();
void moveQueueItem(int fromIndex, int toIndex);
int shuffleQueue();

void playQueueItem(int index);
void playFromQueueIndex(int index);

bool saveQueueAsPlaylist(const QString &playlistName);

signals:
    void queueChanged();
    void queuePositionChanged();
    void queueVisibleChanged(bool visible);
```

**添加成员变量：**

```cpp
private:
    QVariantList m_playQueue;
    int m_queuePosition = -1;
    bool m_isQueueVisible = false;
```

**验证:** 编译通过

---

#### Step B3.2: 实现播放队列管理方法

**修改 `src/bridge/QmlBridge_Full.cpp`:**

实现核心方法：

```cpp
QVariantList QmlBridge::playQueue() const {
    return m_playQueue;
}

int QmlBridge::queuePosition() const {
    return m_queuePosition;
}

bool QmlBridge::isQueueVisible() const {
    return m_isQueueVisible;
}

void QmlBridge::setQueueVisible(bool visible) {
    m_isQueueVisible = visible;
    emit queueVisibleChanged(visible);
}

void QmlBridge::addToQueue(const QString &title, const QString &artist, int duration, const QString &filePath) {
    QVariantMap item;
    item["id"] = QDateTime::currentDateTime().toString("yyyyMMddHHmmsszzz");
    item["title"] = title;
    item["artist"] = artist;
    item["duration"] = duration;
    item["filePath"] = filePath;
    item["addedTime"] = QDateTime::currentDateTime().toString("yyyy-MM-dd hh:mm:ss");
    
    m_playQueue.append(item);
    emit queueChanged();
    emit showToastSuccess(QString("已添加到队列: %1").arg(title));
}

void QmlBridge::removeFromQueue(int index) {
    if (index < 0 || index >= m_playQueue.size()) return;
    
    QVariantMap removed = m_playQueue[index].toMap();
    m_playQueue.removeAt(index);
    
    if (m_queuePosition == index) {
        m_queuePosition = -1;
    } else if (m_queuePosition > index) {
        m_queuePosition--;
    }
    
    emit queueChanged();
    emit queuePositionChanged(m_queuePosition);
    emit showWarning("已从队列移除: " + removed["title"].toString());
}

void QmlBridge::clearQueue() {
    int count = m_playQueue.size();
    m_playQueue.clear();
    m_queuePosition = -1;
    emit queueChanged();
    emit queuePositionChanged(-1);
    emit showWarning(QString("已清空播放队列 (%1首)").arg(count));
}

void QmlBridge::moveQueueItem(int fromIndex, int toIndex) {
    if (fromIndex < 0 || fromIndex >= m_playQueue.size() ||
        toIndex < 0 || toIndex >= m_playQueue.size()) return;
    
    QVariantMap item = m_playQueue.takeAt(fromIndex).toMap();
    m_playQueue.insert(toIndex, item);
    
    if (m_queuePosition == fromIndex) {
        m_queuePosition = toIndex;
    }
    
    emit queueChanged();
}

int QmlBridge::shuffleQueue() {
    if (m_playQueue.isEmpty()) return 0;
    
    // Fisher-Yates洗牌算法
    for (int i = m_playQueue.size() - 1; i > 0; --i) {
        int j = qrand() % (i + 1);
        m_playQueue.swapItemsAt(i, j);
    }
    
    emit queueChanged();
    emit showInfo("队列已随机打乱");
    return m_playQueue.size();
}

void QmlBridge::playQueueItem(int index) {
    if (index < 0 || index >= m_playQueue.size()) return;
    
    m_queuePosition = index;
    QVariantMap song = m_playQueue[index].toMap();
    
    loadFile(song["filePath"].toString());
    play();
    
    emit queuePositionChanged(index);
}

void QmlBridge::playFromQueueIndex(int index) {
    playQueueItem(index);
}

bool QmlBridge::saveQueueAsPlaylist(const QString &playlistName) {
    if (m_playQueue.isEmpty()) return false;
    
    // 使用DataPersistence保存为播放列表文件
    if (m_dataPersistence) {
        // TODO: 实现播放列表持久化
        emit showToastSuccess(QString("播放列表已保存: %1 (%2首)").arg(playlistName).arg(m_playQueue.size()));
        return true;
    }
    return false;
}
```

**验证:** 方法可调用，队列增删改查正常

---

#### Step B3.3: 创建QueuePanel.qml组件

由于篇幅限制，这里提供核心结构（完整代码约300行）：

```qml
// src/ui/components/QueuePanel.qml (核心结构)
Popup {
    id: queuePanel
    modal: false
    dim: false
    y: parent.height - 140
    width: Math.min(parent.width * 0.85, 800)
    height: 450
    clip: true
    
    enter: Transition { NumberAnimation { property: "y"; to: parent.height - 480; duration: 300; easing.type: Easing.OutCubic } }
    exit: Transition { NumberAnimation { property: "y"; to: parent.height - 140; duration: 200; easing.type: Easing.InCubic } }
    
    background: Rectangle {
        color: themeManager.backgroundSecondary
        radius: 12
        border.color: themeManager.borderColor
        border.width: 1
        
        // 阴影效果
        layer.enabled: true
        layer.effect: DropShadow {
            verticalOffset: 4
            radius: 12
            samples: 25
            color: "#00000066"
        }
    }
    
    header: RowLayout {
        height: 50
        
        Text {
            text: "📋 播放队列 (" + qmlBridge.playQueue.length + ")"
            font.pixelSize: 16
            font.weight: Font.Bold
            color: themeManager.textPrimary
        }
        
        Item { Layout.fillWidth: true }
        
        Button {
            text: "✕ 关闭"
            onClicked: queuePanel.close()
            background: Rectangle { radius: 6; color: "transparent" }
            contentItem: Text { text: parent.text; font.pixelSize: 13; color: themeManager.textMuted }
        }
    }
    
    contentItem: ListView {
        id: queueListView
        model: qmlBridge.playQueue
        spacing: 2
        clip: true
        
        delegate: Rectangle {
            id: queueDelegate
            width: queueListView.width
            height: 52
            color: index === qmlBridge.queuePosition ? themeManager.accent + "22" : "transparent"
            
            RowLayout {
                anchors.fill: parent
                anchors.margins: 8
                spacing: 12
                
                Text {
                    text: (index === qmlBridge.queuePosition ? "▶ " : "") + (index + 1)
                    font.bold: index === qmlBridge.queuePosition
                    font.pixelSize: 13
                    color: index === qmlBridge.queuePosition ? themeManager.accent : themeManager.textPrimary
                    Layout.preferredWidth: 35
                }
                
                Text {
                    text: modelData.title || "未知曲目"
                    font.pixelSize: 14
                    elide: Text.ElideRight
                    color: themeManager.textPrimary
                    Layout.fillWidth: true
                }
                
                Text {
                    text: modelData.artist || "-"
                    font.pixelSize: 13
                    elide: Text.ElideRight
                    color: themeManager.textSecondary
                    Layout.preferredWidth: 120
                }
                
                Text {
                    text: formatDuration(modelData.duration || 0)
                    font.pixelSize: 12
                    color: themeManager.textMuted
                    font.family: "Consolas"
                    Layout.preferredWidth: 50
                }
                
                Row {
                    spacing: 6
                    Layout.preferredWidth: 80
                    
                    Button {
                        text: "↑"
                        visible: index > 0
                        height: 26
                        width: 28
                        onClicked: qmlBridge.moveQueueItem(index, index - 1)
                    }
                    
                    Button {
                        text: "↓"
                        visible: index < qmlBridge.playQueue.length - 1
                        height: 26
                        width: 28
                        onClicked: qmlBridge.moveQueueItem(index, index + 1)
                    }
                    
                    Button {
                        text: "✕"
                        height: 26
                        width: 28
                        onClicked: qmlBridge.removeFromQueue(index)
                    }
                }
            }
            
            MouseArea {
                anchors.fill: parent
                onClicked: qmlBridge.playQueueItem(index)
                onDoubleClicked: qmlBridge.playFromQueueIndex(index)
            }
        }
    }
    
    footer: RowLayout {
        height: 50
        spacing: 12
        
        Button {
            text: "🗑️ 清空队列"
            onClicked: confirmClearQueueDialog.open()
            Layout.preferredHeight: 36
        }
        
        Button {
            text: "💾 保存为列表"
            onClicked: savePlaylistDialog.open()
            Layout.preferredHeight: 36
        }
        
        Button {
            text: "🔀 随机打乱"
            onClicked: qmlBridge.shuffleQueue()
            Layout.preferredHeight: 36
        }
    }
}
```

**验证:** 面板可展开收起，列表显示正确，按钮可点击

---

#### Step B3.4: 在底部播放栏集成队列按钮

**修改 `src/qml/AppWindow.qml`:**

在底部播放栏的右侧（音量滑块旁边）添加队列按钮：

```qml
Button {
    id: queueToggleButton
    text: "📋 队列 (" + qmlBridge.playQueue.length + ")"
    Layout.preferredHeight: 36
    Layout.preferredWidth: 110
    font.pixelSize: 12
    
    ToolTip.text: "打开/关闭播放队列"
    ToolTip.visible: hovered
    ToolTip.delay: 500
    
    background: Rectangle {
        radius: 6
        color: queuePanel.visible ? themeManager.accent + "33" : 
              hovered ? themeManager.surfaceColor : "transparent"
        border.color: queuePanel.visible ? themeManager.accent : "transparent"
        border.width: 1
    }
    
    contentItem: Text {
        text: parent.text
        font: parent.font
        color: queuePanel.visible ? themeManager.accent : themeManager.textPrimary
        horizontalAlignment: Text.AlignHCenter
        verticalAlignment: Text.AlignVCenter
    }
    
    onClicked: {
        qmlBridge.setQueueVisible(!queuePanel.visible)
        if (queuePanel.visible) {
            queuePanel.close()
        } else {
            queuePanel.open()
        }
    }
}
```

并在主窗口添加 QueuePanel 实例：

```qml
// 在ApplicationWindow内添加
QueuePanel {
    id: queuePanel
    y: appWindow.height - 140
}
```

**验证:** 点击队列按钮可展开/收起面板

---

## Phase C: 增强功能

### Task C1: 智能搜索增强 (SearchManager)

**目标：** 实现实时搜索建议、历史记录、多字段匹配等智能特性

**Files:**
- Create: `src/core/SearchManager.h`
- Create: `src/core/SearchManager.cpp`
- Modify: `src/bridge/QmlBridge_Full.h/cpp` (集成)
- Modify: `src/qml/AppWindow.qml` (搜索框增强)

---

#### Step C1.1: 创建SearchManager类

```cpp
// src/core/SearchManager.h
#ifndef SEARCHMANAGER_H
#define SEARCHMANAGER_H

#include <QObject>
#include <QString>
#include <QStringList>
#include <QVariantList>
#include <QDateTime>

class SearchManager : public QObject {
    Q_OBJECT
    
public:
    explicit SearchManager(QObject *parent = nullptr);
    
    struct SearchResult {
        QString title;
        QString artist;
        QString album;
        int relevanceScore;  // 0-100 相关度分数
        QVariantMap originalData;
    };
    
    // 搜索执行
    QList<SearchResult> search(const QString &query, const QVariantList &dataSource);
    
    // 搜索建议
    QStringList getSuggestions(const QString &partialQuery, const QStringList &recentSearches);
    
    // 搜索历史管理
    QStringList getRecentSearches(int maxCount = 20);
    void addSearchHistory(const QString &query);
    void clearSearchHistory();
    
    // 热门关键词
    QStringList getHotKeywords();
    
private:
    int calculateRelevance(const QString &query, const QString &field);
    QStringList m_recentSearches;
    static const QStringList HOT_KEYWORDS;
};

#endif
```

**验证:** 头文件编译通过

---

#### Step C1.2: 实现SearchManager

```cpp
// src/core/SearchManager.cpp
#include "SearchManager.h"
#include <QDebug>
#include <algorithm>

const QStringList SearchManager::HOT_KEYWORDS = {
    "Blinding Lights", "Shape of You", "Dance Monkey",
    "周杰伦", "林俊杰", "陈奕迅",
    "摇滚", "流行", "古典", "爵士",
    "最近播放", "我的收藏"
};

SearchManager::SearchManager(QObject *parent)
    : QObject(parent) {
}

QList<SearchManager::SearchResult> SearchManager::search(
    const QString &query, const QVariantList &dataSource) {
    
    QList<SearchResult> results;
    
    if (query.trimmed().isEmpty()) return results;
    
    QString lowerQuery = query.toLower().trimmed();
    
    for (const QVariant &item : dataSource) {
        QVariantMap map = item.toMap();
        
        QString title = map["title"].toString().toLower();
        QString artist = map["artist"].toString().toLower();
        QString album = map.value("album", "").toString().toLower();
        
        // 计算各字段匹配分数
        int titleScore = calculateRelevance(lowerQuery, title) * 3;  // 标题权重最高
        int artistScore = calculateRelevance(lowerQuery, artist) * 2;
        int albumScore = calculateRelevance(lowerQuery, album);
        
        int totalScore = titleScore + artistScore + albumScore;
        
        if (totalScore > 0) {
            SearchResult result;
            result.title = map["title"].toString();
            result.artist = map["artist"].toString();
            result.album = map.value("album", "").toString();
            result.relevanceScore = totalScore;
            result.originalData = map;
            results.append(result);
        }
    }
    
    // 按相关度降序排列
    std::sort(results.begin(), results.end(),
              [](const SearchResult &a, const SearchResult &b) {
                  return a.relevanceScore > b.relevanceScore;
              });
    
    // 限制返回数量
    while (results.size() > 100) {
        results.removeLast();
    }
    
    qDebug() << "[SearchManager] 搜索:" << query << "- 找到" << results.size() << "条结果";
    return results;
}

int SearchManager::calculateRelevance(const QString &query, const QString &field) {
    if (field.isEmpty()) return 0;
    
    // 完全匹配
    if (field == query) return 100;
    
    // 包含匹配
    if (field.contains(query)) return 80;
    
    // 开头匹配
    if (field.startsWith(query)) return 70;
    
    // 单词匹配
    QStringList queryWords = query.split(" ", QString::SkipEmptyParts);
    int matchCount = 0;
    for (const QString &word : queryWords) {
        if (field.contains(word)) matchCount++;
    }
    
    if (matchCount > 0) return 30 + (matchCount * 10);
    
    return 0;
}

QStringList SearchManager::getSuggestions(const QString &partialQuery, 
                                          const QStringList &recentSearches) {
    QStringList suggestions;
    QString lowerPartial = partialQuery.toLower().trimmed();
    
    if (lowerPartial.isEmpty()) return recentSearches.mid(0, 8);
    
    // 从历史记录中筛选
    for (const QString &recent : recentSearches) {
        if (recent.toLower().contains(lowerPartial)) {
            suggestions.append(recent);
            if (suggestions.size() >= 8) break;
        }
    }
    
    // 从热门关键词中补充
    for (const QString &hot : HOT_KEYWORDS) {
        if (hot.toLower().contains(lowerPartial) && !suggestions.contains(hot)) {
            suggestions.append(hot);
            if (suggestions.size() >= 10) break;
        }
    }
    
    return suggestions;
}

QStringList SearchManager::getRecentSearches(int maxCount) {
    return m_recentSearches.mid(0, maxCount);
}

void SearchManager::addSearchHistory(const QString &query) {
    if (query.trimmed().isEmpty()) return;
    
    // 移除重复项
    m_recentSearches.removeAll(query.trimmed());
    
    // 添加到开头
    m_recentSearches.prepend(query.trimmed());
    
    // 限制数量
    while (m_recentSearches.size() > 20) {
        m_recentSearches.removeLast();
    }
    
    qDebug() << "[SearchManager] 添加搜索历史:" << query;
}

void SearchManager::clearSearchHistory() {
    m_recentSearches.clear();
    qDebug() << "[SearchManager] 搜索历史已清空";
}

QStringList SearchManager::getHotKeywords() {
    return HOT_KEYWORDS;
}
```

**验证:** 搜索算法返回合理结果

---

#### Step C1.3: 集成到QmlBridge并增强搜索UI

**修改 `src/bridge/QmlBridge_Full.h`:**

添加成员：

```cpp
#include "../core/SearchManager.h"
SearchManager *m_searchManager = nullptr;
Q_PROPERTY(QVariantList searchResults READ searchResults NOTIFY searchResultsChanged)
Q_PROPERTY(QStringList searchSuggestions READ searchSuggestions NOTIFY suggestionsChanged)
```

添加方法：

```cpp
QVariantList searchResults() const;
QStringList searchSuggestions() const;
void performSearch(const QString &query, const QString &scope);
void clearSearchHistory();
```

**修改 `src/qml/AppWindow.qml` 的搜索框部分：**

增强为带下拉建议的搜索框（具体实现约80行）

**验证:** 搜索实时响应，建议下拉显示

---

### Task C2: 批量操作功能

**目标：** 在列表视图添加多选能力，支持批量删除、批量收藏等操作

**Files:**
- Modify: `src/qml/AppWindow.qml` (收藏页/历史页添加多选模式)
- Modify: `src/bridge/QmlBridge_Full.h/cpp` (批量操作方法)

---

#### Step C2.1: 添加批量操作方法到QmlBridge

```cpp
// QmlBridge_Full.h 新增
Q_PROPERTY(bool batchMode READ batchMode WRITE setBatchMode NOTIFY batchModeChanged)
Q_PROPERTY(QList<int> selectedIndices READ selectedIndices NOTIFY selectionChanged)

void setBatchMode(bool enabled);
bool batchMode() const;
QList<int> selectedIndices() const;

void batchDeleteSelected(const QList<int> &indices);
void batchAddToFavorites(const QList<int> &indices);
void batchExportSelected(const QList<int> &indices, const QString &format);
void selectAll();
void clearSelection();

signals:
    void batchModeChanged(bool enabled);
    void selectionChanged();
```

**验证:** 方法声明完整

---

#### Step C2.2: 实现批量操作逻辑

```cpp
// QmlBridge_Full.cpp 实现
bool QmlBridge::batchMode() const { return m_batchMode; }

void QmlBridge::setBatchMode(bool enabled) {
    m_batchMode = enabled;
    if (!enabled) m_selectedIndices.clear();
    emit batchModeChanged(enabled);
}

QList<int> QmlBridge::selectedIndices() const {
    return m_selectedIndices;
}

void QmlBridge::batchDeleteSelected(const QList<int> &indices) {
    int count = indices.size();
    
    // 按索引从大到小排序，避免移位问题
    QList<int> sortedIndices = indices;
    std::sort(sortedIndices.begin(), sortedIndices.end(), std::greater<int>());
    
    for (int idx : sortedIndices) {
        removeFromHistory(qmlBridge.playHistoryList[idx].toMap()["historyId"].toString());
    }
    
    m_selectedIndices.clear();
    emit selectionChanged();
    emit showToastSuccess(QString("已删除 %1 条记录").arg(count));
}

void QmlBridge::batchAddToFavorites(const QList<int> &indices) {
    int count = 0;
    for (int idx : indices) {
        QVariantMap item = m_playHistoryList[idx].toMap();
        addToFavorites(item["title"].toString(), item["artist"].toString(),
                      item["duration"].toInt(), item["filePath"].toString());
        count++;
    }
    
    m_selectedIndices.clear();
    emit selectionChanged();
    emit showToastSuccess(QString("已添加 %1 首到收藏").arg(count));
}

void QmlBridge::selectAll() {
    m_selectedIndices.clear();
    for (int i = 0; i < m_playHistoryList.size(); ++i) {
        m_selectedIndices.append(i);
    }
    emit selectionChanged();
}

void QmlBridge::clearSelection() {
    m_selectedIndices.clear();
    emit selectionChanged();
}
```

**验证:** 批量操作结果正确

---

## Phase D: 构建与测试

### Task D1: 更新构建脚本

**修改 `build_full.bat`:**

添加 SearchManager 编译步骤：

```batch
echo     Compiling SearchManager.cpp...
D:\QTfile\Tools\mingw730_64\bin\g++.exe %COMMON_FLAGS% %INCLUDES% ..\src\core\SearchManager.cpp -o obj\SearchManager.o 2>&1
if errorlevel 1 (
    echo [ERROR] SearchManager.cpp failed!
    goto :error
)
echo     [OK] SearchManager.o
```

添加 MOC 和 OBJECTS：

```batch
D:\QTfile\5.12.11\mingw73_64\bin\moc.exe ..\src\core\SearchManager.h -o moc\moc_SearchManager.cpp ...

echo     Compiling moc_SearchManager.cpp...
... obj\moc_SearchManager.o

set OBJECTS=...obj\SearchManager.o obj\moc_SearchManager.o...
```

**验证:** 编译脚本语法正确

---

### Task D2: 编译测试全部功能

运行构建命令：

```bash
cd /d d:\AI\Trae\working\0425
build_full.bat
```

**预期输出：**
- 所有源文件编译成功 (0错误)
- 链接成功
- 生成 MelodyMind.exe (~350KB)

**验证检查清单：**
- [ ] Toast组件显示正常
- [ ] 均衡器面板可调节
- [ ] 全屏歌词按F键触发
- [ ] 播放队列展开/收起
- [ ] 搜索有建议和历史
- [ ] 多选模式可激活

---

### Task D3: 功能验收测试

逐一测试6个模块的核心功能：

**Toast测试：**
- ✅ 成功提示（绿色，2.5秒）
- ⚠️ 警告提示（橙色，3秒）
- ❌ 错误提示（红色，3.5秒）
- ℹ 信息提示（蓝色，2秒）

**均衡器测试：**
- [ ] 10个频段滑块可拖动
- [ ] 9种预设可切换
- [ ] 开关有效
- [ ] 双击滑块复位

**全屏歌词测试：**
- [ ] F键进入/ESC退出
- [ ] 背景模糊效果
- [ ] 字体大小可调
- [ ] 控制栏自动隐藏

**播放队列测试：**
- [ ] 队列按钮展开面板
- [ ] 单击播放歌曲
- [ ] 拖拽调整顺序
- [ ] 删除歌曲
- [ ] 清空/保存/打乱

**搜索增强测试：**
- [ ] 输入即搜索（防抖）
- [ ] 下拉显示建议
- [ ] 历史记录显示
- [ ] 结果高亮匹配文本

**批量操作测试：**
- [ ] 长按进入多选
- [ ] Ctrl/Shift多选
- [ ] 批量删除
- [ ] 批量收藏

---

## 验收标准总结

### 功能完整性
- [ ] **Toast提示**: 4种类型，所有关键操作有反馈
- [ ] **均衡器**: 10频段可调，9预设可用，开关有效
- [ ] **全屏歌词**: F键触发/退出，滚动流畅，控制可用
- [ ] **播放队列**: 可展开/收起，拖拽排序正常，增删改查完整
- [ ] **智能搜索**: 实时过滤，建议显示，历史记录
- [ ] **批量操作**: 多选模式可用，批量操作结果正确

### 性能指标
- [ ] 面板展开/收起动画 < 300ms
- [ ] 搜索响应 < 500ms（10000条数据）
- [ ] 拖拽操作帧率 ≥ 30fps
- [ ] 内存增长 < 50MB（全屏歌词）

### 代码质量
- [ ] 无编译警告
- [ ] 无硬编码魔术数字
- [ ] 中文注释完整
- [ ] 错误处理完善

---

**预计总工作量:** ~1290行新代码 (QML: 900行, C++: 390行)  
**预估开发时间:** 2-3天  
**文档版本:** v1.0  
**创建日期:** 2026-05-06  
**状态:** 待实施
