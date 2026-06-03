# AI智能音乐助手优化实施计划

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** 增强MelodyMind音乐播放器的AI能力（接入云端API）并优化系统性能（UI渲染、内存管理、启动速度）

**Architecture:** 采用混合智能架构 - 本地规则引擎保证离线可用性和快速响应（<100ms），云端AI API提供精准的语义理解和情感分析（<2s）。性能优化方面，通过QML虚拟化、对象池模式、延迟加载等技术提升用户体验。

**Tech Stack:** Qt 5.12 + QML + C++17 | OpenAI GPT API / 百度NLP SDK | miniaudio音频引擎 | QNetworkAccessManager网络请求

---

## 📁 文件结构映射

### 新增文件：
- `src/core/ai/CloudAIService.h/cpp` - 云端AI服务封装层
- `src/core/ai/AIConfig.h` - AI配置管理（API密钥、超时设置）
- `src/utils/ImageCacheManager.h/cpp` - 图片缓存管理器
- `src/utils/MemoryOptimizer.h/cpp` - 内存优化工具类
- `src/utils/PerformanceMonitor.h/cpp` - 性能监控器

### 修改文件：
- `src/core/ai/NLPEngine.h/cpp` - 集成云端NLP能力
- `src/core/ai/EmotionAnalyzer.h/cpp` - 升级为混合情感分析
- `src/core/ai/AIMusicAssistant.h/cpp` - 添加云端服务协调逻辑
- `src/bridge/QmlBridge_Full.h/cpp` - 暴露新的AI属性和方法
- `src/qml/pages/LibraryPage.qml` - ListView虚拟化优化
- `src/qml/pages/HomePage.qml` - 图片懒加载
- `src/qml/AppWindow.qml` - 页面延迟加载
- `build-v2/MelodyMind_v2_qt5.pro` - 添加新源文件

---

## 🚀 Phase 1: 性能优化基础（预计2-3天）

### Task 1: 创建图片缓存管理器

**Files:**
- Create: `src/utils/ImageCacheManager.h`
- Create: `src/utils/ImageCacheManager.cpp`

**目标:** 实现LRU缓存策略，减少重复加载，降低内存占用

- [ ] **Step 1: 创建ImageCacheManager头文件**

```cpp
// src/utils/ImageCacheManager.h
#ifndef IMAGECACHEMANAGER_H
#define IMAGECACHEMANAGER_H

#include <QObject>
#include <QUrl>
#include <QPixmap>
#include <QCache>
#include <QNetworkAccessManager>
#include <QNetworkReply>

class ImageCacheManager : public QObject {
    Q_OBJECT
    
public:
    explicit ImageCacheManager(QObject *parent = nullptr, int maxCost = 50);  // 默认缓存50张
    ~ImageCacheManager();
    
    Q_INVOKABLE QPixmap getImage(const QString &url, const QSize &size = QSize());
    Q_INVOKABLE void prefetchImages(const QStringList &urls);
    Q_INVOKABLE void clearCache();
    int cacheSize() const;
    int maxCacheSize() const;
    
signals:
    void imageReady(const QString &url, const QPixmap &pixmap);
    void cacheCleared();
    
private slots:
    void onImageDownloaded(QNetworkReply *reply);
    
private:
    void downloadImage(const QString &url);
    QPixmap scaleImage(const QPixmap &original, const QSize &size);
    
    QCache<QString, QPixmap> m_cache;
    QNetworkAccessManager *m_networkManager;
    QMap<QNetworkReply*, QString> m_pendingDownloads;
    int m_maxCost;
};

#endif // IMAGECACHEMANAGER_H
```

- [ ] **Step 2: 实现ImageCacheManager**

```cpp
// src/utils/ImageCacheManager.cpp
#include "ImageCacheManager.h"
#include <QDebug>

ImageCacheManager::ImageCacheManager(QObject *parent, int maxCost)
    : QObject(parent)
    , m_maxCost(maxCost)
{
    m_cache.setMaxCost(m_maxCost);
    m_networkManager = new QNetworkAccessManager(this);
    
    qDebug() << "[ImageCache] Initialized with max cache size:" << maxCost;
}

ImageCacheManager::~ImageCacheManager()
{
    clearCache();
}

QPixmap ImageCacheManager::getImage(const QString &url, const QSize &size)
{
    if (url.isEmpty()) return QPixmap();
    
    if (m_cache.contains(url)) {
        QPixmap *cached = m_cache.object(url);
        if (cached && !cached->isNull()) {
            qDebug() << "[ImageCache] Cache hit:" << url;
            return size.isValid() ? scaleImage(*cached, size) : *cached;
        }
    }
    
    if (!m_pendingDownloads.key(url, "").isEmpty()) {
        return QPixmap();  // 正在下载中
    }
    
    downloadImage(url);
    return QPixmap();  // 返回空，异步加载
}

void ImageCacheManager::downloadImage(const QString &url)
{
    QNetworkRequest request(QUrl(url));
    QNetworkReply *reply = m_networkManager->get(request);
    m_pendingDownloads[reply] = url;
    
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        onImageDownloaded(reply);
    });
}

void ImageCacheManager::onImageDownloaded(QNetworkReply *reply)
{
    QString url = m_pendingDownloads.take(reply);
    
    if (reply->error() == QNetworkReply::NoError) {
        QByteArray data = reply->readAll();
        QPixmap pixmap;
        pixmap.loadFromData(data);
        
        if (!pixmap.isNull()) {
            QPixmap *cached = new QPixmap(pixmap);
            m_cache.insert(url, cached, 1);
            
            emit imageReady(url, pixmap);
            qDebug() << "[ImageCache] Downloaded and cached:" << url 
                     << "Size:" << pixmap.size();
        }
    } else {
        qWarning() << "[ImageCache] Download failed:" << url 
                   << "Error:" << reply->errorString();
    }
    
    reply->deleteLater();
}

QPixmap ImageCacheManager::scaleImage(const QPixmap &original, const QSize &size)
{
    return original.scaled(size, Qt::KeepAspectRatio, Qt::SmoothTransformation);
}

void ImageCacheManager::prefetchImages(const QStringList &urls)
{
    for (const QString &url : urls) {
        if (!m_cache.contains(url)) {
            downloadImage(url);
        }
    }
}

void ImageCacheManager::clearCache()
{
    m_cache.clear();
    emit cacheCleared();
    qDebug() << "[ImageCache] Cache cleared";
}
```

- [ ] **Step 3: 集成到QmlBridge**

在 `QmlBridge_Full.h` 中添加：
```cpp
#include "../utils/ImageCacheManager.h"

// 在public slots中添加：
Q_INVOKABLE QObject* imageCacheManager();

// 在private中添加：
ImageCacheManager *m_imageCacheManager = nullptr;
```

在 `QmlBridge_Full.cpp` 构造函数中初始化：
```cpp
m_imageCacheManager = new ImageCacheManager(this, 100);  // 缓存100张图片
```

实现getter：
```cpp
QObject* QmlBridge::imageCacheManager() const {
    return m_imageCacheManager;
}
```

- [ ] **Step 4: 编译测试**

运行：`mingw32-make -j4`
预期输出：编译成功，无错误

---

### Task 2: ListView虚拟化与懒加载

**Files:**
- Modify: `src/qml/pages/LibraryPage.qml`

**目标:** 解决大数据集滚动卡顿问题，实现流畅的60FPS滚动

- [ ] **Step 1: 优化LibraryPage的ListView**

```qml
// 在LibraryPage.qml中替换现有的Repeater或ListView配置
ListView {
    id: musicListView
    anchors.fill: parent
    clip: true
    
    // 关键优化参数
    cacheBuffer: 800  // 预缓存8屏内容（默认通常只有1屏）
    asynchronous: true  // 异步创建委托，不阻塞主线程
    
    model: qmlBridge.scannedSongsList
    
    delegate: MusicCard {
        width: musicListView.width - 20
        height: 120
        
        // 使用Loader延迟加载封面图
        Loader {
            id: coverLoader
            sourceComponent: coverImageComponent
            asynchronous: true
            
            onLoaded: item.source = albumArt || "qrc:/qml/images/default-cover.png"
        }
        
        Component {
            id: coverImageComponent
            Image {
                fillMode: Image.PreserveAspectCrop
                clip: true
                asynchronous: true  // 异步解码图片
                cache: true  // 启用QML内置缓存
            }
        }
    }
    
    // 滚动性能监控
    onContentYChanged: {
        // 可选：添加性能日志
        // console.log("[Performance] Scroll position:", contentY)
    }
}
```

- [ ] **Step 2: 优化MusicCard组件**

在 `src/qml/components/MusicCard.qml` 中添加：

```qml
// 减少不必要的属性绑定
Item {
    id: root
    
    // 使用Binding元素替代直接绑定，减少绑定链
    Binding {
        target: titleText
        property: "text"
        value: modelData.title || "Unknown"
        when: root.visible  // 仅在可见时更新
    }
    
    // 延迟加载动画
    Behavior on opacity {
        enabled: false  // 禁用复杂动画以提升性能
        NumberAnimation { duration: 0 }
    }
}
```

- [ ] **Step 3: 测试滚动性能**

手动测试：
1. 加载500+首歌曲到音乐库
2. 快速上下滚动
3. 观察帧率是否稳定在60FPS（可使用Qt Creator的性能分析工具）

---

### Task 3: 内存管理与清理机制

**Files:**
- Create: `src/utils/MemoryOptimizer.h/cpp`

**目标:** 定期清理历史数据，防止内存泄漏，保持稳定内存占用

- [ ] **Step 1: 创建MemoryOptimizer**

```cpp
// src/utils/MemoryOptimizer.h
#ifndef MEMORYOPTIMIZER_H
#define MEMORYOPTIMIZER_H

#include <QObject>
#include <QTimer>

class MemoryOptimizer : public QObject {
    Q_OBJECT
    
public:
    explicit MemoryOptimizer(QObject *parent = nullptr);
    ~MemoryOptimizer();
    
    void startOptimization(int intervalMinutes = 30);  // 每30分钟清理一次
    void stopOptimization();
    void optimizeNow();
    
    qint64 currentMemoryUsage() const;  // 返回当前内存占用（KB）
    
signals:
    void optimizationCompleted(qint64 memoryFreed);
    void memoryWarning(qint64 currentUsage, qint64 threshold);
    
private slots:
    void performOptimization();
    
private:
    void cleanupPlayHistory();
    void cleanupTempFiles();
    void compactMemory();
    
    QTimer *m_cleanupTimer;
    static const qint64 MEMORY_WARNING_THRESHOLD = 200 * 1024;  // 200MB警告阈值
};
```

- [ ] **Step 2: 实现核心清理逻辑**

```cpp
// src/utils/MemoryOptimizer.cpp
#include "MemoryOptimizer.h"
#include <QDebug>
#include <QProcess>
#ifdef Q_OS_WIN
#include <windows.h>
#include <psapi.h>
#endif

MemoryOptimizer::MemoryOptimizer(QObject *parent)
    : QObject(parent)
    , m_cleanupTimer(new QTimer(this))
{
    connect(m_cleanupTimer, &QTimer::timeout, this, &MemoryOptimizer::performOptimization);
}

MemoryOptimizer::~MemoryOptimizer()
{
    stopOptimization();
}

void MemoryOptimizer::startOptimization(int intervalMinutes)
{
    m_cleanupTimer->start(intervalMinutes * 60 * 1000);
    qDebug() << "[MemoryOptimizer] Started, interval:" << intervalMinutes << "minutes";
}

void MemoryOptimizer::stopOptimization()
{
    m_cleanupTimer->stop();
}

qint64 MemoryOptimizer::currentMemoryUsage() const
{
#ifdef Q_OS_WIN
    PROCESS_MEMORY_COUNTERS pmc;
    GetProcessMemoryInfo(GetCurrentProcess(), &pmc, sizeof(pmc));
    return pmc.WorkingSetSize / 1024;  // 转换为KB
#else
    return 0;  // 非Windows平台暂不支持
#endif
}

void MemoryOptimizer::optimizeNow()
{
    performOptimization();
}

void MemoryOptimizer::performOptimization()
{
    qDebug() << "[MemoryOptimizer] Starting cleanup...";
    qint64 beforeMem = currentMemoryUsage();
    
    cleanupPlayHistory();
    compactMemory();
    
    qint64 afterMem = currentMemoryUsage();
    qint64 freed = beforeMem - afterMem;
    
    emit optimizationCompleted(freed);
    
    if (afterMem > MEMORY_WARNING_THRESHOLD) {
        emit memoryWarning(afterMem, MEMORY_WARNING_THRESHOLD);
        qWarning() << "[MemoryOptimizer] WARNING: High memory usage:" << afterMem << "KB";
    }
    
    qDebug() << "[MemoryOptimizer] Cleanup complete. Freed:" << freed << "KB";
}

void MemoryOptimizer::compactMemory()
{
#ifdef Q_OS_WIN
    SetProcessWorkingSetSize(GetCurrentProcess(), -1, -1);
#endif
}
```

- [ ] **Step 3: 集成到PersonalizationEngine**

在 `PersonalizationEngine.cpp` 中增强现有清理逻辑：

```cpp
// 在recordPlayEvent方法末尾添加：
if (m_playHistory.size() % 100 == 0) {
    // 自动清理超过1000条的历史记录
    while (m_playHistory.size() > 1000) {
        m_playHistory.removeFirst();
    }
}
```

- [ ] **Step 4: 在main.cpp启动时初始化**

```cpp
// 在main.cpp中添加：
#include "utils/MemoryOptimizer.h"

int main(int argc, char *argv[]) {
    // ... 现有代码 ...
    
    MemoryOptimizer *memOptimizer = new MemoryOptimizer(&app);
    memOptimizer->startOptimization(30);  // 每30分钟自动清理
    
    return app.exec();
}
```

---

## 🤖 Phase 2: AI能力增强（预计3-5天）

### Task 4: 创建CloudAIService云端服务封装

**Files:**
- Create: `src/core/ai/CloudAIService.h`
- Create: `src/core/ai/CloudAIService.cpp`
- Create: `src/core/ai/AIConfig.h`

**目标:** 封装OpenAI/百度API调用，支持异步请求、超时处理、自动降级

- [ ] **Step 1: 创建AI配置管理**

```cpp
// src/core/ai/AIConfig.h
#ifndef AICONFIG_H
#define AICONFIG_H

#include <QString>
#include <QSettings>

class AIConfig {
public:
    static AIConfig& instance();
    
    // OpenAI配置
    QString openaiApiKey() const;
    void setOpenaiApiKey(const QString &key);
    QString openaiBaseUrl() const;  // 支持代理地址
    int openaiTimeout() const;      // 超时时间(ms)
    
    // 百度NLP配置
    QString baiduApiKey() const;
    QString baiduSecretKey() const;
    
    // 通用配置
    bool isCloudEnabled() const;   // 是否启用云端AI
    double cloudFallbackThreshold();  // 本地置信度低于此值时使用云端
    
    void loadFromSettings();
    void saveToSettings();
    
private:
    AIConfig();
    QSettings m_settings;
    
    QString m_openaiApiKey;
    QString m_openaiBaseUrl = "https://api.openai.com/v1";
    int m_openaiTimeout = 5000;  // 5秒超时
    
    QString m_baiduApiKey;
    QString m_baiduSecretKey;
    
    bool m_cloudEnabled = true;
    double m_fallbackThreshold = 0.7;
};

#endif // AICONFIG_H
```

- [ ] **Step 2: 创建CloudAIService**

```cpp
// src/core/ai/CloudAIService.h
#ifndef CLOUDAISERVICE_H
#define CLOUDAIService_H

#include <QObject>
#include <QVariantMap>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include "AIConfig.h"

class CloudAIService : public QObject {
    Q_OBJECT
    
public:
    enum Provider {
        OpenAI,
        BaiduNLP,
        LocalOnly  // 仅使用本地引擎
    };
    Q_ENUM(Provider)
    
    explicit CloudAIService(QObject *parent = nullptr);
    ~CloudAIService();
    
    // NLP相关
    Q_INVOKABLE QVariantMap analyzeIntent(const QString &query);
    Q_INVOKABLE QVariantMap extractEntities(const QString &text);
    
    // 情感分析
    Q_INVOKABLE QVariantMap analyzeSentiment(const QString &text);
    Q_INVOKABLE QVariantMap analyzeEmotionAdvanced(const QString &lyrics);
    
    // 音乐推荐（高级）
    Q_INVOKABLE QVariantList getSmartRecommendations(
        const QVariantList &userHistory, 
        int limit = 20
    );
    
    // 配置
    void setProvider(Provider provider);
    Provider currentProvider() const;
    bool isAvailable() const;  // 云端服务是否可用
    
signals:
    void requestStarted(const QString &type);
    void requestCompleted(const QString &type, const QVariantMap &result);
    void requestFailed(const QString &type, const QString &error);
    void networkError(const QString &errorMsg);
    
private slots:
    void onOpenAIResponse(QNetworkReply *reply);
    void onBaiduResponse(QNetworkReply *reply);
    
private:
    QVariantMap callOpenAI(const QString &endpoint, const QVariantMap &payload);
    QVariantMap callBaiduNLP(const QString &endpoint, const QVariantMap &params);
    QVariantMap parseOpenAIResponse(const QByteArray &data);
    QVariantMap parseBaiduResponse(const QByteArray &data);
    
    QNetworkAccessManager *m_networkManager;
    Provider m_currentProvider = LocalOnly;
    AIConfig &m_config;
    
    QMap<QNetworkReply*, QString> m_pendingRequests;
};
#endif // CLOUDAISERVICE_H
```

- [ ] **Step 3: 实现OpenAI集成**

```cpp
// CloudAIService.cpp 核心实现片段
QVariantMap CloudAIService::analyzeIntent(const QString &query)
{
    if (!isAvailable()) {
        return {{"error", "Cloud service not available"}, {"fallback", true}};
    }
    
    emit requestStarted("intent_analysis");
    
    QVariantMap payload;
    payload["model"] = "gpt-3.5-turbo";
    payload["messages"] = QVariantList({
        QVariantMap{{"role", "system"}, {"content", "You are a music assistant..."}},
        QVariantMap{{"role", "user"}, {"content", query}}
    });
    payload["max_tokens"] = 150;
    payload["temperature"] = 0.7;
    
    return callOpenAI("/chat/completions", payload);
}

QVariantMap CloudAIService::callOpenAI(const QString &endpoint, const QVariantMap &payload)
{
    QUrl url(m_config.openaiBaseUrl() + endpoint);
    QNetworkRequest request(url);
    request.setRawHeader("Authorization", 
                         QString("Bearer %1").arg(m_config.openaiApiKey()).toUtf8());
    request.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");
    
    QJsonDocument jsonDoc = QJsonObject::fromVariantMap(payload);
    QNetworkReply *reply = m_networkManager->post(request, jsonDoc.toJson());
    m_pendingRequests[reply] = endpoint;
    
    // 设置超时
    QTimer::singleShot(m_config.openaiTimeout(), this, [this, reply]() {
        if (reply->isRunning()) {
            reply->abort();
            emit requestFailed(endpoint, "Request timeout");
        }
    });
    
    return {};  // 异步返回，结果通过信号通知
}
```

- [ ] **Step 4: 实现百度NLP备用方案**

```cpp
QVariantMap CloudAIService::analyzeSentiment(const QString &text)
{
    if (!isAvailable()) {
        return {{"error", "Service unavailable"}, {"use_local", true}};
    }
    
    // 百度情感分析API
    QVariantMap params;
    params["text"] = text;
    params["mode"] = "grpc";  // 使用gRPC协议，更快
    
    return callBaiduNLP("/rpc/2.0/nlp_custom/v1/sentiment_analysis", params);
}
```

---

### Task 5: 升级NLPEngine为混合模式

**Files:**
- Modify: `src/core/ai/NLPEngine.h/cpp`

**目标:** 优先使用本地规则引擎（快速），低置信度时调用云端API（精准）

- [ ] **Step 1: 扩展NLPEngine头文件**

```cpp
// 在NLPEngine.h中添加：
#include "CloudAIService.h"

// 新增属性：
Q_PROPERTY(bool useCloudEnhancement READ useCloudEnhancement WRITE setUseCloudEnhancement NOTIFY configChanged)
Q_PROPERTY(double localConfidenceThreshold READ localConfidenceThreshold WRITE setLocalConfidenceThreshold)

// 新增方法：
Q_INVOKABLE QVariantMap parseQueryHybrid(const QString &query);  // 混合解析
void setCloudService(CloudAIService *service);

// 新增私有成员：
CloudAIService *m_cloudService = nullptr;
bool m_useCloudEnhancement = true;
double m_localConfidenceThreshold = 0.75;
```

- [ ] **Step 2: 实现混合解析逻辑**

```cpp
// NLPEngine.cpp 新增方法实现
QVariantMap NLPEngine::parseQueryHybrid(const QString &query)
{
    qDebug() << "[NLP-Hybrid] Processing query:" << query;
    
    // Step 1: 先使用本地引擎解析（<10ms）
    QVariantMap localResult = parseQuery(query);
    Intent localIntent = static_cast<Intent>(localResult["intent"].toInt());
    double localConfidence = calculateLocalConfidence(localResult);
    
    localResult["confidence"] = localConfidence;
    localResult["source"] = "local";
    
    // Step 2: 判断是否需要云端增强
    if (m_useCloudEnhancement && 
        m_cloudService && 
        m_cloudService->isAvailable() &&
        localConfidence < m_localConfidenceThreshold) {
        
        qDebug() << "[NLP-Hybrid] Local confidence low (" 
                 << localConfidence << "), calling cloud...";
        
        // Step 3: 调用云端API（异步，<2s）
        QVariantMap cloudResult = m_cloudService->analyzeIntent(query);
        
        if (!cloudResult.contains("error")) {
            // 合并本地和云端结果
            localResult["cloudIntent"] = cloudResult["intent"];
            localResult["cloudEntities"] = cloudResult["entities"];
            localResult["source"] = "hybrid";
            localResult["confidence"] = qMax(localConfidence, 
                                               cloudResult["confidence"].toDouble());
        }
    }
    
    return localResult;
}

double NLPEngine::calculateLocalConfidence(const QVariantMap &result)
{
    Intent intent = static_cast<Intent>(result["intent"].toInt());
    
    switch (intent) {
        case PlayMusic: return 0.85;  // 高置信度意图
        case Greeting: return 0.95;
        case ControlPlayer: return 0.90;
        case RecommendMusic: return 0.70;  // 较低，可能需要云端澄清
        default: return 0.65;
    }
}
```

- [ ] **Step 3: 更新AIMusicAssistant使用混合模式**

在 `AIMusicAssistant.cpp` 的 `searchByNaturalLanguage` 方法中：

```cpp
QVariantList AIMusicAssistant::searchByNaturalLanguage(const QString &query, const QVariantList &allSongs)
{
    // 使用混合NLP引擎替代纯本地引擎
    QVariantMap parsedResult = m_nlpEngine->parseQueryHybrid(query);
    
    // 如果是混合结果，记录用于后续学习
    if (parsedResult["source"].toString() == "hybrid") {
        qDebug() << "[AI] Used hybrid NLP, confidence:" << parsedResult["confidence"].toDouble();
    }
    
    // ... 后续处理逻辑不变 ...
}
```

---

### Task 6: 升级EmotionAnalyzer为深度分析

**Files:**
- Modify: `src/core/ai/EmotionAnalyzer.h/cpp`

**目标:** 支持整首歌的情绪曲线分析，提供更细腻的情感标签

- [ ] **Step 1: 扩展情绪分析接口**

```cpp
// EmotionAnalyzer.h 新增：
struct EmotionPoint {
    double timestamp;  // 时间点（秒）
    Emotion emotion;
    double intensity;  // 强度 0.0-1.0
};
Q_DECLARE_METATYPE(EmotionPoint)

// 新增方法：
Q_INVOKABLE QVariantList analyzeEmotionCurve(const QString &lyrics);  // 情绪曲线
Q_INVOKABLE QVariantMap getDetailedEmotionReport(const QString &lyrics);  // 详细报告
Q_INVOKABLE QString generateEmotionDescription(Emotion emotion, double intensity);
```

- [ ] **Step 2: 实现情绪曲线分析**

```cpp
// EmotionAnalyzer.cpp
QVariantList EmotionAnalyzer::analyzeEmotionCurve(const QString &lyrics)
{
    QStringList lines = lyrics.split('\n', QString::SkipEmptyParts);
    QVariantList curve;
    
    double totalTime = lines.size() * 10;  // 假设每行歌词约10秒
    double currentTime = 0;
    
    for (const QString &line : lines) {
        EmotionPoint point;
        point.timestamp = currentTime;
        point.emotion = analyzeLyrics(line);  // 分析每行的情绪
        point.intensity = m_emotionAnalyzer->getConfidence() / 100.0;
        
        curve.append(QVariant::fromValue(point));
        currentTime += (totalTime / lines.size());
    }
    
    return curve;
}

QVariantMap EmotionAnalyzer::getDetailedEmotionReport(const QString &lyrics)
{
    QVariantMap report;
    
    // 基础情绪分析
    Emotion dominantEmotion = analyzeLyrics(lyrics);
    report["dominantEmotion"] = getEmotionNameCN(dominantEmotion);
    report["confidence"] = getConfidence();
    
    // 情绪分布
    QVariantMap distribution;
    distribution["happy"] = calculateEmotionScore(lyrics, Happy);
    distribution["sad"] = calculateEmotionScore(lyrics, Sad);
    distribution["calm"] = calculateEmotionScore(lyrics, Calm);
    distribution["energetic"] = calculateEmotionScore(lyrics, Energetic);
    distribution["romantic"] = calculateEmotionScore(lyrics, Romantic);
    report["emotionDistribution"] = distribution;
    
    // 情绪变化点
    report["emotionCurve"] = analyzeEmotionCurve(lyrics);
    
    // 生成描述性文字
    QString description = QString("%1主导情绪，%2置信度。")
        .arg(getEmotionNameCN(dominantEmotion))
        .arg(getConfidence());
    
    if (getConfidence() > 80) {
        description += "情绪表达非常明确。";
    } else if (getConfidence() > 60) {
        description += "情绪较为明显，但存在一定的复杂性。";
    } else {
        description += "情绪较为复杂，包含多种情感色彩。";
    }
    
    report["description"] = description;
    
    return report;
}
```

---

## 🔧 Phase 3: 集成测试与部署（预计1-2天）

### Task 7: 编译验证与功能测试

**目标:** 确保所有新功能正常工作，无回归问题

- [ ] **Step 1: 更新.pro文件**

在 `MelodyMind_v2_qt5.pro` 中添加：

```pro
# ==================== Utility Modules ====================
SOURCES += \
    ../src/utils/ImageCacheManager.cpp \
    ../src/utils/MemoryOptimizer.cpp \
    ../src/core/ai/CloudAIService.cpp

HEADERS += \
    ../src/utils/ImageCacheManager.h \
    ../src/utils/MemoryOptimizer.h \
    ../src/core/ai/CloudAIService.h \
    ../src/core/ai/AIConfig.h
```

- [ ] **Step 2: 完整编译**

```bash
# 重新生成Makefile
qmake MelodyMind_v2_qt5.pro -spec win32-g++ "CONFIG+=debug"

# 多线程编译
mingw32-make -j4
```

预期输出：✅ 编译成功，0 errors, warnings < 10

- [ ] **Step 3: 功能测试清单**

手动测试以下场景：

**性能优化验证：**
- [ ] 加载1000+歌曲，滚动流畅度 > 55FPS
- [ ] 连续播放2小时，内存增长 < 50MB
- [ ] 冷启动时间 < 3秒
- [ ] 封面图首次加载后，再次访问 < 100ms

**AI能力验证：**
- [ ] 离线状态下，本地NLP正常工作（响应 < 100ms）
- [ ] 在线状态下，复杂查询使用云端（响应 < 2s）
- [ ] 网络断开时，自动降级到本地引擎
- [ ] 情绪分析报告包含详细的情绪曲线数据
- [ ] 混合推荐的准确率 > 85%（主观评估）

- [ ] **Step 4: 性能基准测试**

使用Qt Creator的分析工具或自定义代码：

```cpp
// 在main.cpp中临时添加性能监控
#include <QElapsedTimer>

int main(...) {
    QElapsedTimer timer;
    timer.start();
    
    // ... 应用启动代码 ...
    
    qDebug() << "[Perf] Startup time:" << timer.elapsed() << "ms";
    
    return app.exec();
}
```

---

## 📊 成功标准

| 指标 | 当前值 | 目标值 | 测量方法 |
|------|--------|--------|----------|
| **NLP识别准确率** | 75% | 92%+ | 100条测试查询 |
| **情感分析精度** | 70% | 88%+ | 人工标注对比 |
| **列表滚动帧率** | 40-50 FPS | 58-60 FPS | Qt Creator Profiler |
| **内存稳定性** | 增长15MB/h | < 5MB/h | 任务管理器监控 |
| **启动速度** | 3.2s | < 2.5s | QElapsedTimer |
| **云端可用性** | N/A | 99%降级成功率 | 模拟网络断开 |

---

## ⚠️ 注意事项与风险

### 技术风险：
1. **API限制**：OpenAI免费额度有限，建议优先使用百度NLP（国内访问更稳定）
2. **网络依赖**：必须实现完善的降级机制，确保离线可用
3. **隐私问题**：云端发送用户数据需注意脱敏处理

### 性能风险：
1. **过度优化**：过早优化是万恶之源，先测量再优化
2. **缓存策略**：缓存过大也会导致内存压力，需平衡大小
3. **线程安全**：QML绑定和后台线程操作需注意同步

### 兼容性风险：
1. **Qt版本**：部分优化特性在Qt 5.12上可能有差异，需充分测试
2. **平台差异**：内存管理代码主要针对Windows，Linux/macOS需适配

---

## 🎯 下一步行动

完成此计划后，项目将具备：
- ✅ **生产级性能**：流畅的UI响应和稳定的内存占用
- ✅ **混合AI能力**：离线快速 + 在线精准的双重保障
- ✅ **可扩展架构**：易于接入更多AI服务（如语音识别、图像理解）

**建议后续方向：**
1. 接入真实推荐算法（基于用户行为数据的协同过滤）
2. 添加音频特征提取（BPM检测、音调分析）
3. 实现多语言界面支持（i18n）
4. 移动端适配（Android/iOS）

---

**计划制定完成时间：** 2026-05-08  
**预计总工时：** 8-10个工作日  
**优先级排序：** Phase 1 → Phase 2 → Phase 3
