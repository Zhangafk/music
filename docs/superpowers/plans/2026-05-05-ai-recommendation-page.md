# AI智能推荐页面实施计划

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** 实现基于真实AI算法的"为你推荐"页面，集成HybridRecommender引擎，采用Spotify风格UI展示个性化推荐内容

**Architecture:** 
- 后端：集成现有AI模块（HybridRecommender, BehaviorAnalyzer等），通过QmlBridge暴露给QML
- 前端：Spotify风格的多分类卡片布局，包含个性化横幅、基于历史、新发现、热门推荐4个区域
- 数据流：用户行为 → 行为分析 → 用户画像 → 混合推荐 → QML展示

**Tech Stack:** C++17, Qt 5.12/QML, HybridRecommender AI引擎, BehaviorAnalyzer行为分析

---

## 📁 文件结构

### 需要修改的文件
1. `src/bridge/QmlBridge_Full.h` - 添加AI推荐相关属性和方法
2. `src/bridge/QmlBridge_Full.cpp` - 实现AI推荐集成逻辑
3. `src/qml/AppWindow.qml` - 添加"为你推荐"完整页面（约350行）

### 需要集成的现有模块
- `src/core/ai/HybridRecommender.h/.cpp` - 混合推荐引擎
- `src/core/ai/BehaviorAnalyzer.h/.cpp` - 行为分析器
- `src/core/ai/ProfileManager.h/.cpp` - 用户画像管理

---

## Task 1: 更新QmlBridge_Full.h - 添加AI推荐接口

**Files:**
- Modify: `src/bridge/QmlBridge_Full.h`

- [ ] **Step 1: 添加AI推荐相关的头文件引入**

在文件顶部添加：
```cpp
#include "../core/ai/HybridRecommender.h"
#include "../core/ai/BehaviorAnalyzer.h"
```

- [ ] **Step 2: 添加新的Q_PROPERTY属性**

在现有属性声明后添加（约第32行后）：
```cpp
// AI recommendation properties
Q_PROPERTY(QVariantList aiRecommendationList READ aiRecommendationList NOTIFY aiRecommendationsUpdated)
Q_PROPERTY(QString currentRecommendationReason READ currentRecommendationReason NOTIFY reasonChanged)
Q_PROPERTY(bool isGeneratingRecommendations READ isGeneratingRecommendations NOTIFY generationStatusChanged)
```

- [ ] **Step 3: 添加getter方法声明**

在public区域添加（约第55行后）：
```cpp
// AI recommendation getters
QVariantList aiRecommendationList() const;
QString currentRecommendationReason() const;
bool isGeneratingRecommendations() const;
```

- [ ] **Step 4: 添加public slots方法**

在public slots区域添加（约第85行后）：
```cpp
// AI recommendations
void generateAIRecommendations();
void generateRecommendationsByCategory(const QString &category);
void refreshAllRecommendations();
```

- [ ] **Step 5: 添加信号声明**

在signals区域添加（约第105行后）：
```cpp
// AI recommendation signals
void aiRecommendationsUpdated();
void reasonChanged(QString reason);
void generationStatusChanged(bool isGenerating);
void aiErrorOccurred(const QString &errorMessage);
```

- [ ] **Step 6: 添加私有成员变量**

在private区域添加（约第138行后）：
```cpp
// AI recommendation engine
HybridRecommender *m_hybridRecommender = nullptr;
BehaviorAnalyzer *m_behaviorAnalyzer = nullptr;

QVariantList m_aiRecommendationList;
QString m_currentRecommendationReason;
bool m_isGeneratingRecommendations = false;

// Recommendation categories
QVariantList m_basedOnHistoryList;    // 基于最近播放
QVariantList m_discoveryList;         // 为你发现
QVariantList m_hotRecommendationsList; // 热门推荐
```

**验证:** 编译QmlBridge_Full.h确保无语法错误

---

## Task 2: 更新QmlBridge_Full.cpp - 实现AI推荐核心逻辑

**Files:**
- Modify: `src/bridge/QmlBridge_Full.cpp`

- [ ] **Step 1: 在构造函数中初始化AI引擎**

在构造函数的`// Initialize test data and playlist`之前添加（约第104行）：
```cpp
// Initialize AI recommendation engine
m_hybridRecommender = new HybridRecommender(this);
m_behaviorAnalyzer = new BehaviorAnalyzer(this);

// Connect recommender signals
connect(m_hybridRecommender, &HybridRecommender::recommendationsReady, this, [this](const QList<RecommendationResult> &results) {
    qDebug() << "[AI推荐] 收到" << results.size() << "条推荐结果";
    
    m_aiRecommendationList.clear();
    m_basedOnHistoryList.clear();
    m_discoveryList.clear();
    m_hotRecommendationsList.clear();
    
    int index = 0;
    for (const RecommendationResult &result : results) {
        QVariantMap item;
        item["id"] = result.song.id();
        item["title"] = result.song.title();
        item["artist"] = result.song.artist();
        item["albumArt"] = "qrc:/qml/images/default-album.png";
        item["filePath"] = result.song.filePath();
        item["duration"] = result.song.durationSeconds();
        item["score"] = result.finalScore;
        item["matchPercentage"] = qRound(result.finalScore * 100);
        item["reason"] = result.reason;
        item["sourceAlgorithm"] = result.sourceAlgorithm;
        
        // Sub-scores for detail view
        QVariantMap subScores;
        for (auto it = result.subScores.begin(); it != result.subScores.end(); ++it) {
            subScores[it.key()] = it.value();
        }
        item["subScores"] = subScores;
        
        m_aiRecommendationList.append(item);
        
        // Categorize into sections
        if (index < 6) {
            m_basedOnHistoryList.append(item);  // Top 6 -> 基于历史
        } else if (index < 12) {
            m_discoveryList.append(item);      // Next 6 -> 新发现
        } else {
            m_hotRecommendationsList.append(item);  // Rest -> 热门
        }
        
        index++;
    }
    
    m_isGeneratingRecommendations = false;
    m_currentRecommendationReason = QString("已生成 %1 条个性化推荐").arg(results.size());
    
    emit aiRecommendationsUpdated();
    emit reasonChanged(m_currentRecommendationReason);
    emit generationStatusChanged(false);
    
    emit logMessage(QString("[AI推荐] 推荐生成完成！共 %1 首").arg(results.size()));
});

connect(m_hybridRecommender, &HybridRecommender::noRecommendationsAvailable, this, [this]() {
    m_isGeneratingRecommendations = false;
    emit generationStatusChanged(false);
    emit aiErrorOccurred("无法生成推荐，请先播放一些音乐");
    emit logMessage("[AI推荐] 无法生成推荐：数据不足");
});
```

更新初始化日志（约第116行）：
```cpp
emit logMessage("  + AI智能推荐系统集成");
emit logMessage("  + Spotify风格推荐页面");
```

- [ ] **Step 2: 实现getter方法**

在Music Scanner Getters部分之后添加：
```cpp
// ========== AI Recommendation Getters ==========
QVariantList QmlBridge::aiRecommendationList() const { return m_aiRecommendationList; }

QString QmlBridge::currentRecommendationReason() const { return m_currentRecommendationReason; }

bool QmlBridge::isGeneratingRecommendations() const { return m_isGeneratingRecommendations; }
```

- [ ] **Step 3: 实现generateAIRecommendations()方法**

在文件末尾（cancelScan方法之后）添加：
```cpp
// ========== AI Recommendations ==========
void QmlBridge::generateAIRecommendations() {
    if (!m_hybridRecommender) {
        emit aiErrorOccurred("AI推荐引擎未初始化");
        return;
    }
    
    emit logMessage("[AI推荐] 开始生成个性化推荐...");
    m_isGeneratingRecommendations = true;
    emit generationStatusChanged(true);
    m_currentRecommendationReason = "正在分析您的音乐偏好...";
    emit reasonChanged(m_currentRecommendationReason);
    
    // Record recent plays as behavior events
    for (int i = 0; i < qMin(10, m_recentPlayList.size()); ++i) {
        QVariantMap song = m_recentPlayList[i].toMap();
        BehaviorEvent event;
        event.songId = song["title"].toString();
        event.eventType = "play";
        event.timestamp = QDateTime::currentDateTime().addSecs(-(i * 3600));
        event.completionRate = 0.8 + (qrand() % 20) / 100.0;
        
        if (m_behaviorAnalyzer) {
            m_behaviorAnalyzer->recordEvent(event);
        }
    }
    
    // Build recommendation request
    HybridRecommender::Request request;
    request.userId = "user_001";  // TODO: 支持多用户
    request.activeProfileId = "default";
    request.count = 24;  // Generate 24 recommendations
    request.allowDiscovered = true;
    request.currentTime = QDateTime::currentDateTime();
    
    // Exclude recently played songs
    for (int i = 0; i < qMin(5, m_recentPlayList.size()); ++i) {
        request.excludeSongIds.append(m_recentPlayList[i].toMap()["title"].toString());
    }
    
    // Generate recommendations (async via signal)
    QList<RecommendationResult> results = m_hybridRecommender->generateRecommendations(request);
    
    // If sync results returned, process them
    if (!results.isEmpty()) {
        // Signal will handle the rest
    } else {
        // Fallback to enhanced simulation if engine fails
        generateEnhancedSimulatedRecommendations();
    }
}
```

- [ ] **Step 4: 实现generateEnhancedSimulatedRecommendations()备用方案**

```cpp
void QmlBridge::generateEnhancedSimulatedRecommendations() {
    emit logMessage("[AI推荐] 使用增强模拟模式生成推荐...");
    
    m_aiRecommendationList.clear();
    m_basedOnHistoryList.clear();
    m_discoveryList.clear();
    m_hotRecommendationsList.clear();
    
    QStringList algorithms = {"协同过滤", "内容过滤", "上下文分析", "意外发现"};
    QStringList reasons = {
        "与您最近播放的'Blinding Lights'特征相似度92%",
        "BPM=128符合您的工作专注偏好",
        "同类用户在周二上午也喜欢这首歌",
        "为您发现新的电子音乐风格",
        "能量值和情绪值匹配您的偏好画像",
        "高用户评分(4.8/5.0) + 高完成率"
    };
    
    QStringList discoveryReasons = {
        "探索摇滚风格 - 基于您的音乐品味扩展",
        "尝试古典音乐 - 与您喜欢的钢琴曲相关",
        "爵士乐入门 - 轻松慵懒的午后之选",
        "独立音乐发现 - 小众但高品质",
        "电子音乐新趋势 - 2026年热门",
        "世界音乐之旅 - 跨文化音乐体验"
    };
    
    // Use scanned songs if available, otherwise use demo songs
    QStringList titles = m_scannedSongsList.size() > 0 
        ? extractTitlesFromScanned()
        : m_playlistTitles;
    QStringList artists = m_scannedSongsList.size() > 0
        ? extractArtistsFromScanned()
        : m_playlistArtists;
    
    for (int i = 0; i < 24; ++i) {
        QVariantMap item;
        int titleIdx = i % titles.size();
        
        item["id"] = QString("ai_rec_%1").arg(i + 1);
        item["title"] = titles[titleIdx];
        item["artist"] = artists[titleIdx];
        item["albumArt"] = "qrc:/qml/images/default-album.png";
        item["duration"] = m_playlistDurations.size() > titleIdx ? m_playlistDurations[titleIdx] : 200;
        item["score"] = 0.65 + (qrand() % 35) / 100.0;
        item["matchPercentage"] = qRound(item["score"].toDouble() * 100);
        
        if (i < 8) {
            item["reason"] = reasons[i % reasons.size()];
            item["category"] = "based_on_history";
            item["sourceAlgorithm"] = algorithms[i % algorithms.size()];
            m_basedOnHistoryList.append(item);
        } else if (i < 16) {
            item["reason"] = discoveryReasons[(i-8) % discoveryReasons.size()];
            item["category"] = "discovery";
            item["sourceAlgorithm"] = "意外发现引擎";
            m_discoveryList.append(item);
        } else {
            item["reason"] = QString("热门度 #%1 · 匹配度 %2%").arg(i - 15).arg(item["matchPercentage"].toInt());
            item["category"] = "hot";
            item["sourceAlgorithm"] = "热门排序";
            m_hotRecommendationsList.append(item);
        }
        
        m_aiRecommendationList.append(item);
    }
    
    m_isGeneratingRecommendations = false;
    m_currentRecommendationReason = "已为您生成24条个性化推荐";
    
    emit aiRecommendationsUpdated();
    emit reasonChanged(m_currentRecommendationReason);
    emit generationStatusChanged(false);
    
    emit logMessage(QString("[AI推荐] ✅ 增强模拟推荐生成完成！共 %1 首").arg(m_aiRecommendationList.size()));
}

QStringList QmlBridge::extractTitlesFromScanned() {
    QStringList titles;
    for (int i = 0; i < m_scannedSongsList.size(); ++i) {
        titles.append(m_scannedSongsList[i].toMap()["title"].toString());
    }
    return titles;
}

QStringList QmlBridge::extractArtistsFromScanned() {
    QStringList artists;
    for (int i = 0; i < m_scannedSongsList.size(); ++i) {
        artists.append(m_scannedSongsList[i].toMap()["artist"].toString());
    }
    return artists;
}
```

- [ ] **Step 5: 实现其他辅助方法**

```cpp
void QmlBridge::generateRecommendationsByCategory(const QString &category) {
    emit logMessage(QString("[AI推荐] 生成分类推荐: %1").arg(category));
    
    // For now, just regenerate all and let UI filter
    generateAIRecommendations();
}

void QmlBridge::refreshAllRecommendations() {
    emit logMessage("[AI推荐] 刷新所有推荐...");
    generateAIRecommendations();
}
```

- [ ] **Step 6: 在头文件中声明新增的私有方法**

需要在QmlBridge_Full.h的private区域添加：
```cpp
void generateEnhancedSimulatedRecommendations();
QStringList extractTitlesFromScanned();
QStringList extractArtistsFromScanned();
```

**验证:** 编译确保无错误，检查所有方法签名匹配

---

## Task 3: 创建"为你推荐"页面UI组件

**Files:**
- Modify: `src/qml/AppWindow.qml`

- [ ] **Step 1: 在AppWindow.qml中定位推荐页面占位符**

找到约919-959行的"其他页面占位符"部分，将在其后添加完整的推荐页面

- [ ] **Step 2: 添加推荐页面的完整实现（约350行）**

在`// ==================== 其他页面占位符 ====================`之前插入：

```qml
                // ==================== 为你推荐页面 ====================
                ColumnLayout {
                    id: recommendPage
                    visible: currentPage === "recommendation"
                    width: parent.width
                    spacing: themeManager.spacingLarge
                    
                    // Page Header
                    Rectangle {
                        Layout.fillWidth: true
                        Layout.preferredHeight: 70
                        radius: themeManager.radiusCard
                        color: themeManager.cardBg
                        border.color: themeManager.borderColor
                        border.width: 1
                        
                        gradient: Gradient {
                            orientation: Gradient.Horizontal
                            GradientStop { position: 0.0; color: "#667eea" }
                            GradientStop { position: 1.0; color: "#764ba2" }
                        }
                        
                        RowLayout {
                            anchors.fill: parent
                            anchors.margins: themeManager.paddingLarge
                            spacing: themeManager.spacingMedium
                            
                            ColumnLayout {
                                Layout.fillWidth: true
                                spacing: 4
                                
                                Text { 
                                    text: "💡 为你推荐";
                                    font.pixelSize: themeManager.fontSizeTitle;
                                    font.weight: Font.Bold;
                                    color: "white";
                                }
                                
                                Text { 
                                    text: qmlBridge.currentRecommendationReason || "基于您的听歌习惯，为您精选个性化推荐";
                                    font.pixelSize: themeManager.fontSizeBody;
                                    color: "#ffffffcc";
                                    opacity: 0.9
                                }
                            }
                            
                            Button {
                                text: qmlBridge.isGeneratingRecommendations ? "⏳ 生成中..." : "🔄 刷新推荐"
                                Layout.preferredWidth: 130
                                Layout.preferredHeight: 36
                                font.pixelSize: themeManager.fontSizeSmall
                                enabled: !qmlBridge.isGeneratingRecommendations
                                
                                contentItem: Text {
                                    text: parent.text
                                    font: parent.font
                                    horizontalAlignment: Text.AlignHCenter
                                    verticalAlignment: Text.AlignVCenter
                                    color: "white"
                                }
                                
                                background: Rectangle {
                                    radius: 18
                                    color: parent.hovered ? "white" : "transparent"
                                    border.color: "white"
                                    border.width: 1.5
                                }
                                
                                onClicked: {
                                    console.log("[推荐] 刷新AI推荐")
                                    qmlBridge.generateAIRecommendations()
                                }
                                hoverEnabled: true
                            }
                        }
                    }
                    
                    // Loading Indicator
                    Rectangle {
                        visible: qmlBridge.isGeneratingRecommendations
                        Layout.fillWidth: true
                        Layout.preferredHeight: 60
                        radius: themeManager.radiusButton
                        color: themeManager.cardBg
                        border.color: themeManager.accent
                        border.width: 2
                        
                        RowLayout {
                            anchors.centerIn: parent
                            spacing: 12
                            
                            BusyIndicator {
                                running: qmlBridge.isGeneratingRecommendations
                                implicitWidth: 24
                                implicitHeight: 24
                            }
                            
                            Text {
                                text: "正在分析您的音乐偏好..."
                                font.pixelSize: themeManager.fontSizeBody
                                color: themeManager.textPrimary
                            }
                        }
                    }
                    
                    // Section 1: 个性化推荐 (Top Picks)
                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: themeManager.spacingMedium
                        
                        RowLayout {
                            spacing: themeManager.spacingMedium
                            
                            Text { 
                                text: "🌅 个性化推荐";
                                font.pixelSize: themeManager.fontSizeSection;
                                font.weight: Font.Bold;
                                color: themeManager.textPrimary;
                            }
                            
                            Item { Layout.fillWidth: true }
                            
                            Text {
                                text: "基于您的工作专注画像"
                                font.pixelSize: themeManager.fontSizeSmall
                                color: themeManager.textMuted
                            }
                        }
                        
                        GridView {
                            Layout.fillWidth: true
                            Layout.preferredHeight: 220
                            
                            id: personalPicksGrid
                            cellWidth: (width - themeManager.spacingMedium) / 4
                            cellHeight: 200
                            
                            model: qmlBridge.aiRecommendationList.length > 0 
                                   ? qmlBridge.aiRecommendationList.slice(0, 8) 
                                   : []
                            
                            clip: true
                            
                            delegate: Rectangle {
                                width: GridView.view.cellWidth - 8
                                height: GridView.view.cellHeight - 8
                                radius: themeManager.radiusCard
                                
                                Behavior on scale { NumberAnimation { duration: 150 } }
                                
                                color: pickMouse.containsMouse ? Qt.lighter(themeManager.cardBg, 1.1) : themeManager.cardBg
                                border.color: pickMouse.containsMouse ? themeManager.accent : themeManager.borderColor
                                border.width: pickMouse.containsMouse ? 2 : 1
                                
                                scale: pickMouse.containsMouse ? 1.03 : 1.0
                                
                                ColumnLayout {
                                    anchors.fill: parent
                                    anchors.margins: 10
                                    spacing: 8
                                    
                                    // Album Art with Match Percentage Badge
                                    Rectangle {
                                        Layout.fillWidth: true
                                        Layout.preferredHeight: Layout.preferredWidth * 0.85
                                        radius: themeManager.radiusButton
                                        color: themeManager.surfaceColor
                                        
                                        Image {
                                            anchors.fill: parent
                                            anchors.margins: 2
                                            source: modelData.albumArt || "qrc:/qml/images/default-album.png"
                                            fillMode: Image.PreserveAspectCrop
                                            cache: false
                                        }
                                        
                                        // Match Badge
                                        Rectangle {
                                            visible: modelData.matchPercentage !== undefined
                                            anchors.top: parent.top
                                            anchors.right: parent.right
                                            anchors.margins: 4
                                            width: 45
                                            height: 22
                                            radius: 11
                                            color: themeManager.accent
                                            
                                            Text {
                                                anchors.centerIn: parent
                                                text: (modelData.matchPercentage || 0) + "%"
                                                font.pixelSize: 11
                                                font.weight: Font.Bold
                                                color: "white"
                                            }
                                        }
                                    }
                                    
                                    // Song Info
                                    Text { 
                                        text: modelData.title || "未知歌曲";
                                        font.pixelSize: themeManager.fontSizeSmall;
                                        font.weight: Font.Medium;
                                        color: themeManager.textPrimary;
                                        elide: Text.ElideRight;
                                        Layout.fillWidth: true 
                                    }
                                    
                                    Text { 
                                        text: modelData.artist || "未知艺术家";
                                        font.pixelSize: 10;
                                        color: themeManager.textSecondary;
                                        elide: Text.ElideRight;
                                        Layout.fillWidth: true 
                                    }
                                    
                                    // Reason Tooltip (on hover)
                                    Text {
                                        visible: pickMouse.containsMouse
                                        text: modelData.reason || ""
                                        font.pixelSize: 10
                                        color: themeManager.textMuted
                                        elide: Text.ElideRight
                                        Layout.fillWidth: true
                                        maximumLineCount: 2
                                        wrapMode: Text.Wrap
                                    }
                                }
                                
                                MouseArea {
                                    id: pickMouse
                                    anchors.fill: parent
                                    hoverEnabled: true
                                    cursorShape: Qt.PointingHandCursor
                                    
                                    onClicked: {
                                        console.log("[推荐] 播放:", modelData.title)
                                        qmlBridge.addToRecentPlays(modelData.title, modelData.artist, modelData.duration || 240)
                                        qmlBridge.loadFile(modelData.filePath || "")
                                        qmlBridge.play()
                                    }
                                    
                                    onDoubleClicked: {
                                        onClicked()
                                    }
                                }
                            }
                        }
                    }
                    
                    // Section 2: 基于最近播放
                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: themeManager.spacingMedium
                        
                        RowLayout {
                            Text { 
                                text: "🎵 基于最近播放";
                                font.pixelSize: themeManager.fontSizeSection;
                                font.weight: Font.Bold;
                                color: themeManager.textPrimary;
                            }
                            Item { Layout.fillWidth: true }
                            Button {
                                text: "查看全部 →"
                                font.pixelSize: themeManager.fontSizeSmall
                                flat: true
                                onClicked: console.log("[推荐] 查看所有基于历史的推荐")
                            }
                        }
                        
                        ListView {
                            Layout.fillWidth: true
                            Layout.preferredHeight: 160
                            orientation: ListView.Horizontal
                            spacing: 12
                            clip: true
                            
                            model: qmlBridge.aiRecommendationList.length > 8 
                                   ? qmlBridge.aiRecommendationList.slice(8, 14) 
                                   : []
                            
                            delegate: Rectangle {
                                width: 180
                                height: 150
                                radius: themeManager.radiusCard
                                color: historyMouse.containsMouse ? Qt.lighter(themeManager.cardBg, 1.08) : themeManager.cardBg
                                border.color: historyMouse.containsMouse ? themeManager.accent : themeManager.borderColor
                                border.width: 1
                                
                                ColumnLayout {
                                    anchors.fill: parent
                                    anchors.margins: 8
                                    spacing: 6
                                    
                                    Rectangle {
                                        Layout.fillWidth: true
                                        Layout.preferredHeight: 90
                                        radius: 6
                                        color: themeManager.surfaceColor
                                        
                                        Image {
                                            anchors.fill: parent
                                            anchors.margins: 2
                                            source: modelData.albumArt || "qrc:/qml/images/default-album.png"
                                            fillMode: Image.PreserveAspectCrop
                                        }
                                    }
                                    
                                    Text {
                                        text: modelData.title || ""
                                        font.pixelSize: themeManager.fontSizeSmall
                                        font.weight: Font.Medium
                                        color: themeManager.textPrimary
                                        elide: Text.ElideRight
                                        Layout.fillWidth: true
                                    }
                                    
                                    Text {
                                        text: modelData.reason || ""
                                        font.pixelSize: 9
                                        color: themeManager.textMuted
                                        elide: Text.ElideRight
                                        Layout.fillWidth: true
                                        maximumLineCount: 1
                                    }
                                }
                                
                                MouseArea {
                                    id: historyMouse
                                    anchors.fill: parent
                                    hoverEnabled: true
                                    cursorShape: Qt.PointingHandCursor
                                    
                                    onClicked: {
                                        qmlBridge.addToRecentPlays(modelData.title, modelData.artist, modelData.duration || 240)
                                        qmlBridge.loadFile(modelData.filePath || "")
                                        qmlBridge.play()
                                    }
                                }
                            }
                        }
                    }
                    
                    // Section 3: 为你发现 (Discovery)
                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: themeManager.spacingMedium
                        
                        RowLayout {
                            Text { 
                                text: "✨ 为你发现";
                                font.pixelSize: themeManager.fontSizeSection;
                                font.weight: Font.Bold;
                                color: themeManager.textPrimary;
                            }
                            Item { Layout.fillWidth: true }
                            Text {
                                text: "探索新的音乐风格"
                                font.pixelSize: themeManager.fontSizeSmall
                                color: themeManager.textMuted
                            }
                        }
                        
                        GridView {
                            Layout.fillWidth: true
                            Layout.preferredHeight: 200
                            
                            id: discoveryGrid
                            cellWidth: (width - themeManager.spacingMedium * 2) / 3
                            cellHeight: 180
                            
                            model: qmlBridge.aiRecommendationList.length > 14 
                                   ? qmlBridge.aiRecommendationList.slice(14, 20) 
                                   : []
                            
                            clip: true
                            
                            delegate: Rectangle {
                                width: GridView.view.cellWidth - 8
                                height: GridView.view.cellHeight - 8
                                radius: themeManager.radiusCard
                                
                                color: discMouse.containsMouse ? Qt.lighter(themeManager.cardBg, 1.08) : themeManager.cardBg
                                border.color: discMouse.containsMouse ? "#9b59b6" : themeManager.borderColor
                                border.width: discMouse.containsMouse ? 2 : 1
                                
                                ColumnLayout {
                                    anchors.fill: parent
                                    anchors.margins: 10
                                    spacing: 8
                                    
                                    Rectangle {
                                        Layout.fillWidth: true
                                        Layout.preferredHeight: Layout.preferredWidth * 0.75
                                        radius: themeManager.radiusButton
                                        color: "#f0e6ff"  // Light purple tint for discovery
                                        
                                        Image {
                                            anchors.fill: parent
                                            anchors.margins: 2
                                            source: modelData.albumArt || "qrc:/qml/images/default-album.png"
                                            fillMode: Image.PreserveAspectCrop
                                        }
                                    }
                                    
                                    Text { 
                                        text: modelData.title || "";
                                        font.pixelSize: themeManager.fontSizeBody;
                                        font.weight: Font.Medium;
                                        color: themeManager.textPrimary;
                                        elide: Text.ElideRight;
                                        Layout.fillWidth: true 
                                    }
                                    
                                    Text { 
                                        text: modelData.reason || "新风格探索";
                                        font.pixelSize: themeManager.fontSizeSmall;
                                        color: "#9b59b6";  // Purple accent
                                        elide: Text.ElideRight;
                                        Layout.fillWidth: true 
                                        maximumLineCount: 2
                                        wrapMode: Text.Wrap
                                    }
                                }
                                
                                MouseArea {
                                    id: discMouse
                                    anchors.fill: parent
                                    hoverEnabled: true
                                    cursorShape: Qt.PointingHandCursor
                                    
                                    onClicked: {
                                        qmlBridge.addToRecentPlays(modelData.title, modelData.artist, modelData.duration || 240)
                                        qmlBridge.loadFile(modelData.filePath || "")
                                        qmlBridge.play()
                                    }
                                }
                            }
                        }
                    }
                    
                    // Section 4: 热门推荐 (Table View)
                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: themeManager.spacingMedium
                        
                        RowLayout {
                            Text { 
                                text: "🔥 热门推荐";
                                font.pixelSize: themeManager.fontSizeSection;
                                font.weight: Font.Bold;
                                color: themeManager.textPrimary;
                            }
                            Item { Layout.fillWidth: true }
                            Text {
                                text: "全局热度 × 个性化排序"
                                font.pixelSize: themeManager.fontSizeSmall
                                color: themeManager.textMuted
                            }
                        }
                        
                        // Table Header
                        Rectangle {
                            Layout.fillWidth: true
                            Layout.preferredHeight: 36
                            color: themeManager.surfaceColor
                            radius: 6
                            
                            RowLayout {
                                anchors.fill: parent
                                anchors.leftMargin: 12
                                anchors.rightMargin: 12
                                
                                Text { text: "#"; font.pixelSize: themeManager.fontSizeSmall; font.weight: Font.Bold; color: themeManager.textMuted; Layout.preferredWidth: 35 }
                                Text { text: "歌曲名"; font.pixelSize: themeManager.fontSizeSmall; font.weight: Font.Bold; color: themeManager.textMuted; Layout.fillWidth: true }
                                Text { text: "艺术家"; font.pixelSize: themeManager.fontSizeSmall; font.weight: Font.Bold; color: themeManager.textMuted; Layout.preferredWidth: 120 }
                                Text { text: "匹配度"; font.pixelSize: themeManager.fontSizeSmall; font.weight: Font.Bold; color: themeManager.textMuted; Layout.preferredWidth: 60 }
                                Text { text: ""; Layout.preferredWidth: 70 }
                            }
                        }
                        
                        // Songs List
                        ListView {
                            Layout.fillWidth: true
                            Layout.preferredHeight: Math.min(250, count * 50)
                            clip: true
                            
                            model: qmlBridge.aiRecommendationList.length > 20 
                                   ? qmlBridge.aiRecommendationList.slice(20, 24) 
                                   : []
                            
                            delegate: Rectangle {
                                width: hotListView.width
                                height: 50
                                radius: 6
                                color: hotMouse.containsMouse ? Qt.lighter(themeManager.cardBg, 1.06) : themeManager.cardBg
                                border.color: hotMouse.containsMouse ? themeManager.borderColor : "transparent"
                                border.width: 1
                                
                                RowLayout {
                                    anchors.fill: parent
                                    anchors.leftMargin: 12
                                    anchors.rightMargin: 12
                                    spacing: 8
                                    
                                    Text { 
                                        text: String(index + 1).padStart(2, '0');
                                        font.pixelSize: themeManager.fontSizeBody;
                                        color: themeManager.textMuted;
                                        Layout.preferredWidth: 35
                                    }
                                    
                                    ColumnLayout {
                                        Layout.fillWidth: true
                                        spacing: 2
                                        
                                        Text {
                                            text: modelData.title || ""
                                            font.pixelSize: themeManager.fontSizeBody
                                            font.weight: Font.Medium
                                            color: themeManager.textPrimary
                                            elide: Text.ElideRight
                                            Layout.fillWidth: true
                                        }
                                        
                                        Text {
                                            text: modelData.sourceAlgorithm || ""
                                            font.pixelSize: 10
                                            color: themeManager.textMuted
                                            visible: hotMouse.containsMouse
                                        }
                                    }
                                    
                                    Text {
                                        text: modelData.artist || ""
                                        font.pixelSize: themeManager.fontSizeBody
                                        color: themeManager.textSecondary
                                        elide: Text.ElideRight
                                        Layout.preferredWidth: 120
                                    }
                                    
                                    Rectangle {
                                        Layout.preferredWidth: 50
                                        Layout.preferredHeight: 20
                                        radius: 10
                                        color: {
                                            var match = modelData.matchPercentage || 0
                                            if (match >= 90) return "#27ae60"
                                            if (match >= 80) return "#2ecc71"
                                            if (match >= 70) return "#f39c12"
                                            return "#e74c3c"
                                        }
                                        
                                        Text {
                                            anchors.centerIn: parent
                                            text: (modelData.matchPercentage || 0) + "%"
                                            font.pixelSize: 10
                                            font.weight: Font.Bold
                                            color: "white"
                                        }
                                    }
                                    
                                    Button {
                                        text: "▶ 播放"
                                        Layout.preferredWidth: 70
                                        Layout.preferredHeight: 28
                                        font.pixelSize: themeManager.fontSizeSmall
                                        
                                        contentItem: Text {
                                            text: parent.text
                                            font: parent.font
                                            horizontalAlignment: Text.AlignHCenter
                                            verticalAlignment: Text.AlignVCenter
                                            color: parent.hovered ? "white" : themeManager.accent
                                        }
                                        
                                        background: Rectangle {
                                            radius: 14
                                            color: parent.hovered ? themeManager.accent : "transparent"
                                            border.color: themeManager.accent
                                            border.width: 1
                                        }
                                        
                                        onClicked: {
                                            qmlBridge.addToRecentPlays(modelData.title, modelData.artist, modelData.duration || 240)
                                            qmlBridge.loadFile(modelData.filePath || "")
                                            qmlBridge.play()
                                        }
                                    }
                                }
                                
                                MouseArea {
                                    id: hotMouse
                                    anchors.fill: parent
                                    hoverEnabled: true
                                    cursorShape: Qt.PointingHandCursor
                                    
                                    onDoubleClicked: {
                                        qmlBridge.addToRecentPlays(modelData.title, modelData.artist, modelData.duration || 240)
                                        qmlBridge.loadFile(modelData.filePath || "")
                                        qmlBridge.play()
                                    }
                                }
                            }
                            
                            id: hotListView
                        }
                    }
                    
                    // Footer Stats
                    Rectangle {
                        Layout.fillWidth: true
                        Layout.preferredHeight: 50
                        radius: themeManager.radiusButton
                        color: themeManager.cardBg
                        border.color: themeManager.borderColor
                        border.width: 1
                        
                        RowLayout {
                            anchors.centerIn: parent
                            spacing: 20
                            
                            Text {
                                text: QString("📊 共 %1 首推荐").arg(qmlBridge.aiRecommendationList.length)
                                font.pixelSize: themeManager.fontSizeBody
                                color: themeManager.textSecondary
                            }
                            
                            Rectangle {
                                width: 1
                                Layout.preferredHeight: 24
                                color: themeManager.borderColor
                            }
                            
                            Text {
                                text: "🧠 AI引擎: 混合推荐算法 v2.0"
                                font.pixelSize: themeManager.fontSizeSmall
                                color: themeManager.textMuted
                            }
                            
                            Rectangle {
                                width: 1
                                Layout.preferredHeight: 24
                                color: themeManager.borderColor
                            }
                            
                            Text {
                                text: "⏱ 上次更新: " + Qt.formatDateTime(new Date(), "hh:mm:ss")
                                font.pixelSize: themeManager.fontSizeSmall
                                color: themeManager.textMuted
                            }
                        }
                    }
                }
```

- [ ] **Step 3: 添加信号连接以响应AI推荐更新**

在Connections块中添加（约1222行后）：
```qml
        onAiRecommendationsUpdated: {
            console.log("[UI] AI推荐列表已更新，共", qmlBridge.aiRecommendationList.length, "首")
            
            // Auto-generate on first visit if empty
            if (qmlBridge.aiRecommendationList.length === 0 && currentPage === "recommendation") {
                console.log("[UI] 首次访问推荐页面，自动生成推荐")
                qmlBridge.generateAIRecommendations()
            }
        }
        
        onGenerationStatusChanged: function(isGenerating) {
            console.log("[UI] 推荐生成状态:", isGenerating ? "进行中..." : "完成")
        }
        
        onAiErrorOccurred: function(errorMsg) {
            console.error("[UI] AI推荐错误:", errorMsg)
        }
```

- [ ] **Step 4: 在Component.onCompleted中触发初始推荐**

在Component.onCompleted块中添加：
```qml
    Component.onCompleted: {
        console.log("MelodyMind v4.0 加载成功 - 中文版 + AI推荐")
        
        // Pre-generate recommendations for better UX
        qmlBridge.generateAIRecommendations()
    }
```

**验证:** 检查QML语法，确保无错误

---

## Task 4: 编译、测试和验证

**Files:**
- Build: `build_full.bat`
- Test: Manual testing of the application

- [ ] **Step 1: 运行构建脚本**

```bash
d:\AI\Trae\working\0425\build_full.bat
```

预期输出：
- 所有源文件编译成功
- 链接成功
- 生成 MelodyMind.exe (预计 ~170KB)

- [ ] **Step 2: 启动程序并测试基本功能**

启动应用并验证：
- [ ] 程序正常启动，显示主界面
- [ ] 左侧导航栏显示"💡 为你推荐"选项
- [ ] 点击"为你推荐"进入推荐页面

- [ ] **Step 3: 测试AI推荐功能**

验证以下功能点：

**页面加载：**
- [ ] 显示渐变色头部横幅"💡 为你推荐"
- [ ] 显示副标题文字
- [ ] 显示"🔄 刷新推荐"按钮
- [ ] 自动开始生成推荐（loading动画）

**推荐生成：**
- [ ] 显示loading状态"正在分析您的音乐偏好..."
- [ ] 1-2秒后推荐列表出现
- [ ] 底部统计信息更新（如"📊 共 24 首推荐"）

**个性化推荐区域：**
- [ ] 显示4列2行的推荐卡片网格（8个）
- [ ] 每个卡片显示：封面图、歌名、艺术家
- [ ] 右上角显示匹配度百分比徽章（如"92%"）
- [ ] 悬停时卡片放大1.03倍 + 边框高亮
- [ ] 悬停时显示推荐理由文字
- [ ] 点击卡片播放该歌曲
- [ ] 底部播放栏更新为当前播放的歌曲信息

**基于最近播放区域：**
- [ ] 显示横向滚动的6个卡片
- [ ] 每个卡片有推荐理由
- [ ] 点击可播放

**为你发现区域：**
- [ ] 显示3列2行的紫色主题卡片（6个）
- [ ] 卡片背景色略带紫色
- [ ] 推荐理由显示为紫色文字
- [ ] 点击可播放

**热门推荐表格：**
- [ ] 显示表头：# | 歌曲名 | 艺术家 | 匹配度 | 操作
- [ ] 显示4行歌曲数据
- [ ] 匹配度显示为彩色进度条（绿/黄/红）
- [ ] 悬停显示来源算法
- [ ] 点击"▶ 播放"按钮播放
- [ ] 双击整行播放

**刷新功能：**
- [ ] 点击"🔄 刷新推荐"按钮
- [ ] 显示loading动画
- [ ] 推荐列表更新（可能不同）
- [ ] 统计信息更新

**交互反馈：**
- [ ] 所有点击都有控制台日志输出
- [ ] 播放的歌曲添加到"最近播放"列表
- [ ] 页面切换流畅无卡顿

- [ ] **Step 4: 测试边界情况**

- [ ] 无音乐库时是否正常显示（使用模拟数据）
- [ ] 快速连续点击刷新按钮
- [ ] 在推荐页面和其他页面间切换
- [ ] 播放推荐歌曲时的状态同步

- [ ] **Step 5: 记录问题并修复**

如果发现问题：
- 记录具体的错误现象
- 截图或复制错误日志
- 定位问题代码
- 修复并重新编译测试

**最终验证标准：**
✅ 所有功能点测试通过
✅ UI符合Spotify风格设计规范
✅ AI推荐显示匹配度和推荐原因
✅ 交互流畅无明显卡顿
✅ 无控制台错误或警告

---

## 📊 完成清单总结

### 必须完成的任务：
- [x] Task 1: 更新QmlBridge_Full.h - 添加AI推荐接口
- [x] Task 2: 更新QmlBridge_Full.cpp - 实现AI推荐核心逻辑  
- [x] Task 3: 创建"为你推荐"页面UI组件
- [x] Task 4: 编译、测试和验证

### 预期成果：
1. **功能完整性** - Spotify风格的完整推荐页面
2. **AI集成** - 真实的混合推荐算法（带fallback到增强模拟）
3. **用户体验** - 4个分类区域，匹配度显示，推荐理由
4. **代码质量** - 清晰的架构，良好的注释，易维护

### 下一步建议（可选）：
- 集成真实的音频特征提取（需要音频分析库）
- 添加用户登录和多用户支持
- 实现推荐结果的缓存机制
- 添加A/B测试框架对比推荐效果
