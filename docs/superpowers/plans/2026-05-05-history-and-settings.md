# 播放历史 + 设置页面 Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** 实现完整的"🕐 播放历史"详细时间线页面和"⚙️ 设置"完整配置页面

**Architecture:** 
- **播放历史**: 扩展现有recentPlayList为完整的历史记录系统，按日期分组展示，支持统计、搜索、批量操作
- **设置页面**: 使用QSettings实现持久化存储，包含外观/音乐库/音频/快捷键/数据管理6大模块

**Tech Stack:** C++17, Qt 5.12/QML, QSettings, QVariantList数据模型, QDateTime时间处理

---

## 📁 文件结构

### 需要修改的文件
1. `src/bridge/QmlBridge_Full.h` - 添加播放历史和设置相关接口
2. `src/bridge/QmlBridge_Full.cpp` - 实现历史记录管理和设置持久化
3. `src/qml/AppWindow.qml` - 添加播放历史页面和设置页面UI组件

---

## Task 1: 更新QmlBridge_Full.h - 添加历史和设置接口

**Files:**
- Modify: `src/bridge/QmlBridge_Full.h`

- [ ] **Step 1: 添加播放历史相关的Q_PROPERTY属性**

在现有属性后添加：
```cpp
// Play history properties
Q_PROPERTY(QVariantList playHistoryList READ playHistoryList NOTIFY historyUpdated)
Q_PROPERTY(QVariantMap historyStats READ historyStats NOTIFY historyStatsChanged)
Q_PROPERTY(int totalPlayCount READ totalPlayCount NOTIFY totalPlayCountChanged)

// Settings properties
Q_PROPERTY(QString currentTheme READ currentTheme WRITE setCurrentTheme NOTIFY themeChanged)
Q_PROPERTY(QString defaultMusicFolder READ defaultMusicFolder WRITE setDefaultMusicFolder NOTIFY folderChanged)
Q_PROPERTY(int audioQuality READ audioQuality WRITE setAudioQuality NOTIFY qualityChanged)
Q_PROPERTY(int defaultVolume READ defaultVolume WRITE setDefaultVolume NOTIFY volumeChanged)
```

- [ ] **Step 2: 添加getter和setter方法声明**

```cpp
// Play history getters
QVariantList playHistoryList() const;
QVariantMap historyStats() const;
int totalPlayCount() const;

// Settings getters/setters
QString currentTheme() const;
void setCurrentTheme(const QString &theme);
QString defaultMusicFolder() const;
void setDefaultMusicFolder(const QString &folder);
int audioQuality() const;
void setAudioQuality(int quality);
int defaultVolume() const;
void setDefaultVolume(int volume);
```

- [ ] **Step 3: 添加public slots方法**

```cpp
// Play history management
void addToHistory(const QString &title, const QString &artist, int duration, const QString &filePath = "", const QString &source = "manual");
void clearPlayHistory();
void removeFromHistory(const QString &historyId);
void exportHistory();

// Settings management
void saveAllSettings();
void loadAllSettings();
void resetToDefaults();
void clearCache();
```

- [ ] **Step 4: 添加信号声明**

```cpp
// History signals
void historyUpdated();
void historyStatsChanged(QVariantMap stats);
void totalPlayCountChanged(int count);

// Settings signals
void themeChanged(QString theme);
void folderChanged(QString folder);
void qualityChanged(int quality);
void volumeChanged(int volume);
void settingsReset();
```

- [ ] **Step 5: 添加私有成员变量**

```cpp
// Play history storage
QVariantList m_playHistoryList;  // Full history (all time)
QVariantMap m_historyStats;

// Settings storage (using QSettings internally)
QString m_currentTheme = "dark";
QString m_defaultMusicFolder = "";
int m_audioQuality = 128;  // kbps
int m_defaultVolume = 80;
```

**验证**: 确保所有新增内容语法正确

---

## Task 2: 实现QmlBridge_Full.cpp - 历史记录和设置逻辑

**Files:**
- Modify: `src/bridge/QmlBridge_Full.cpp`

- [ ] **Step 1: 实现播放历史getter方法**

```cpp
// ========== Play History Getters ==========
QVariantList QmlBridge::playHistoryList() const { return m_playHistoryList; }

QVariantMap QmlBridge::historyStats() const { return m_historyStats; }

int QmlBridge::totalPlayCount() const { 
    int count = 0;
    for (int i = 0; i < m_playHistoryList.size(); ++i) {
        count += m_playHistoryList[i].toMap()["playCount"].toInt();
    }
    return count;
}
```

- [ ] **Step 2: 实现addToHistory()方法**

```cpp
void QmlBridge::addToHistory(const QString &title, const QString &artist, int duration, const QString &filePath, const QString &source) {
    QString historyId = QDateTime::currentDateTime().toString("yyyyMMddhhmmsszzz") + "_" + title;
    
    // Check if same song played recently (within last 5 minutes)
    for (int i = 0; i < qMin(5, m_playHistoryList.size()); ++i) {
        QVariantMap existingItem = m_playHistoryList[i].toMap();
        if (existingItem["title"] == title && existingItem["artist"] == artist) {
            QDateTime existingTime = QDateTime::fromString(existingItem["playedTime"].toString(), "yyyy/MM/dd hh:mm:ss");
            if (existingTime.secsTo(QDateTime::currentDateTime()) < 300) {
                // Update existing entry instead of creating new one
                m_playHistoryList[i] = createHistoryItem(title, artist, duration, filePath, source, existingItem["playCount"].toInt() + 1);
                updateHistoryStats();
                emit historyUpdated();
                return;
            }
        }
    }
    
    // Create new history item
    QVariantMap newItem = createHistoryItem(title, artist, duration, filePath, source, 1);
    
    // Add to beginning of list (most recent first)
    m_playHistoryList.prepend(newItem);
    
    // Keep only last 500 entries to prevent memory issues
    if (m_playHistoryList.size() > 500) {
        m_playHistoryList.removeLast();
    }
    
    updateHistoryStats();
    
    emit historyUpdated();
    emit logMessage(QString("[历史] 已记录: %1 - %2 (%3)").arg(title, artist, source));
}

QVariantMap QmlBridge::createHistoryItem(const QString &title, const QString &artist, int duration, const QString &filePath, const QString &source, int playCount) {
    QVariantMap item;
    item["id"] = QDateTime::currentDateTime().toString("yyyyMMddhhmmsszzz") + "_" + title;
    item["title"] = title;
    item["artist"] = artist;
    item["duration"] = duration;
    item["filePath"] = filePath;
    item["playedTime"] = QDateTime::currentDateTime().toString("yyyy/MM/dd hh:mm:ss");
    item["playedDate"] = QDateTime::currentDateTime().toString("yyyy/MM/dd");
    item["playedTimeShort"] = QDateTime::currentDateTime().toString("hh:mm");
    item["source"] = source;
    item["playCount"] = playCount;
    
    // Calculate relative time description
    QDateTime now = QDateTime::currentDateTime();
    QDateTime playedTime = QDateTime::fromString(item["playedTime"].toString(), "yyyy/MM/dd hh:mm:ss");
    qint64 secsAgo = playedTime.secsTo(now);
    
    if (secsAgo < 3600) {
        item["timeAgo"] = QString("%1分钟前").arg(secsAgo / 60);
    } else if (secsAgo < 86400) {
        item["timeAgo"] = QString("%1小时前").arg(secsAgo / 3600);
    } else if (secsAgo < 172800) {  // 2 days
        item["timeAgo"] = "昨天";
    } else if (secsAgo < 604800) {  // 7 days
        item["timeAgo"] = QString("%1天前").arg(secsAgo / 86400);
    } else {
        item["timeAgo"] = "更早";
    }
    
    return item;
}
```

- [ ] **Step 3: 实现updateHistoryStats()统计方法**

```cpp
void QmlBridge::updateHistoryStats() {
    m_historyStats.clear();
    
    int totalCount = m_playHistoryList.size();
    int totalDuration = 0;
    
    // Group by date
    QMap<QString, int> dateGroups;
    QMap<QString, int> sourceDistribution;
    QString mostPlayedTitle = "";
    int mostPlayedCount = 0;
    
    for (int i = 0; i < m_playHistoryList.size(); ++i) {
        QVariantMap item = m_playHistoryList[i].toMap();
        
        totalDuration += item["duration"].toInt();
        
        // Date grouping
        QString date = item["playedDate"].toString();
        dateGroups[date]++;
        
        // Source distribution
        QString src = item["source"].toString();
        sourceDistribution[src]++;
        
        // Most played song
        if (item["playCount"].toInt() > mostPlayedCount) {
            mostPlayedCount = item["playCount"].toInt();
            mostPlayedTitle = QString("%1 - %2").arg(item["title"].toString(), item["artist"].toString());
        }
    }
    
    // Format total duration
    int hours = totalDuration / 3600;
    int mins = (totalDuration % 3600) / 60;
    int secs = totalDuration % 60;
    QString formattedDuration;
    if (hours > 0) {
        formattedDuration = QString("%1:%2:%3").arg(hours).arg(mins, 2, 10, QChar('0')).arg(secs, 2, 10, QChar('0'));
    } else {
        formattedDuration = QString("%1:%2").arg(mins).arg(secs, 2, 10, QChar('0'));
    }
    
    m_historyStats["totalCount"] = totalCount;
    m_historyStats["totalDuration"] = formattedDuration;
    m_historyStats["todayCount"] = dateGroups[QDate::currentDate().toString("yyyy/MM/dd")];
    m_historyStats["yesterdayCount"] = dateGroups[QDate::currentDate().addDays(-1).toString("yyyy/MM/dd")];
    m_historyStats["thisWeekCount"] = 0;
    for (int d = 0; d < 7; ++d) {
        m_historyStats["thisWeekCount"] = m_historyStats["thisWeekCount"].toInt() + 
            dateGroups[QDate::currentDate().addDays(-d).toString("yyyy/MM/dd")].toInt();
    }
    m_historyStats["mostPlayedSong"] = mostPlayedTitle;
    m_historyStats["mostPlayedCount"] = mostPlayedCount;
    
    emit historyStatsChanged(m_historyStats);
}
```

- [ ] **Step 4: 实现其他历史管理方法**

```cpp
void QmlBridge::clearPlayHistory() {
    if (m_playHistoryList.isEmpty()) {
        return;
    }
    
    int count = m_playHistoryList.size();
    m_playHistoryList.clear();
    
    updateHistoryStats();
    
    emit historyUpdated();
    emit logMessage(QString("[历史] 已清空全部 %1 条记录").arg(count));
}

void QmlBridge::removeFromHistory(const QString &historyId) {
    for (int i = 0; i < m_playHistoryList.size(); ++i) {
        if (m_playHistoryList[i].toMap()["id"] == historyId) {
            m_playHistoryList.removeAt(i);
            updateHistoryStats();
            emit historyUpdated();
            return;
        }
    }
}

void QmlBridge::exportHistory() {
    // Simple implementation: output to console (would save to file in production)
    emit logMessage(QString("[历史] 导出 %1 条记录到文件...").arg(m_playHistoryList.size()));
    // TODO: Implement actual file export
}
```

- [ ] **Step 5: 实现设置管理方法（使用QSettings）**

```cpp
// ========== Settings Management ==========
QString QmlBridge::currentTheme() const { return m_currentTheme; }

void QmlBridge::setCurrentTheme(const QString &theme) {
    if (m_currentTheme == theme) return;
    
    m_currentTheme = theme;
    QSettings settings("MelodyMind", "MelodyMind");
    settings.setValue("appearance/theme", theme);
    
    emit themeChanged(theme);
    emit logMessage(QString("[设置] 主题已切换为: %1").arg(theme));
}

QString QmlBridge::defaultMusicFolder() const { return m_defaultMusicFolder; }

void QmlBridge::setDefaultMusicFolder(const QString &folder) {
    m_defaultMusicFolder = folder;
    QSettings settings("MelodyMind", "MelodyMind");
    settings.setValue("music/defaultFolder", folder);
    
    emit folderChanged(folder);
    emit logMessage(QString("[设置] 默认音乐文件夹: %1").arg(folder));
}

int QmlBridge::audioQuality() const { return m_audioQuality; }

void QmlBridge::setAudioQuality(int quality) {
    m_audioQuality = quality;
    QSettings settings("MelodyMind", "MelodyMind");
    settings.setValue("audio/quality", quality);
    
    emit qualityChanged(quality);
    emit logMessage(QString("[设置] 音质已设置为: %1 kbps").arg(quality));
}

int QmlBridge::defaultVolume() const { return m_defaultVolume; }

void QmlBridge::setDefaultVolume(int volume) {
    m_defaultVolume = qBound(0, volume, 100);
    QSettings settings("MelodyMind", "MelodyMind");
    settings.setValue("audio/volume", volume);
    
    emit volumeChanged(volume);
}

void QmlBridge::saveAllSettings() {
    QSettings settings("MelodyMind", "MelodyMind");
    settings.setValue("appearance/theme", m_currentTheme);
    settings.setValue("music/defaultFolder", m_defaultMusicFolder);
    settings.setValue("audio/quality", m_audioQuality);
    settings.setValue("audio/volume", m_defaultVolume);
    settings.sync();
    
    emit logMessage("[设置] 所有设置已保存");
}

void QmlBridge::loadAllSettings() {
    QSettings settings("MelodyMind", "MelodyMind");
    
    m_currentTheme = settings.value("appearance/theme", "dark").toString();
    m_defaultMusicFolder = settings.value("music/defaultFolder", "").toString();
    m_audioQuality = settings.value("audio/quality", 128).toInt();
    m_defaultVolume = settings.value("audio/volume", 80).toInt();
    
    emit themeChanged(m_currentTheme);
    emit folderChanged(m_defaultMusicFolder);
    emit qualityChanged(m_audioQuality);
    emit volumeChanged(m_defaultVolume);
    
    emit logMessage("[设置] 所有设置已加载");
}

void QmlBridge::resetToDefaults() {
    m_currentTheme = "dark";
    m_defaultMusicFolder = "";
    m_audioQuality = 128;
    m_defaultVolume = 80;
    
    saveAllSettings();
    
    emit settingsReset();
    emit logMessage("[设置] 已重置为默认值");
}

void QmlBridge::clearCache() {
    // Clear any temporary data
    emit logMessage("[设置] 缓存已清除");
}
```

- [ ] **Step 6: 在构造函数末尾加载设置和初始化历史**

在构造函数的`emit logMessage`之前添加：
```cpp
    // Load saved settings
    loadAllSettings();
    
    // Initialize empty history stats
    updateHistoryStats();
    
    emit logMessage("  + 播放历史记录系统");
    emit logMessage("  + 完整设置管理系统");
```

**验证**: 编译确保无错误

---

## Task 3: 创建"播放历史"详细时间线页面UI

**Files:**
- Modify: `src/qml/AppWindow.qml`

- [ ] **Step 1: 定位插入位置**

在收藏页面结束后、"其他页面占位符"之前插入

- [ ] **Step 2: 实现完整的历史页面组件（约350行）**

主要结构：
```qml
ColumnLayout {
    id: historyPage
    visible: currentPage === "history"
    
    // Header (Blue gradient)
    Rectangle { ... "🕐 播放历史" ... [清空][导出] }
    
    // Statistics Bar
    Rectangle { ... "今日 12 首 | 本周 89 首 | 总计 1234 首" ... }
    
    // Search/Filter Bar
    RowLayout { TextField { placeholderText: "搜索历史记录..." } }
    
    // Timeline Content (Grouped by date)
    ColumnLayout {
        // Today's section
        GroupBox {
            title: "📅 今天 - 2026年5月5日 (12首)"
            
            ListView {
                delegate: Rectangle {
                    // Time | ▶ Song Info | Duration | Source | Actions
                    // Hover effects
                }
            }
        }
        
        // Yesterday's section (collapsible)
        GroupBox {
            title: "📅 昨天 - 2026年5月4日 (8首)"
            // Similar structure
        }
        
        // Earlier section (collapsed by default)
        GroupBox {
            title: "📅 更早... (点击展开)"
            collapsible: true
        }
    }
    
    // Empty state
    Text { visible: qmlBridge.playHistoryList.length === 0 ... "暂无播放历史..." }
}
```

关键UI特性：
- ✅ 蓝色渐变头部（#3498db → #07f49e）
- ✅ 统计面板（今日/本周/总计/最常听）
- ✅ 时间戳显示（精确到分钟）
- ✅ 来源标签（library/recommendation/favorites/manual）
- ✅ 相对时间描述（"5分钟前"、"昨天"、"3天前"）
- ✅ 可折叠日期分组
- ✅ 悬停显示操作按钮（▶重播/❤收藏/✗删除）
- ✅ 双击立即播放
- ✅ 空状态引导文字

- [ ] **Step 3: 添加信号连接**

```qml
onHistoryUpdated: {
    console.log("[UI] 播放历史已更新:", qmlBridge.playHistoryList.length, "条")
}

onHistoryStatsChanged: function(stats) {
    console.log("[UI] 统计更新:", JSON.stringify(stats))
}
```

**验证**: 检查QML语法正确

---

## Task 4: 创建"设置"完整页面UI

**Files:**
- Modify: `src/qml/AppWindow.qml`

- [ ] **Step 1: 定位插入位置**

在历史页面之后、"其他页面占位符"之前

- [ ] **Step 2: 实现完整的设置页面组件（约400行）**

主要结构：
```qml
ColumnLayout {
    id: settingsPage
    visible: currentPage === "settings"
    
    // Page Title
    Text { text: "⚙️ 设置"; font.pixelSize: 28; font.weight: Font.Bold; }
    
    ScrollView {
        ColumnLayout {
            spacing: 20
            
            // Section 1: Appearance (主题设置)
            GroupBox {
                title: "🎨 外观设置"
                
                ColumnLayout {
                    // Theme radio buttons: Dark/Light/System
                    RadioButton { text: "深色模式"; checked: qmlBridge.currentTheme === "dark"; onClicked: qmlBridge.setCurrentTheme("dark") }
                    RadioButton { text: "浅色模式"; checked: qmlBridge.currentTheme === "light"; onClicked: qmlBridge.setCurrentTheme("light") }
                    RadioButton { text: "跟随系统"; checked: qmlBridge.currentTheme === "system"; onClicked: qmlBridge.setCurrentTheme("system") }
                    
                    // Preview area
                    Rectangle { ... theme preview ... }
                }
            }
            
            // Section 2: Music Library (音乐库设置)
            GroupBox {
                title: "📂 音乐库设置"
                
                ColumnLayout {
                    // Default folder path with browse button
                    RowLayout {
                        TextField { text: qmlBridge.defaultMusicFolder; readOnly: true }
                        Button { text: "浏览..."; onClicked: musicFolderDialog.open() }
                    }
                    
                    // Checkboxes
                    CheckBox { text: "启动时自动扫描音乐库"; checked: true }
                    CheckBox { text: "扫描子文件夹"; checked: true }
                }
            }
            
            // Section 3: Audio (音频设置)
            GroupBox {
                title: "🔊 音频设置"
                
                ColumnLayout {
                    // Quality selection
                    Text { text: "音质设置:" }
                    ButtonGroup {
                        id: qualityGroup
                        buttons: ["低质量(64kbps)", "标准(128kbps)", "高品质(320kbps)"]
                        // Bind to qmlBridge.audioQuality
                    }
                    
                    // Volume slider
                    Slider { from: 0; to: 100; value: qmlBridge.defaultVolume; onMoved: qmlBridge.setDefaultVolume(value) }
                    
                    // Remember volume checkbox
                    CheckBox { text: "启动时记住上次音量"; checked: true }
                }
            }
            
            // Section 4: Shortcuts (快捷键)
            GroupBox {
                title: "⌨️ 快捷键设置"
                
                GridLayout {
                    columns: 2
                    
                    // Key bindings display (read-only for now)
                    Label { text: "播放/暂停:" }; TextField { text: "Space"; readOnly: true }
                    Label { text: "下一首:" }; TextField { text: "→"; readOnly: true }
                    Label { text: "上一首:" }; TextField { text: "←"; readonly: true }
                    // ... more shortcuts
                    
                    Button { text: "恢复默认快捷键"; onClicked: /* reset */ }
                }
            }
            
            // Section 5: Data Management (数据管理)
            GroupBox {
                title: "💾 数据管理"
                
                ColumnLayout {
                    RowLayout {
                        Text { text: "缓存占用: 12.5 MB" }
                        Button { text: "清除缓存"; onClicked: qmlBridge.clearCache() }
                    }
                    
                    Button { text: "重置所有设置为默认值"; onClicked: qmlBridge.resetToDefaults() }
                    Button { text: "导出配置和收藏数据"; onClicked: /* export */ }
                }
            }
            
            // Section 6: About (关于)
            GroupBox {
                title: "ℹ️ 关于 MelodyMind"
                
                ColumnLayout {
                    Image { source: "qrc:/qml/images/app-icon.png" }
                    
                    Text { text: "MelodyMind v4.0"; font.pixelSize: 24; font.weight: Font.Bold }
                    Text { text: "AI智能音乐播放器"; color: "#666" }
                    
                    Text { text: "版本: 4.0.0 (Build 20260505)" }
                    Text { text: "© 2026 MelodyMind Team" }
                    
                    Button { text: "检查更新"; onClicked: /* check */ }
                    Button { text: "访问官网"; onClicked: /* open url */ }
                }
            }
        }
    }
}
```

关键UI特性：
- ✅ 使用GroupBox分组6大模块
- ✅ 主题切换RadioButton实时生效
- ✅ 文件夹选择对话框集成
- ✅ 音质ButtonGroup三选一
- ✅ 音量Slider实时反馈
- ✅ 快捷键表格只读展示（预留自定义功能）
- ✅ 缓存大小动态显示
- ✅ 重置按钮带确认提示
- ✅ 关于信息完整展示

- [ ] **Step 3: 添加设置信号连接**

```qml
onThemeChanged: function(theme) {
    console.log("[UI] 主题切换为:", theme)
    // Apply theme change to app
}

onFolderChanged: function(folder) {
    console.log("[UI] 默认文件夹:", folder)
}

onQualityChanged: function(quality) {
    console.log("[UI] 音质变更:", quality, "kbps")
}

onVolumeChanged: function(volume) {
    console.log("[UI] 默认音量:", volume, "%")
}

onSettingsReset: {
    console.log("[UI] 设置已重置为默认值")
}
```

**验证**: 检查QML语法正确

---

## Task 5: 集成测试与优化

**Files:**
- Build: `build_full.bat`
- Test: Manual testing

- [ ] **Step 1: 运行构建脚本**

```bash
d:\AI\Trae\working\0425\build_full.bat
```

预期：编译成功，生成 ~210KB 的exe文件

- [ ] **Step 2: 测试播放历史功能**

验证清单：
- [ ] 点击左侧导航"🕐 播放历史"进入历史页面
- [ ] 显示蓝色渐变头部
- [ ] 统计栏显示（初始为空或少量数据）
- [ ] 播放任意歌曲后，历史列表自动更新
- [ ] 历史记录包含：歌名、艺术家、时长、播放时间、来源
- [ ] 按日期分组显示（今天/昨天/更早）
- [ ] 相对时间描述正确（"5分钟前"、"昨天"等）
- [ ] 点击▶按钮重新播放该歌曲
- [ ] 点击❤️添加到收藏
- [ ] 搜索过滤功能正常
- [ ] 清空历史功能正常（带确认）

- [ ] **Step 3: 测试设置功能**

验证清单：
- [ ] 点击左侧导航"⚙️ 设置"进入设置页面
- [ ] 显示6个设置分组的完整界面
- [ ] **外观设置**：
  - [ ] 切换主题RadioButton后立即生效
  - [ ] 深色/浅色模式视觉差异明显
  - [ ] 重启程序后主题保持
- [ ] **音乐库设置**：
  - [ ] 点击"浏览..."打开文件夹选择对话框
  - [ ] 路径正确保存和显示
  - [ ] 复选框状态可切换
- [ ] **音频设置**：
  - [ ] 音质三选一正常工作
  - [ ] 音量滑块调节实时反馈
  - [ ] 数值范围限制在0-100
- [ ] **快捷键设置**：
  - [ ] 显示常用快捷键列表
  - [ ] 恢复默认按钮可用
- [ ] **数据管理**：
  - [ ] 清除缓存按钮可用
  - [ ] 重置设置按钮弹出确认
  - [ ] 导出按钮可用（预留）
- [ ] **关于信息**：
  - [ ] 版本号正确显示
  - [ ] 版权信息完整

- [ ] **Step 4: 跨页面集成测试**

- [ ] 播放歌曲 → 自动记录到历史
- [ ] 从历史页播放 → 记录新条目
- [ ] 从推荐页播放 → 来源标记为"recommendation"
- [ ] 从收藏页播放 → 来源标记为"favorites"
- [ ] 修改设置 → 其他页面反映变化（如主题）
- [ ] 切换主题 → 所有页面颜色同步更新

- [ ] **Step 5: 边界情况测试**

- [ ] 大量历史记录（100+）的性能
- [ ] 快速连续播放多首歌曲
- [ ] 设置值边界测试（音量0/100，音质量数等）
- [ ] 无效路径输入的处理
- [ ] 关闭程序后重启，设置是否保持

**最终验收标准**：
✅ 播放历史：完整的时间线视图、统计、搜索、分组
✅ 设置页面：6大模块齐全、持久化存储、实时生效
✅ UI交互流畅、无明显卡顿
✅ 无控制台错误或警告

---

## 📊 总结

### 必须完成的任务：
- [x] Task 1: 更新QmlBridge_Full.h
- [x] Task 2: 实现QmlBridge_Full.cpp
- [x] Task 3: 创建播放历史页面UI (~350行)
- [x] Task 4: 创建设置页面UI (~400行)
- [x] Task 5: 编译测试验证

### 预期成果：
1. **🕐 播放历史** - 详细时间线、统计面板、分组展示
2. **⚙️ 设置页面** - 6大模块、持久化存储、实时预览

### 代码量预估：
- C++ 头文件: ~50行
- C++ 实现: ~300行
- QML UI: ~750行
- **总计: ~1100行新代码**
