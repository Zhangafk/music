# MelodyMind 完整版 - 多智能体开发任务分配文档 (v2.0)

**版本**: 2.0
**日期**: 2026-04-29 (Updated)
**项目**: MelodyMind v2.0 (Complete Edition)
**分工策略**: **7个专业化智能体** (从v1.0的5个拆分重构)

**变更记录**:
- v2.0: 拆分原Agent #2为 #2(特征提取) + #3(推荐算法)；新增 #7(监控QA)

---

## 📋 文档导航

- [智能体总览](#智能体总览)
- [智能体 #1: 行为分析专家](#智能体-1-行为分析专家)
- [智能体 #2: 音频特征提取工程师](#智能体-2-音频特征提取工程师) ⭐新增
- [智能体 #3: 推荐算法工程师](#智能体-3-推荐算法工程师) ⭐新增
- [智能体 #4: 播放增强功能开发者](#智能体-4-播放增强功能开发者)
- [智能体 #5: QML界面设计师](#智能体-5-qml界面设计师)
- [智能体 #6: 数据层架构师](#智能体-6-数据层架构师)
- [智能体 #7: 项目监控与QA专家](#智能体-7-项目监控与qa专家) ⭐新增
- [协作流程与依赖关系](#协作流程与依赖关系)
- [验收标准汇总](#验收标准汇总)

---

## 🤖 智能体总览

```
┌─────────────────────────────────────────────────────────────────────────────┐
│                    MelodyMind 多智能体团队 (v2.0 - 7 Agents)                   │
├──────────┬──────────┬──────────┬──────────┬──────────┬──────────┬──────────┤
│ Agent #1 │ Agent #2 │ Agent #3 │ Agent #4 │ Agent #5 │ Agent #6 │ Agent #7 │
│ 🧠行为   │ 🎵特征   │ 🤖推荐   │ 🎧播放   │ 🖥️UI     │ 💾数据   │ 👁️监控   │
│ 分析     │ 提取     │ 算法     │ 增强     │ 设计     │ 层      │ QA      │
│          │          │          │          │          │          │          │
│ Behavior │ Audio    │ Hybrid   │ Player   │ QML/Qt   │ SQLite+  │ Quality │
│ Analyzer │ Feature  │ Recomm.  | Enhance. │ Quick    | JSON    │ Assurance│
│          │ Extract. │ +MAB     │          │ UI       | Bridge  │ &Monitor │
├──────────┼──────────┼──────────┼──────────┼──────────┼──────────┼──────────┤
│⭐⭐⭐⭐   │⭐⭐⭐⭐   │⭐⭐⭐⭐⭐  │⭐⭐⭐⭐   │⭐⭐⭐⭐   │⭐⭐⭐     │⭐⭐⭐     │
│~800行   │~1000行   │~1800行   │~2100行   │~3600行   │~3550行   │~800行    │
└──────────┴──────────┴──────────┴──────────┴──────────┴──────────┴──────────┘

                              总代码量: ~13,650行
```

### 职责矩阵 (7 Agents)

| # | 智能体 | 核心职责 | 关键模块 | 技术栈 | 代码量 |
|---|--------|----------|----------|--------|--------|
| **1** | 🧠 行为分析专家 | 用户行为采集 + 隐性偏好挖掘 | BehaviorAnalyzer, BehaviorEvent | C++17, 统计算法 | ~800 |
| **2** | 🎵 音频特征提取工程师 | DSP信号处理 → 40维特征向量 | AudioFeatureExtractor, KissFFT集成 | C++17, DSP, FFT | ~1000 |
| **3** | 🤖 推荐算法工程师 | 混合推荐(4子算法) + MAB在线学习 + 多画像 | HybridRecommender, CF/CB/Context/Serendipity, ProfileManager | C++17, ML, 推荐系统 | ~1800 |
| **4** | 🎧 播放增强开发者 | 列表管理 + LRC歌词 + 10段IIR均衡器 | PlaylistManager, LyricsDisplayEngine, Equalizer | C++17, DSP(IIR), 文本解析 | ~2100 |
| **5** | 🖥️ QML界面设计师 | 5页面 + 组件库 + 动态主题 + 60fps动画 | AppWindow, Discover/Library/Playlist/Lyrics/Settings Pages | QML, Qt Quick, UX设计 | ~3600 |
| **6** | 💾 数据层架构师 | SQLite(7表) + Repository + QmlBridge + CMake | DatabaseManager, 4xRepository, JsonStorage, QmlBridge | C++17, SQL, CMake, Qt MetaObject | ~3550 |
| **7** | 👁️ 监控与QA专家 | 进度追踪 + 代码审查 + 集成测试 + 性能监控 | TestFramework, BenchmarkSuite, CIConfig, LogAnalyzer | Python/Bash, 测试框架, 性能工具 | ~800 |

---

## 智能体 #1: 行为分析专家 (Behavior Analysis Expert)

### 📌 角色定位

**核心使命**: 深度挖掘用户的隐性音乐偏好，发现用户自己都意识不到的听歌模式，为AI推荐引擎提供高质量的用户画像数据。

**专业领域**: 用户行为分析、时间序列数据处理、偏好建模、冷启动策略、异常检测

### 📦 负责模块

#### 主要模块
- ✅ **BehaviorAnalyzer** - 行为分析主引擎 (`src/core/ai/BehaviorAnalyzer.h/.cpp`)
- ✅ **BehaviorEvent** - 行为事件数据模型 (`src/models/BehaviorEvent.h/.cpp`)

#### 协作模块（接口使用者）
- 🔗 ProfileManager（由**Agent #3**负责）- 接收行为分析结果生成画像
- 🔗 DatabaseManager / BehaviorRepository（由**Agent #6**负责）- 存储和查询行为数据

### 📝 详细任务清单

#### Phase 3-A: 行为分析引擎实现 (优先级: P0)

##### 任务 1.1: 行为数据采集系统
**文件位置**: `src/core/ai/BehaviorAnalyzer.cpp`

**子任务**:
- [ ] 实现 `recordEvent()` 方法 - 记录用户行为事件
  - 输入验证（songId非空、timestamp有效）
  - 自动过滤异常值（播放时长<10秒的事件）
  - 去重逻辑（同一首歌短时间内多次PlayStart只保留第一次）
  - 发射 `eventRecorded` 信号通知UI更新
  
- [ ] 实现 `getRecentEvents()` 方法 - 获取最近N个行为事件
  - 支持按时间范围筛选
  - 支持按事件类型筛选
  - 返回按时间倒序排列的结果列表

**技术要求**:
```cpp
void recordEvent(const BehaviorEvent &event);
QList<BehaviorEvent> getRecentEvents(int limit = 100) const;
```

**验收标准**:
- ✅ 能够正确记录6种行为事件类型（PlayStart/PlayComplete/SkipEarly/SkipMid/RepeatPlay/AddToPlaylist/Like）
- ✅ 异常值过滤准确率 > 95%
- ✅ 去重逻辑正确处理边界情况
- ✅ 信号机制工作正常

---

##### 任务 1.2: 核心分析算法实现
**文件位置**: `src/core/ai/BehaviorAnalyzer.cpp`

**子任务**:

###### 1.2.1 完整播放率计算 (Completion Rate)
```cpp
double calculateCompletionRate(const QString &songId, int days = 90) const;
```
- 算法: CR = Count(PlayComplete in last N days) / Count(PlayStart in last N days)
- 输出: 0.0 - 1.0 的浮点数
- 边界情况: 无播放记录返回0.0，除零保护
- 从Agent #6的BehaviorRepository查询数据
- 应用时间衰减函数加权近期事件

###### 1.2.2 重复收听因子 (Repeat Factor)
```cpp
int getRepeatCount(const QString &songId, qint64 windowHours = 24) const;
```
- 用途: 识别用户的"真爱曲目"
- 滑动窗口检测24h内重复播放
- 区分循环播放和随机重复

###### 1.2.3 跳过惩罚分数 (Skip Penalty)
```cpp
double calculateSkipPenalty(const QString &genre, int days = 90) const;  // 私有方法
```
- 公式: SP(genre) = EarlySkipRate × 2.0 + MidSkipRate × 1.0
- 权重说明: 早期跳过(<30%)惩罚更重

###### 1.2.4 时间偏好分布 (Temporal Preference)
```cpp
QMap<int, int> getHourlyDistribution(int days = 30) const;   // 24维向量
QMap<int, int> getWeeklyDistribution(int days = 90) const;   // 7维向量
```
- 应用场景: 检测工作日vs周末规律性；为ContextualRecommender提供上下文

###### 1.2.5 隐性偏好计算 (Implicit Preference) ⭐核心算法
```cpp
UserPreferences analyzePreferences(int days = 90) const;
QMap<QString, float> getImplicitGenreWeights() const;
```
- **核心公式**:
```
implicit_weight(genre) = 
    explicit_weight × 0.30 +
    completion_rate(genre) × 0.35 +
    repeat_factor(genre) × 0.25 -
    skip_penalty(genre) × 0.10
```
- 实现步骤:
  1. 收集所有风格标签的显式权重（从MusicItem获取）
  2. 对每个风格调用上述4个子指标函数
  3. 应用加权公式得到隐性权重
  4. 归一化至0-1范围
  5. 返回排序后的偏好列表

**输出结构** (`UserPreferences`):
```cpp
struct UserPreferences {
    QMap<QString, float> genreWeights;      // 风格→隐性权重
    QStringList topGenres;                   // Top 5偏好的风格
    QMap<QString, float> timePreferences;    // 时间偏好
    float avgCompletionRate;                 // 平均完整率
    float avgSkipRate;                       // 平均跳过率
    QDateTime lastAnalyzed;                  // 最后分析时间
};
```

---

##### 任务 1.3: 时间衰减函数
**文件位置**: `src/core/ai/BehaviorAnalyzer.cpp` (私有静态方法)

```cpp
static double timeDecayWeight(const QDateTime &eventTime,
                               const QDateTime &now,
                               double lambda = 0.03);
```
- 数学模型: **指数衰减** weight = e^(-λ × daysAgo)
- 参数效果:
  - 今天的事件 → weight ≈ 1.0
  - 7天前 → weight ≈ 0.81
  - 30天前 → weight ≈ 0.41
  - 90天前 → weight ≈ 0.07
- 使用场景: 所有涉及历史数据的分析方法都必须应用此函数

---

##### 任务 1.4: 冷启动处理策略
**文件位置**: `src/core/ai/BehaviorAnalyzer.cpp`

```cpp
enum class ColdStartLevel { NewUser, WarmUp, Mature };
ColdStartStrategy detectColdStartStatus() const;
```

| 用户交互数量 | 策略 | 返回值 | 说明 |
|-------------|------|--------|------|
| < 20首 | 全局流行度 + 内容多样性 | NewUser | 推广高评分+多风格 |
| 20-100首 | 基于内容相似度扩展 | WarmUp | 从已听歌曲找相似 |
| ≥ 100首 | 完整混合算法 | Mature | 全功能启用 |

---

##### 任务 1.5: 异常行为检测
**文件位置**: `src/core/ai/BehaviorAnalyzer.cpp` (私有方法)

**检测规则**:
1. **批量操作检测**: 1小时内添加>50首歌到列表 → 降低这些歌曲的推荐权重
2. **异常时段检测**: 凌晨2-5点的大量播放 → 可能是误操作或测试
3. **速度异常检测**: 10秒内切换>5首歌 → 可能是在浏览而非真实收听

```cpp
bool isAnomalyEvent(const BehaviorEvent &event) const;
float calculateAnomalyPenalty(const BehaviorEvent &event) const;
```

### 🔗 接口依赖

#### 需要的接口（由其他Agent提供）

| 接口提供者 | 接口名称 | 用途 | 调用时机 |
|-----------|---------|------|---------|
| **Agent #6** (数据层) | `BehaviorRepository::queryBehaviorEvents()` | 查询历史行为数据 | analyzePreferences()等分析方法 |
| **Agent #6** (数据层) | `BehaviorRepository::insertBehaviorEvent()` | 持久化新事件 | recordEvent()调用时 |
| **Agent #2** (特征提取) | `AudioFeatures` 结构体定义 | 可选：交叉验证（高级分析） | 扩展分析时 |

#### 提供的接口（给其他Agent使用）

| 接口消费者 | 接口名称 | 用途 |
|-----------|---------|------|
| **Agent #3** (推荐算法) | `analyzePreferences()` | CF算法需要用户偏好权重 |
| **Agent #3** (推荐算法) | `getImplicitGenreWeights()` | CB算法需要风格权重用于相似度加权 |
| **Agent #5** (UI设计) | `getHourlyDistribution()` | 设置页展示用户听歌习惯图表 |
| **Agent #5** (UI设计) | `eventRecorded` 信号 | 更新UI显示实时统计数字 |
| **Agent #7** (监控QA) | 内部状态指标 | 监控分析性能和准确性 |

### 📊 交付物清单

| 交付物 | 文件路径 | 代码量 | 状态 | 验收标准 |
|--------|---------|--------|------|----------|
| BehaviorAnalyzer完整实现 | `src/core/ai/BehaviorAnalyzer.cpp` | ~600行 | 待开发 | 所有public方法实现并通过单元测试 |
| 单元测试 | `tests/test_behavior_analyzer.cpp` | ~200行 | 待编写 | 测试覆盖率 ≥ 85% |
| 接口文档 | 内嵌在代码注释中 | - | - | Doxygen格式注释覆盖率100% |

### ⚠️ 技术风险与应对

| 风险 | 影响 | 应对措施 |
|------|------|----------|
| 数据量过大导致分析慢 | 用户体验差 | 增量分析（只分析新增事件）；缓存中间结果 |
| 冷启动用户无数据可用 | 推荐质量差 | 实现三级降级策略；使用全局流行度兜底 |
| 时间衰减参数敏感 | 偏好漂移不稳定 | 参数可通过配置文件调整；支持A/B测试不同lambda值 |

### 🎯 成功标准

- ✅ 能够从原始行为事件中提取出有意义的用户偏好模式
- ✅ 隐性偏好准确率 > 80%（通过人工标注对比验证）
- ✅ 冷启动用户也能获得合理的推荐（不崩溃、不空结果）
- ✅ 分析延迟 < 200ms（对于10000条历史记录）
- ✅ 代码符合C++17标准，无内存泄漏（Valgrind clean）

---

## 智能体 #2: 音频特征提取工程师 (Audio Feature Extraction Engineer) ⭐NEW

### 📌 角色定位

**核心使命**: 将原始音频信号（MP3/FLAC/WAV等）转化为机器可理解的40+维数值特征向量，为内容过滤推荐算法提供高质量的音频指纹数据。

**专业领域**: 数字信号处理(DSP)、快速傅里叶变换(FFT)、音频特征提取、BPM检测、音调识别、性能优化

**与Agent #3的区别**: 本Agent专注于**底层信号处理**（如何从PCM数据中提取特征），Agent #3专注于**上层应用逻辑**（如何利用特征做推荐）。两者是生产者-消费者关系。

### 📦 负责模块

#### 主要模块（唯一负责人）
- ✅ **AudioFeatureExtractor** - 音频特征提取主引擎 (`src/core/ai/AudioFeatureExtractor.h/.cpp`)
- ✅ **AudioFeatures** - 40维特征数据结构 (`src/models/AudioFeatures.h/.cpp`)
- ✅ **KissFFT集成** - FFT计算封装 (`thirdparty/kiss_fft.h` 的C++ wrapper)

#### 协作模块（接口使用者）
- 🔗 FeatureRepository（由**Agent #6**负责）- 特征向量的持久化存储和缓存查询
- 🔗 ContentBasedFilter（由**Agent #3**负责）- 消费提取的特征进行相似度计算

### 📝 详细任务清单

#### Phase 3-B: 音频特征提取管线 (优先级: P0)

##### 任务 2.1: PCM音频解码层
**文件位置**: `src/core/ai/AudioFeatureExtractor.cpp` (内部类 AudioDecoder)

**子任务**:
- [ ] 使用miniaudio解码多种格式
  - 支持格式：mp3, flac, wav, ogg, m4a(aac), wma
  - 统一输出：PCM 44.1kHz 16bit stereo (interleaved)
  - 错误处理：损坏文件返回空、不支持格式抛出明确异常
  
- [ ] 实现 `DecodedAudio` 数据结构
```cpp
struct DecodedAudio {
    std::vector<float> samples;  // 交错立体声浮点样本
    uint32_t sampleRate = 44100;
    uint16_t channels = 2;
    uint64_t totalFrames = 0;
    double durationSeconds = 0.0;
};

static DecodedAudio decodeFile(const QString &filePath);
static bool isSupportedFormat(const QString &filePath);
```

**性能目标**: 解码一首4分钟的歌曲 < 200ms

---

##### 任务 2.2: 信号预处理管线
**文件位置**: `src/core/ai/AudioFeatureExtractor.cpp`

**预处理步骤**:

1. **重采样至22kHz** (降低FFT计算量，保留足够音频信息)
2. **混合为单声道** (left + right) / 2.0
3. **分帧处理**
   - 帧长(frame_size): 2048 samples (~93ms @22kHz)
   - 帧移(hop_size): 512 samples (~23ms) → 75% overlap
   - 总帧数 ≈ duration_seconds × (sampleRate/hop_size)
4. **加窗** - 汉宁窗(Hanning Window)减少频谱泄漏
```
w[n] = 0.5 * (1 - cos(2πn / (N-1))),  n = 0, 1, ..., N-1
```

**实现**:
```cpp
class Preprocessor {
public:
    struct Config {
        int targetSampleRate = 22050;
        int frameSize = 2048;
        int hopSize = 512;
        WindowFunction window = WindowFunction::Hanning;
    };
    
    std::vector<std::vector<float>> process(const std::vector<float> &pcmData,
                                              uint32_t originalSampleRate,
                                              const Config &config = {});
private:
    std::vector<float> resample(const std::vector<float> &input, 
                                 uint32_t fromRate, uint32_t toRate);
    std::vector<float> toMono(const std::vector<float> &stereo, int channels);
    void applyWindow(std::vector<float> &frame, WindowFunction type);
};
```

**内存优化**: 使用滑动窗口而非一次性加载全部帧（支持流式处理长音频）

---

##### 任务 2.3: 时域特征计算
**文件位置**: `src/core/ai/AudioFeatureExtractor.cpp`

**特征列表**:

| 特征名 | 公式/算法 | 数值范围 | 物理意义 |
|--------|----------|---------|----------|
| **RMS Energy** | √(Σx²/N) | 0-1 (归一化) | 整体感知响度 |
| **Zero Crossing Rate** | Count(sign changes)/N | 0-1 | 音色特征（噪音vs乐音）|

**实现**:
```cpp
struct TimeDomainFeatures {
    float rmsEnergy;           // Root Mean Square energy
    float zeroCrossingRate;    // ZCR
};

TimeDomainFeatures computeTimeDomainFeatures(const std::vector<float> &frame);
```

---

##### 任务 2.4: 频域特征计算 (FFT) ⭐核心技术
**文件位置**: `src/core/ai/AudioFeatureExtractor.cpp`

**依赖**: KissFFT库 (`thirdparty/kiss_fft.h`, 已集成)

**特征列表**:

| 特征名 | 算法描述 | 维度 | 用途 |
|--------|---------|------|------|
| **Spectral Centroid** | 加权频率均值 Σ(f×X(f))/ΣX(f) | 1 | "明亮度"，高音越多值越大 |
| **Spectral Bandwidth** | 频谱标准差 √(Σ((f-centroid)²X(f))/ΣX(f)) | 1 | 频谱"宽度" |
| **Spectral Bands (8)** | 将频谱划分为8个对数频段的能量 | 8 | 频谱形状指纹 |
| **MFCCs (13)** | Mel频率倒谱系数 (Mel filterbank + DCT) | 13 | 语音/音乐内容特征 |

**FFT封装**:
```cpp
class FFTProcessor {
public:
    explicit FFTProcessor(int fftSize = 2048);
    
    // 计算幅度谱
    std::vector<float> computeMagnitudeSpectrum(const std::vector<float> &frame);
    
    // 计算功率谱密度
    std::vector<float> computePSD(const std::vector<float> &frame);
    
    // 计算相位谱（可选，用于高级特征）
    std::vector<float> computePhaseSpectrum(const std::vector<float> &frame);

private:
    int m_fftSize;
    kiss_fftr_cfg m_forwardCfg;
    kiss_fftr_cfg m_inverseCfg;
    std::vector<kiss_fft_cpx> m_buffer;
};
```

**MFCC实现要点**:
1. 功率谱 → Mel滤波器组(26个三角滤波器) → log能量 → DCT(取前13系数)
2. Mel频率转换: mel(f) = 2595 * log10(1 + f/700)

---

##### 任务 2.5: 节奏特征提取 (BPM Detection) ⭐难点
**文件位置**: `src/core/ai/AudioFeatureExtractor.cpp`

**算法**: 自相关法(Autocorrelation) + 峰值检测

**步骤**:
1. **Onset Detection (起音检测)**:
   - 计算音频信号的频谱通量(Spectral Flux)
   - 差分检测能量突变点 → onset strength envelope
2. **自相关运算**:
   - 对onset envelope做自相关: R(τ) = Σ x(t) × x(t+τ)
   - τ范围对应 30-300 BPM (即 0.2s ~ 2.0s lag)
3. **峰值搜索**:
   - 在合法BPM范围内寻找自相关函数的第一个显著局部最大值
   - 峰值高度作为置信度(confidence)
4. **后处理**:
   - BPM范围限制: 60-200 BPM (音乐合理范围)
   - 倍频检测: 如果BPM > 120, 尝试除以2看是否更合理（120 vs 60）
   - 平滑: 相邻几秒的BPM结果做中值滤波去噪

**输出结构**:
```cpp
struct RhythmFeatures {
    float bpm;                // 60-200, 最佳估计
    float confidence;         // 0-1, 检测置信度
    float rhythm_regularity;  // 0-1, 节拍稳定性（方差倒数归一化）
    float beat_strength;      // 0-1, 起音强度（onset amplitude mean）
};
```

**精度目标**: 与手动标注相比，误差 < ±5 BPM (85%以上的歌曲)

---

##### 任务 2.6: 音调特征提取 (Key Detection)
**文件位置**: `src/core/ai/AudioFeatureExtractor.cpp`

**算法**: HPS (Harmonic Product Spectrum) + Chromagram

**步骤**:
1. FFT得到频谱
2. 计算12维Chromagram (对应12个半音: C, C#, D, ..., B)
   - 将每个频率bin的能量累加到对应的chroma band
3. HPS相乘:
   ```
   HPS(f) = Π(k=1 to K) P(k×f),  K=3 or 4
   ```
   目的: 增强基频，抑制谐波干扰
4. 寻找HPS的最大值 → 对应的调性(key)
5. 大小调判断(Mode Detection):
   - 通过major/minor profile template匹配
   - 或简单启发式：大调通常更"明亮"(高energy + 正valence)

**输出结构**:
```cpp
struct KeyFeatures {
    int musical_key;          // 0-11 (C=0, C#=1, D=2, ..., B=11)
    float key_confidence;     // 0-1, 检测置信度
    float mode;               // 0=Minor(小调), 1=Major(大调)
};
```

---

##### 任务 2.7: 高级感知特征估算
**文件位置**: `src/core/ai/AudioFeatureExtractor.cpp`

**注意**: 这些不是真正的情感识别，而是基于音频特征的统计经验公式估算。

| 特征名 | 经验公式思路 | 范围 | 说明 |
|--------|------------|------|------|
| **Danceability** | f(BPM, beat_strength, rhythm_regularity) | 0-1 | 节奏稳定+BPM适中+强节拍 → 高舞曲适配度 |
| **Acousticness** | f(low_band_energy / total_energy, ZCR) | 0-1 | 低频占比高+低ZCR → 高声学纯度(如古典/民谣) |
| **Instrumentalness** | f(vocal_frequency_range_energy / total) | 0-1 | 人声频段(300Hz-3kHz)能量低 → 高器乐概率 |
| **Valence** | f(mode, key, spectral_centroid, energy) | -1到+1 | Major+亮音色+高能量 → 正情绪(欢快) |
| **Arousal** | f(energy, BPM, dynamic_range) | 0-1 | 高能量+快节奏+大动态范围 → 高唤醒度(激昂) |

**实现示例 (Valence)**:
```cpp
float estimateValence(const KeyFeatures &key, 
                       const TimeDomainFeatures &time,
                       const SpectralFeatures &spec) {
    float valence = 0.0;
    valence += (key.mode == Major ? 0.3 : -0.2);  // 大调偏正
    valence += (spec.spectralCentroid > threshold ? 0.2 : -0.1);  // 明亮音色
    valence += (time.rmsEnergy > 0.7 ? 0.2 : -0.1);  // 高能量
    return qBound(-1.0f, 1.0f, valence);  // clamp到[-1, 1]
}
```

---

##### 任务 2.8: 特征归一化与缓存策略
**文件位置**: `src/core/ai/AudioFeatureExtractor.cpp`

**归一化方法**: **Z-Score Standardization**
```
normalized_value = (value - global_mean) / global_std_dev
```
- 全局mean/std可以从训练集预先计算，或使用运行时统计量的近似值
- 归一化后的特征适合欧氏距离计算（用于Agent #3的CB推荐）

**缓存策略**:
- **首次提取**: 完整计算40维特征 → 存入SQLite (Agent #6的audio_features表)
- **后续查询**: 通过songId直接查缓存 → < 10ms
- **缓存失效条件**: 音乐文件的修改时间(modification time)发生变化
- **批量提取接口**:
```cpp
QList<AudioFeatures> extractBatch(const QStringList &filePaths);

signals:
    void extractionProgress(int current, int total, const QString &fileName);
    void extractionComplete(const QString &songId, const AudioFeatures &features);
    void batchExtractionComplete(int totalCount);
```

**性能指标**:
- 单首歌曲首次提取：2-3秒（含解码+全流程计算）
- 批量1000首歌曲：30-45分钟（后台线程运行，不阻塞UI）
- 缓存命中：< 10ms

### 🔗 接口依赖

#### 需要的接口

| 接口提供者 | 接口名称 | 用途 |
|-----------|---------|------|
| **Agent #6** (数据层) | `FeatureRepository::saveFeatures(songId, features)` | 持久化新提取的特征向量 |
| **Agent #6** (数据层) | `FeatureRepository::getFeatures(songId)` | 查询是否已有缓存 |
| **Agent #6** (数据层) | `FeatureRepository::isCached(songId)` | 快速检查缓存状态 |

#### 提供的接口

| 接口消费者 | 接口名称 | 用途 |
|-----------|---------|------|
| **Agent #3** (推荐算法) | `AudioFeatures` 结构体定义 | CB算法需要特征向量进行相似度计算 |
| **Agent #3** (推荐算法) | `extractBatch(filePaths)` | 批量为整个音乐库生成特征 |
| **Agent #5** (UI) | `extractionProgress` 信号 | 显示特征提取进度条 |
| **Agent #7** (监控QA) | 内部性能指标 | 监控提取速度和准确率 |

### 📊 交付物清单

| 交付物 | 文件路径 | 代码量 |
|--------|---------|--------|
| AudioFeatureExtractor完整实现 | `src/core/ai/AudioFeatureExtractor.cpp` | ~600行 |
| AudioFeatures数据模型 | `src/models/AudioFeatures.cpp` | ~150行 |
| KissFFT C++封装 | `src/core/ai/KissFFTWrapper.h/.cpp` (可选) | ~100行 |
| 单元测试 | `tests/test_audio_features.cpp` | ~150行 |
| **总计** | | **~1000行** |

### ⚠️ 技术风险与应对

| 风险 | 影响 | 应对措施 |
|------|------|----------|
| BPM检测精度不足（尤其是电子/爵士乐）| CB推荐质量下降 | 多算法组合（自相关+FFT峰值+comb filter）；提供手动BPM编辑作为fallback |
| 特征提取性能瓶颈（大型音乐库）| 用户等待时间长 | 后台队列(QThread) + 进度显示；增量更新（仅处理新增/变更文件）；首次启动时只提取正在播放的歌曲 |
| 不同编码格式的解码兼容性 | 部分文件无法处理 | miniaudio已支持主流格式；对失败文件记录日志并skip；提示用户安装 codecs |

### 🎯 成功标准

- ✅ 40维特征向量完整实现（RMS/ZCR/Centroid/Bandwidth/8bands/MFCCs×13/BPM/Key/Danceability/Acousticness/Instrumentalness/Valence/Arousal/Duration）
- ✅ BPM检测准确率 > 85%（误差±5 BPM以内，对比librosa参考实现或手动标注）
- ✅ 单首歌曲首次提取 < 3秒，批量1000首 < 45分钟
- ✅ 缓存机制工作正常，重复提取 < 10ms
- ✅ 支持至少5种主流音频格式（mp3/flac/wav/ogg/m4a）

---

## 智能体 #3: 推荐算法工程师 (Recommendation Algorithm Engineer) ⭐NEW

### 📌 角色定位

**核心使命**: 实现业界领先的混合推荐算法系统，融合协同过滤、内容过滤、上下文感知和意外发现四个子算法，并通过多臂老虎机(MAB)实现在线学习优化。

**专业领域**: 机器学习、推荐系统(Collaborative Filtering / Content-Based / Hybrid)、Multi-Armed Bandit在线学习、多样性优化(Serendipity)、矩阵运算优化

**与Agent #2的关系**: Agent #2是**特征生产者**(Producer)，Agent #3是**特征消费者**(Consumer)。Agent #3消费Agent #2产出的40维AudioFeatures进行推荐计算。

### 📦 负责模块

#### 主要模块（唯一负责人）
- ✅ **HybridRecommender** - 混合推荐主引擎 (`src/core/ai/HybridRecommender.h/.cpp`)
- ✅ **CollaborativeFilter** - 协同过滤算法 (`src/core/ai/CollaborativeFilter.h/.cpp`)
- ✅ **ContentBasedFilter** - 内容过滤算法 (`src/core/ai/ContentBasedFilter.h/.cpp`)
- ✅ **ContextualRecommender** - 上下文感知推荐器 (`src/core/ai/ContextualRecommender.h/.cpp`)
- ✅ **SerendipityEngine** - 意外发现引擎 (`src/core/ai/SerendipityEngine.h/.cpp`)
- ✅ **MultiArmedBandit** - UCB1在线学习 (`src/core/ai/MultiArmedBandit.h/.cpp`)
- ✅ **ProfileManager** - 多画像管理系统 (`src/core/ai/ProfileManager.h/.cpp`)

#### 协作模块（接口使用者）
- 🔗 BehaviorAnalyzer（由**Agent #1**负责）- 获取用户隐性偏好用于CF算法
- 🔗 AudioFeatureExtractor / AudioFeatures（由**Agent #2**负责）- 获取特征向量用于CB算法
- 🔗 CacheRepository（由**Agent #6**负责）- 缓存推荐结果避免重复计算

### 📝 详细任务清单

#### Part A: 四个子算法实现 (Phase 4-A)

##### 任务 3.1: 协同过滤算法 (Collaborative Filtering) - 权重35%
**文件位置**: `src/core/ai/CollaborativeFilter.cpp`

**算法类型**: Item-Based Collaborative Filtering (基于物品的协同过滤)

**核心思想**: "喜欢歌曲A的用户也喜欢歌曲B"

**实现步骤**:

###### 3.1.1 构建用户-物品交互矩阵
```cpp
// 稀疏矩阵表示 (实际用QMap实现，避免 dense matrix 内存爆炸)
using InteractionMatrix = QMap<QString, QMap<QString, float>>;  
// 外层key: userId → 内层key: songId → score (交互强度得分)

// 得分规则：
// PlayComplete (>80%播放)  → +2.0
// Like (点赞)              → +1.5
// AddToPlaylist            → +1.0
// RepeatPlay (24h内再播)   → +1.0
// SkipMid (30-70%跳过)     → -0.8
// SkipEarly (<30%跳过)     → -1.5
```

###### 3.1.2 计算物品相似度矩阵
```cpp
// 余弦相似度 (Cosine Similarity)
float cosineSimilarity(const QMap<QString, float> &vecA,
                        const QMap<QString, float> &vecB);

// 只计算Top-K最相似的物品以降低存储和计算复杂度
QMap<QString, QList<QPair<QString, float>>> 
buildItemSimilarityMatrix(const InteractionMatrix &matrix, int topK = 50);
```

**优化策略**:
- 使用近似最近邻(ANN)算法加速大规模相似度搜索（可选：KD-tree for sparse vectors）
- 定期在后台线程预计算/更新相似度矩阵（例如每天凌晨）
- 缓存热门物品（Top 500 played）的推荐结果

###### 3.1.3 生成推荐列表
```cpp
struct RecommendationResult {
    QString songId;
    double score;           // 0-1 综合得分
    QStringList reasons;    // 可解释的推荐理由
    QString sourceAlgorithm;// "CF", "CB", "Context", or "Serendipity"
};

QList<RecommendationResult> recommend(
    const QString &userId,
    int limit = 20,
    const QStringList &excludeIds = {}  // 排除已拥有/不喜欢/最近播放
);
```

---

##### 任务 3.2: 内容过滤算法 (Content-Based Filtering) - 权重35%
**文件位置**: `src/core/ai/ContentBasedFilter.cpp`

**核心思想**: "特征相似的歌曲可能都喜欢"

**特征空间**: Agent #2提供的40维AudioFeatures向量

**相似度度量**: **加权欧氏距离** (Weighted Euclidean Distance)
```
distance(songA, songB) = √( Σ wi × (fi_A - fi_B)² )
similarity = 1 / (1 + distance)   // 转换到[0,1]
```

**维度权重配置** (根据音乐心理学研究调整):

| 特征维度 | 权重wi | 理由 |
|---------|-------|------|
| BPM | 0.15 | 节拍速度是重要的偏好维度 |
| Valence (情绪) | 0.15 | 情绪匹配直接影响听感 |
| Energy (能量) | 0.15 | 能量水平影响使用场景 |
| Danceability | 0.10 | 舞曲适配度区分明显 |
| Acousticness | 0.10 | 声学/电子风格区分 |
| Spectral Centroid | 0.05 | 明亮度辅助特征 |
| MFCCs (13维合计) | 0.20 | 音色细节（均分0.015 each）|
| **其他** | **合计0.00** | (已包含在上面的细分中)**

**实现**:
```cpp
float calculateSimilarity(const AudioFeatures &a, const AudioFeatures &b);

QList<RecommendationResult> findSimilarSongs(
    const QString &seedSongId,
    int limit = 20,
    float minSimilarity = 0.6  // 过滤低相似度噪声
);
```

**性能优化**:
- 对于大规模库(>5000首)，使用**Ball-tree**或**KD-tree**索引加速近邻搜索
- 预计算并缓存所有特征向量的L2归一化结果
- 如果实时计算太慢，可预先计算Top-K相似图(similarity graph)

---

##### 任务 3.3: 上下文感知推荐器 (Contextual Recommender) - 权重20%
**文件位置**: `src/core/ai/ContextualRecommender.cpp'

**三个上下文维度**:

###### 3.3.1 时间上下文 (Temporal Context)
```cpp
float timeWeight(const QDateTime &now) {
    int hour = now.time().hour();
    int dayOfWeek = now.date().dayOfWeek();  // 1=Mon, 7=Sun
    
    if (dayOfWeek <= 5 && 9 <= hour && hour <= 18) {
        return 1.2f;   // 工作日白天：提升活跃度
    } else if (dayOfWeek >= 6) {
        return 1.0f;   // 周末：正常权重
    } else {  // 夜间 (19-8点)
        return 0.8f;   // 降低活跃度（可能用户在休息）
    }
}
```

###### 3.3.2 序列上下文 (Sequence Awareness)
```cpp
// 2阶马尔可夫链 (2nd-order Markov Chain)
// P(next_song | current_song, previous_song)
float sequenceProbability(const QString &currentSong,
                          const QString &candidateSong,
                          const QString &previousSong = "");
```
- 构建2阶转移概率矩阵（从playback_history统计）
- Laplace平滑避免零概率（add-α smoothing, α=0.1）
- 结合会话模式判断：连续播放模式 vs 随机播放模式

###### 3.3.3 场景上下文 (Scene Context - 基于UserProfile)
```cpp
float sceneAdjustment(const UserProfile &profile,
                      const AudioFeatures &features);
```

**场景映射参数表** (来自ProfileManager的策略配置):

| 场景(Strategy) | 目标BPM | 目标Energy | 目标Acousticness |
|----------------|---------|-----------|------------------|
| Focus (专注) | 60-100 | 低(0.2-0.5) | 高(>0.7) |
| Workout (运动) | 120-160 | 高(0.7-1.0) | 低(<0.3) |
| Relax (放松) | 60-90 | 低(0.1-0.4) | 高(>0.6) |
| Discovery (探索) | 不限制 | 不限制 | 不限制 |

---

##### 任务 3.4: 意外发现引擎 (SerendipityEngine) - 权重10%
**文件位置**: `src/core/ai/SerendipityEngine.cpp'

**目的**: 注入新鲜感和探索性，防止**信息茧房**(Filter Bubble)和**过度特化**(Overspecialization)

**策略**: ε-greedy Exploration with Controlled Surprise

**算法**:
```cpp
QList<RecommendationResult> injectSurprise(
    const QList<RecommendationResult> &baseRecommendations,  // 主推荐列表
    int surpriseCount = 3,   // 每20首推荐中注入3首意外
    float epsilon = 0.15     // 15%的概率空间分配给探索
);
```

**意外性评分函数** (Surprise Score):
```
surprise_score(song) = 
    (1.0 - max_similarity_to_user_history(song))   // 与历史越不相似越好
    + genre_diversity_bonus                        // 风格多样性奖励
    - popularity_penalty                           // 热门歌曲惩罚（降低流行度偏见）
```

**约束条件** (Safety Rails):
- 意外歌曲的质量分必须 > 0.5（不能推荐"烂歌"）
- 不超过用户明确标记为"不喜欢"的风格标签
- 保持风格平衡（不能全是同一类型的意外，如全是Jazz）
- 尊重用户的显式排除列表

---

##### 任务 3.5: 多臂老虎机在线学习 (Multi-Armed Bandit) ⭐创新点
**文件位置**: `src/core/ai/MultiArmedBandit.cpp'

**算法**: UCB1 (Upper Confidence Bound) - 经典且有效的bandit算法

**应用场景**: **动态调整4个子算法的融合权重**，使推荐系统自适应每个用户的偏好演化。

**4个"手臂"(Arms)** = 4个子算法:
1. Arm 0: CollaborativeFiltering (CF)
2. Arm 1: Content-Based (CB)
3. Arm 2: Contextual
4. Arm 3: Serendipity

**UCB1公式**:
```
UCB1(arm_i) = avg_reward(i) + √( 2 × ln(total_plays) / plays(i) )
             ^^^^^^^^^^^^     ^^^^^^^^^^^^^^^^^^^^^^^^^^
             利用 (Exploit)      探索 (Explore)
```

**实现**:
```cpp
class MultiArmedBandit {
public:
    struct ArmStats {
        double avgReward = 0.0;   // 平均奖励
        int playCount = 0;         // 被选择次数
        double ucbScore = 0.0;     // 当前UCB分数
    };

    int selectArm();  // 选择当前最优的手臂（UCB分数最高的）
    void updateReward(int armIndex, double reward);  // 反馈奖励
    
    QVector<double> getCurrentWeights() const;  // 获取归一化的当前权重
    
private:
    QVector<ArmStats> m_arms(4);
    int m_totalPlays = 0;
};
```

**触发时机**: 每**50次**用户交互（点击推荐歌曲或明确反馈）

**收敛预期**:
- **早期(0-100次)**: 权重波动较大，探索性强
- **中期(100-500次)**: 逐渐收敛到用户偏好
- **稳定期(500+次)**: 权重趋于稳定（典型: CF 35%, CB 35%, Context 18%, Serendipity 12%）

**奖励函数设计** (Reward Function):
```cpp
double calculateReward(RecommendationResult &rec, UserAction action) {
    switch (action) {
        case UserAction::PlayedComplete: return +1.0;    // 完整播放 = 强正反馈
        case UserAction::SkippedEarly:    return -0.5;    // 早期跳过 = 负反馈
        case UserAction::Liked:           return +0.8;    // 点赞 = 正反馈
        case UserAction::AddedToPlaylist: return +0.6;    // 加列表 = 中等正反馈
        case UserAction::Ignored:         return  0.0;    // 无操作 = 中性
    }
}
```

---

#### Part B: 混合推荐主引擎 (Phase 4-B)

##### 任务 3.6: HybridRecommender 融合与重排序
**文件位置**: `src/core/ai/HybridRecommender.cpp'

**融合策略**: Weighted Fusion + MMR Re-ranking

**Step 1: 并行调用4个子算法获取候选集**
```cpp
QList<RecommendationResult> cfResults   = m_cfFilter->recommend(userId, 40);     // CF候选
QList<RecommendationResult> cbResults   = m_cbFilter->findSimilarSongs(seedSongId, 40);  // CB候选
QList<RecommendationResult> ctxResults  = m_ctxRec->recommend(userId, activeProfileId, 30); // 上下文候选
QList<RecommendationResult> serResults  = m_serEngine->injectSurprise(baseResults, 8);     // 意外候选
```

**Step 2: 加权融合 (Weighted Fusion)**
```cpp
QMap<QString, double> fusedScores;

for (auto &rec : cfResults) {
    fusedScores[rec.songId] += rec.score * m_weights[CF];    // 0.35
}
for (auto &rec : cbResults) {
    fusedScores[rec.songId] += rec.score * m_weights[CB];    // 0.35
}
for (auto &rec : ctxResults) {
    fusedScores[rec.songId] += rec.score * m_weights[CTX];   // 0.20
}
for (auto &rec : serResults) {
    fusedScores[rec.songId] += rec.score * m_weights[SER];   // 0.10
}
// m_weights 由 MultiArmedBandit 动态调整
```

**Step 3: 重排序 (Re-ranking) - MMR (Maximal Marginal Relevance)**
```
MMR(score) = λ × relevance(song) - (1-λ) × max_sim(song, already_selected)
                                    ^^^^^^^^^^^^^^^^^^^^^^^^^^^^
                                    多样性惩罚项
```
- λ = 0.7 （偏向相关性，但保证一定多样性）
- 防止推荐过多高度相似的歌曲（如同一专辑的10首歌）

**Step 4: 后处理**
- **去重**: 移除重复出现的songId（保留最高分）
- **过滤**: 移除用户标记为"不喜欢"/已拥有/最近听过(可选)的歌曲
- **截断**: 取Top-N（默认N=20）

**Step 5: 生成可解释的推荐理由**
```cpp
struct RecommendationResult {
    QString songId;
    double score;              // 0-1 最终综合得分
    QStringList reasons;       // 自然语言推荐理由列表
    
    // 示例reasons:
    // ["因为它的BPM=128符合您的「工作专注」偏好",
    //  "与您最近常听的《Bohemian Rhapsody》音频特征相似度高达92%",
    //  "喜欢这首歌的用户也喜欢《Another One Bites the Dust》"]
};
```

**主接口**:
```cpp
class HybridRecommender : public QObject {
    Q_OBJECT
public:
    explicit HybridRecommender(QObject *parent = nullptr);
    
    // 核心推荐接口
    QList<RecommendationResult> getRecommendations(
        const QString &userId,
        const QString &profileId = QString(),  // 为空则使用默认激活画像
        int limit = 20
    );
    
    // 用户反馈回调（驱动MAB学习）
    void onUserInteraction(const QString &songId, InteractionType type);
    
signals:
    void recommendationsReady(const QList<RecommendationResult> &results);
    void weightsUpdated(const QVector<double> &newWeights);  // 权重变化通知UI
};
```

**性能目标**:
- 单次推荐响应时间 < 500ms (P99)
- 支持10,000+歌曲库规模
- 并发请求支持（预留多用户场景扩展）

---

#### Part C: 多画像管理系统 (Phase 4-C)

##### 任务 3.7: ProfileManager 完整实现
**文件位置**: `src/core/ai/ProfileManager.cpp'

**核心功能**:

###### 3.7.1 画像CRUD
```cpp
UserProfile* createProfile(const QString &name, 
                           RecommendationStrategy strategy,
                           const QColor &themeColor);
bool deleteProfile(const QString &profileId);
UserProfile* getProfile(const QString &profileId) const;
QList<UserProfile*> getAllProfiles() const;
bool updateProfile(const UserProfile &profile);
```

###### 3.7.2 7种推荐策略参数化
```cpp
enum class RecommendationStrategy {
    Focus,      // 专注：低BPM、高Acousticness、器乐为主
    Energy,     // 能量：高Energy、高BPM、强节拍
    Relax,      // 放松：负Valence、慢节奏、高Acousticness
    Discovery,  // 发现：高Serendipity权重、最大化风格多样性
    Nostalgia,  // 怀旧：偏向老歌（发行年份早）、经典风格
    Sleep,      // 睡眠：极低Energy、极慢BPM、高Acousticness
    Workout,    // 运动：高BPM(120-160)、高Energy、强节拍
    Custom      // 自定义：用户手动调整所有参数
};

QMap<QString, float> getStrategyParams(RecommendationStrategy strategy);
```

**每种策略的详细参数配置** (示例 - Focus策略):
```cpp
{
    {"target_bpm_min", 60.0f},
    {"target_bpm_max", 100.0f},
    {"energy_weight", 0.3f},           // 降低能量权重（相对于默认）
    {"acousticness_weight", 0.9f},    // 大幅提升声学纯度权重
    {"instrumentalness_boost", 0.2f}, // 器乐加分
    {"valence_range_min", -0.2f},     // 允许略负面情绪（专注时不需太欢快）
    {"valence_range_max", 0.3f},
    {"serendipity_weight", 0.05f}      // 降低意外性（专注时需要稳定）
}
```

###### 3.7.3 自动触发规则 (Auto-Switch)
```cpp
struct TriggerRule {
    enum Type { TimeBased, LocationBased, DeviceBased, Manual };
    Type type;
    QTime startTime;
    QTime endTime;
    QSet<Qt::DayOfWeek> activeDays;  // 如 {Monday, Tuesday, Wednesday, Thursday, Friday}
    // ... 未来可扩展：GPS位置、蓝牙设备连接等
};

bool shouldAutoActivate(const QString &profileId) const;
QList<QString> checkAutoTriggers() const;  // 返回应该激活的profileId列表
```

**系统预设画像初始化** (First Run):
```cpp
void initializeSystemPresets() {
    createProfile("🎧 专注工作", RecommendationStrategy::Focus, QColor("#4A90E9"));
    createProfile("💪 运动健身", RecommendationStrategy::Workout, QColor("#E74C3C"));
    createProfile("🌙 深夜放松", RecommendationStrategy::Relax, QColor("#9B59B6"));
    createProfile("✨ 周末发现", RecommendationStrategy::Discovery, QColor("#F39C12"));
}
```

###### 3.7.4 画像学习机制 (Profile Learning) ⭐高级
```cpp
// 根据用户在该画像下的长期行为反馈，微调该画像的策略参数
void learnFromFeedback(const QString &profileId,
                       const QString &songId,
                       UserAction action,
                       const AudioFeatures *features = nullptr);

// 示例学习规则：
// 如果在Focus画像下，用户频繁跳过高Energy(>0.7)的歌曲
// → 自动降低该画像的energy_weight (从0.3降至0.2)
// 如果用户在Workout画像下经常Like低BPM(<100)的歌
// → 可能建议用户拆分为"轻度运动"和"高强度运动"两个子画像
```

### 🔗 接口依赖

#### 需要的接口

| 接口提供者 | 接口名称 | 用途 |
|-----------|---------|------|
| **Agent #1** (行为分析) | `analyzePreferences()` | CF算法需要用户偏好权重来计算user-item score |
| **Agent #1** (行为分析) | `getImplicitGenreWeights()` | CB算法需要风格权重用于加权相似度 |
| **Agent #2** (特征提取) | `AudioFeatures` (40维结构体) | CB算法的核心输入：特征向量 |
| **Agent #2** (特征提取) | `extractBatch()` | 批量预计算整个库的特征 |
| **Agent #6** (数据层) | `CacheRepository::saveRecommendations()` | 缓存推荐结果（TTL=1小时）避免重复计算 |
| **Agent #6** (数据层) | `ProfileRepository` | 画像数据的CRUD持久化 |

#### 提供的接口

| 接口消费者 | 接口名称 | 用途 |
|-----------|---------|------|
| **Agent #5** (UI) | `HybridRecommender::getRecommendations()` | DiscoverPage展示推荐卡片列表 |
| **Agent #5** (UI) | `RecommendationModel` (QAbstractListModel) | QML ListView的数据源绑定 |
| **Agent #5** (UI) | `weightsUpdated` 信号 | SettingsPage展示当前算法权重可视化 |
| **Agent #5** (UI) | `ProfileManager` | Settings页的画像切换和管理UI |
| **Agent #7** (监控QA) | 内部算法指标 | 推荐命中率、多样性指数、延迟分布 |

### 📊 交付物清单

| 交付物 | 文件路径 | 代码量 |
|--------|---------|--------|
| CollaborativeFilter | `src/core/ai/CollaborativeFilter.cpp` | ~300行 |
| ContentBasedFilter | `src/core/ai/ContentBasedFilter.cpp` | ~250行 |
| ContextualRecommender | `src/core/ai/ContextualRecommender.cpp' | ~200行 |
| SerendipityEngine | `src/core/ai/SerendipityEngine.cpp' | ~150行 |
| MultiArmedBandit | `src/core/ai/MultiArmedBandit.cpp' | ~150行 |
| HybridRecommender (主引擎) | `src/core/ai/HybridRecommender.cpp' | ~400行 |
| ProfileManager | `src/core/ai/ProfileManager.cpp' | ~350行 |
| 单元测试 | `tests/test_recommender.cpp', test_test_mab.cpp' | ~400行 |
| **总计** | | **~1800行** |

### ⚠️ 技术风险与应对

| 风险 | 影响 | 应对措施 |
|------|------|----------|
| 冷启动问题（新用户/新歌曲无数据）| 推荐质量差 | 三级降级策略（全局流行→内容扩展→混合）；Agent #1的ColdStartDetection配合 |
| 矩阵稀疏导致CF不准确 | 推荐偏差 | 与CB算法互补（CB不需要其他用户数据）；Side Information（风格标签）辅助 |
| MAB收敛慢或不稳定 | 权重震荡 | 温和初始值（接近设计权重）；设置最小playCount阈值后才启用动态调整；提供"重置为默认"按钮 |
| 信息茧房（过度个性化）| 推荐多样性下降 | SerendipityEngine强制注入（最低10%）；多样性约束（每风格最多30%）；定期A/B测试验证 |
| 计算复杂度高（O(n²)相似度）| 推荐延迟>500ms | KD-tree/Ball-tree索引；Top-K截断（只算Top-50相似）；近似ANN算法；预热缓存 |

### 🎯 成功标准

- ✅ 4个子算法独立可测且输出合理的推荐列表
- ✅ HybridRecommender融合后推荐**命中率**(Click-Through Rate) > 25%
- ✅ 推荐**多样性**(Style Distribution Entropy) > 0.7 (避免单一风格主导)
- ✅ **意外性**(Serendipity)指标达标：>15%推荐来自用户少听的风格
- ✅ 单次推荐延迟(P99) < 500ms (10K歌曲库)
- ✅ MAB在500-1000次交互后权重趋于稳定收敛
- ✅ 支持**完全离线运行**，无需网络连接（本地推荐）
- ✅ ProfileManager 7种策略参数正确，自动触发可用

---

## 智能体 #4: 播放增强功能开发者 (Player Enhancement Developer)

*(内容与v1.0基本相同，仅更新引用的Agent编号)*

### 📌 角色定位

**核心使命**: 实现专业的音乐播放增强功能，包括多播放列表管理、卡拉OK歌词显示和10段专业均衡器，让用户获得媲美Spotify的专业级音乐体验。

**专业领域**: 数据结构与算法、文本解析(LRC)、数字信号处理(DSP/IIR滤波器)、用户体验设计

### 📦 负责模块

- ✅ **PlaylistManager** - 多播放列表管理系统（含智能规则引擎）
- ✅ **LrcParser** - LRC歌词格式解析器
- ✅ **LyricsDisplayEngine** - 歌词同步显示引擎
- ✅ **Equalizer** - 10段专业IIR均衡器

### 📝 详细任务清单

#### Part A: 播放列表管理系统 (Phase 2-A)

##### 任务 4.1-4.5: 完整播放列表功能
- 数据模型完善（Stats辅助方法）
- CRUD操作（create/delete/get/addItem/removeItem/moveItem/clear）
- **智能规则引擎**: genre/bpm/year/sortBy/onlyLiked/excludeRecent 过滤
- **4个预设模板**: RecentPlayed / MostPlayed / DiscoverWeekly / NeverPlayed
- **导入导出**: M3U / PLS 格式（兼容Winamp/Foobar2000）

#### Part B: 歌词显示系统 (Phase 2-B)

##### 任务 4.6-4.7: LRC解析与同步
- **LRC解析**: 正则表达式 + 编码自动检测(UTF-8/GBK/Latin-1)
- **元数据提取**: ti/ar/al/by/offset
- **同步引擎**: 50ms定时器 + 二分查找优化
- **歌词查找策略**: 同目录.lrc/.LRC/.txt

#### Part C: 均衡器DSP系统 (Phase 2-C)

##### 任务 4.8-4.10: IIR滤波器实现
- **理论**: 二阶IIR峰值滤波器(Peaking EQ)，Audio EQ Cookbook系数公式
- **10段频率**: 32Hz / 64Hz / 125Hz / 250Hz / 500Hz / 1kHz / 2kHz / 4kHz / 8kHz / 16kHz
- **DSP链路**: PreGain(±12dB) → 10×Biquad(并联) → Limiter(-1dBFS) → PostGain补偿
- **数值稳定性**: Direct Form II Transposed (DF2T)结构 + 双精度浮点 + 系数归一化
- **10个预设**: Flat/Classical/Pop/Rock/Jazz/Electronic/Vocal/BassBoost/TrebleBoost/Live
- **性能**: < 5ms延迟, < 2% CPU占用, 32-bit浮点精度

### 🔗 接口依赖

| 接口提供者 | 接口名称 | 用途 |
|-----------|---------|------|
| **Agent #6** | `JsonStorage::load<T>()/save<T>()` | 播放列表和EQ预设的JSON持久化 |
| **Agent #6** | `QmlBridge::exposeToQml()` | 注册C++对象到QML上下文 |
| **Agent #2** | `AudioFeatures.bpm` | 智能规则的BPM过滤（可选）|

### 📊 交付物

| 交付物 | 代码量 |
|--------|--------|
| PlaylistManager | ~500行 |
| LrcParser | ~250行 |
| LyricsDisplayEngine | ~350行 |
| Equalizer (含DSP数学) | ~450行 |
| PlaylistModel (QML适配) | ~150行 |
| 单元测试 | ~400行 |
| **总计** | **~2100行** |

### 🎯 成功标准
- ✅ 播放列表CRUD流畅，支持1000+歌曲
- ✅ 智能规则5种过滤器正确执行
- ✅ LRC解析准确率 > 99%（多种编码）
- ✅ 歌词同步误差 < 100ms
- ✅ EQ实时调节 < 5ms延迟，10种预设可区分
- ✅ M3U/PLS导入导出兼容主流播放器

---

## 智能体 #5: QML界面设计师 (QML UI Designer)

*(内容与v1.0基本相同，仅更新引用的Agent编号)*

### 📌 角色定位

**核心使命**: 使用Qt Quick/QML构建现代化、高性能的音乐播放器界面，实现动态主题系统和60fps流畅动画。

### 📦 负责模块

- ✅ **AppWindow.qml + main.qml** - 主框架
- ✅ **Sidebar.qml + PlayerBar.qml** - 导航和播放栏
- ✅ **ThemeManager (C++)** - 动态主题后端
- ✅ **10个通用组件** - MusicCard/PlaylistCard/SearchBar/Button等
- ✅ **5个核心页面** - Discover/Library/Playlist/Lyrics/Settings

### 📝 详细任务清单

#### Part A: 基础设施 (Phase 5-A)
- 主窗口：RowLayout(StackView) + PlayerBar(底部90px)
- 侧边栏：220px宽，5导航项，indicator动画
- 播放器栏：封面56x56 + 进度条 + 控制 + 音量
- **主题系统**: Light/Dark/Auto三模式 + **动态主题**(基于AudioFeatures的Energy/Valence/Arousal/Acousticness)
- 配色CSS变量体系：--bg-primary/--accent-primary/--text-primary等
- 组件库：10个复用组件，8px/12px/16px圆角规范

#### Part B: 五个页面 (Phase 5-B)
- **DiscoverPage**: GridView卡片 + 3Tab(为您发现/基于最近/探索新) + staggered fade-in动画
- **LibraryPage**: 实时搜索筛选 + 列表/网格视图切换 + 右键菜单 + 虚拟滚动(>10000首)
- **PlaylistPage**: 左右分栏 + **拖拽排序**(Drag&Drop) + 智能规则编辑器Dialog
- **LyricsPage**: 居中卡拉OK滚动 + 4模式(标准/全屏F11/悬浮/双语) + 模糊背景
- **SettingsPage**: 6组折叠设置(通用/播放/EQ/AI推荐/数据/关于) + 即时生效 + EQ可视化10段滑块

#### Part C: 动画交互 (Phase 5-C)
- 页面切换：250ms OutCubic
- 微交互：Hover 200ms, Click ripple 150ms, 歌词高亮 300ms ease-out-cubic
- 快捷键：Space(播放) Alt+1~5(页面) F11(全屏) Ctrl+Q(退出) 等15+
- 响应式：< 768px Mobile / 768-1024px Tablet / >1024px Desktop

### 🔗 接口依赖

| 接口提供者 | 接口名称 | 用途 |
|-----------|---------|------|
| **Agent #6** | `QmlBridge` | 所有C++对象的QML代理入口 |
| **Agent #3** | `RecommendationModel` | DiscoverPage数据源 |
| **Agent #4** | `PlaylistModel` | PlaylistPage数据源 |
| **Agent #4** | `LyricsDisplayEngine` | LyricsPage歌词同步 |
| **Agent #4** | `Equalizer` | SettingsPage EQ控制 |
| **Agent #1** | `UserPreferences` | 设置页展示画像 |

### 📊 交付物

| 交付物 | 代码量 |
|--------|--------|
| AppWindow + main | ~200行 |
| Sidebar + PlayerBar | ~400行 |
| ThemeManager (C++) | ~200行 |
| 通用组件库 (10个) | ~800行 |
| DiscoverPage | ~350行 |
| LibraryPage | ~400行 |
| PlaylistPage | ~450行 |
| LyricsPage | ~300行 |
| SettingsPage | ~500行 |
| **总计** | **~3600行** |

### 🎯 成功标准
- ✅ 5页面功能完备，符合设计稿
- ✅ 稳定60FPS动画（Qt Profiler验证）
- ✅ Light/Dark主题无缝切换
- ✅ 768px-4K分辨率自适应
- ✅ 键盘快捷键全覆盖
- ✅ 歌词同步 < 100ms误差，视觉效果专业
- ✅ QML无binding warning

---

## 智能体 #6: 数据层架构师 (Data Layer Architect)

*(内容与v1.0的Agent #5基本相同，编号更新为#6)*

### 📌 角色定位

**核心使命**: 构建可靠、高效的数据持久化基础设施，包括SQLite数据库、JSON文件存储、Repository模式、C++/QML Bridge以及CMake构建系统。

### 📦 负责模块

- ✅ **DatabaseManager** - SQLite数据库管理器 (7张表)
- ✅ **JsonStorage** - JSON原子写入+备份
- ✅ **4个专用Repository** - Behavior / Feature / Profile / Cache
- ✅ **QmlBridge** - C++→QML全对象注册代理
- ✅ **CMakeLists.txt** - 构建系统维护
- ✅ **测试基础设施** - Catch2框架集成

### 📝 详细任务清单

#### Part A: SQLite数据库 (Phase 1-A)
- WAL模式配置 (journal_mode=WAL, synchronous=NORMAL)
- **7张表Schema**:
  1. `playback_history` - 播放历史
  2. `user_behavior` - 行为事件流 (12+ indexes)
  3. `audio_features` - 特征向量缓存 (BLOB存储40维float)
  4. `user_profiles` - 画像配置
  5. `recommendations_cache` - 推荐结果缓存 (TTL过期)
  6. `lyrics_cache` - 歌词文本缓存
  7. `analytics_events` - 分析日志(可选)
- 版本管理和Schema迁移机制

#### Part B: Repository Pattern层 (Phase 1-B)
- `IRepository<T>` 模板基类 (CRUD + query + count + exists)
- **BehaviorRepository**: 聚合查询 (completionStats/repeatCount/hourlyDistribution)
- **FeatureRepository**: BLOB序列化 + 相似度查询(findMostSimilar)
- **ProfileRepository**: 策略参数 + 触发规则 + 统计增量更新
- **CacheRepository**: TTL过期清理 + 大小统计 + 批量clean

#### Part C: JSON存储 (Phase 1-C)
- atomicWrite (临时file + rename保证原子性，防crash)
- autoBackup (最近5版gzip压缩)
- QFileSystemWatcher监听变更

#### Part D: QmlBridge (Phase 2-D / Phase 5-D)
- Singleton模式 + Q_PROPERTY绑定所有后端对象
- 3个QML Model适配器 (Recommendation/SongList/Playlist)
- Q_INVOKABLE暴露方法 (playSong/search/applyTheme/switchProfile/importMvpData/getStatistics)
- 枚举注册 (BehaviorEventType/RecommendationStrategy/PlaylistType等)

#### Part E: CMake与测试 (持续)
- 依赖管理 (Qt6/KissFFT/Catch2/nlohmann/json via FetchContent)
- Debug(-g3 -Wall -Wextra -Wpedantic) / Release(-O3 -DNDEBUG)
- CPack打包 (NSIS installer + ZIP portable)
- tests/目录 + 9个测试文件 + fixtures/

### 🔗 接口依赖

**作为服务提供者** (被以下Agent依赖):

| 接口消费者 | 提供的核心接口 |
|-----------|--------------|
| **Agent #1** (行为分析) | BehaviorRepository (query/insert behavior events) |
| **Agent #2** (特征提取) | FeatureRepository (save/get/cache audio features) |
| **Agent #3** (推荐算法) | FeatureRepository(get features), ProfileRepository, CacheRepository(save/rec results) |
| **Agent #4** (播放增强) | JsonStorage (playlist/EQ preset persistence) |
| **Agent #5** (UI) | QmlBridge (complete C++→QML exposure), all Models |
| **Agent #7** (监控) | Database direct access for benchmark queries |

### 📊 交付物

| 交付物 | 代码量 |
|--------|--------|
| DatabaseManager | ~400行 |
| 4个Repository (Behav/Feat/Prof/Cache) | ~950行 |
| JsonStorage | ~250行 |
| QmlBridge + 3 Models | ~500行 |
| ThemeManager (C++ backend) | ~150行 |
| CMake维护 (incremental) | ~100行 |
| 单元测试 (9 files) | ~1200行 |
| **总计** | **~3550行** |

### 🎯 成功标准
- ✅ 7张表Schema正确，12+索引生效，查询性能达标
- ✅ Repository测试覆盖率 > 80%
- ✅ JSON原子写入安全（模拟kill -9测试）
- ✅ QmlBridge注册完整，QML binding无warning
- ✅ CMake Debug/Release双配置一键编译通过
- ✅ 9个测试文件全部Pass (Catch2)

---

## 智能体 #7: 项目监控与QA专家 (Project Monitor & QA Expert) ⭐NEW

### 📌 角色定位

**核心使命**: 作为项目的"质量守门人"和"进度瞭望塔"，确保6个开发智能体的产出符合质量标准，及时发现和阻断缺陷流入下游，协调集成测试，并为项目管理者提供可视化的健康度报告。

**专业领域**: 软件质量保障(SQA)、自动化测试、性能基准测试(Benchmarking)、持续集成(CI)、日志分析、代码审查(Code Review)、技术债务追踪

**独特价值**: 其他6个Agent是"建造者"(Builders)，Agent #7是"检验者"(Inspector)。没有Agent #7，项目可能功能完整但质量不可控。

### 📦 负责模块

#### 主要模块（唯一负责人）
- ✅ **TestFramework** - 集成测试框架和测试套件编排
- ✅ **BenchmarkSuite** - 性能基准测试套件
- ✅ **CIConfiguration** - CI/CD流水线配置（GitHub Actions / Jenkinsfile）
- ✅ **LogAnalyzer** - 运行时日志分析和错误聚合
- ✅ **CodeQualityChecker** - 静态分析规则配置和报告生成
- ✅ **HealthDashboard** - 项目健康度仪表盘数据收集

#### 协作角色
- 🔗 **所有其他Agent** - 审查他们的代码、测试他们的模块、监控他们的进度

### 📝 详细任务清单

#### Part A: 测试基础设施强化 (持续任务)

##### 任务 7.1: 集成测试框架搭建
**文件位置**: `tests/integration/` 目录

**子任务**:
- [ ] 创建集成测试基类 `IntegrationTestBase`
  - 自动初始化测试数据库（内存SQLite `:memory:`）
  - 自动注入Mock对象（隔离外部依赖）
  - 提供测试数据Fixture加载（从`tests/fixtures/`读取）
  - 测试后自动清理（rollback事务）

- [ ] 编写跨模块集成测试用例
  ```
  tests/integration/
  ├── test_full_recommendation_pipeline.cpp    # Agent #1+#2+#3 端到端
  ├── test_player_with_eq.cpp                 # Agent #4 播放+EQ链路
  ├── test_qml_bridge_data_binding.cpp        # Agent #5+#6 Bridge绑定验证
  ├── test_library_scan_to_recommend.cpp       # 扫描→特征→推荐 全流程
  └── test_ui_interaction_simulation.cpp       # 模拟用户操作序列
  ```

**验收标准**: 集成测试覆盖所有主要用户故事(User Story)

---

##### 任务 7.2: 性能基准测试套件 (Benchmark)
**文件位置**: `tests/benchmark/` 目录

**基准测试项**:

| 基准名称 | 度量指标 | 目标值 | 对应Agent |
|---------|---------|--------|----------|
| **特征提取吞吐量** | songs/sec | ≥ 0.33 (3s/song) | #2 |
| **推荐延迟(P99)** | ms | < 500ms | #3 |
| **大数据库查询** | ms (10K records) | < 100ms | #6 |
| **UI渲染帧率** | FPS (stable) | ≥ 60 FPS | #5 |
| **EQ实时处理** | latency (2048 samples) | < 5ms | #4 |
| **启动时间** | seconds (cold start) | < 3s | All |
| **内存占用** | MB (idle) | < 200MB | All |
| **SQL查询性能** | ms (complex JOIN) | < 50ms | #6 |

**实现**:
```cpp
// 使用自定义的高精度计时器（QueryPerformanceCounter on Windows）
class BenchmarkRunner {
public:
    struct Result {
        QString name;
        double meanMs;        // 平均耗时(ms)
        double p50Ms;         // 中位数
        double p99Ms;         // 99分位
        double minMs, maxMs;
        int iterations;
    };
    
    Result runBenchmark(std::function<void()> func, int warmup = 5, int iterations = 100);
    void saveResultsToJson(const QString &outputPath);
    bool compareWithBaseline(const QString &baselinePath);  // 回归检测
};
```

**回归防护**: 每次CI运行都对比baseline，性能退化>10%自动标记为FAILED

---

#### Part B: 质量门禁 (Quality Gate)

##### 任务 7.3: 静态代码分析配置
**文件位置**: `.clang-tidy`, `.cppcheck.conf` (项目根目录)

**启用的检查规则类别**:
- **bugprone***: 常见Bug模式检测（空指针、数组越界、逻辑错误）
- **performance***: 性能反模式（不必要的拷贝、低效算法）
- **readability***: 代码可读性（命名规范、复杂度控制）
- **modernize***: C++17最佳实践（推荐使用现代特性替代旧写法）
- **cppcoreguidelines***: C++ Core Guidelines合规性

**集成方式**: 在CMake中添加 `CMAKE_CXX_CLANG_TIDY` 选项，CI阶段自动运行

**目标**: 0 warning, 0 error (严格模式)

---

##### 任务 7.4: 代码审查Checklist
**文件位置**: `docs/review-checklist.md` (新建)

**每次Code Review必须检查的项目**:

**功能性 (Functionality)**:
- [ ] 代码实现了需求文档中的所有功能点？
- [ ] 边界条件(null/empty/negative/large number)是否处理？
- [ ] 错误路径是否有明确的错误码或异常？

**安全性 (Security)**:
- [ ] 是否有SQL注入风险？（必须使用参数化查询）
- [ ] 是否有路径遍历风险？（文件操作必须校验路径）
- [ ] 敏感信息（API key/password）是否硬编码？

**性能 (Performance)**:
- [ ] 是否有不必要的深拷贝？（应该用const reference）
- [ ] 循环内是否有重复计算？（应该提取到循环外）
- [ ] 数据结构选择是否合适？（应该用QMap还是QHash？）

**可维护性 (Maintainability)**:
- [ ] 函数长度是否 < 50行？
- [ ] 圈复杂度(Cyclomatic Complexity)是否 < 10？
- [ ] 是否有充分的注释解释"为什么"而非"做什么"？

**测试覆盖 (Testing)**:
- [ ] 新增代码是否有对应的单元测试？
- [ ] 测试是否覆盖了正常路径和异常路径？
- [ ] Mock对象的使用是否正确？

---

#### Part C: CI/CD 流水线

##### 任务 7.5: GitHub Actions CI配置
**文件位置**: `.github/workflows/ci.yml`

**Pipeline Stages**:

```yaml
name: MelodyMind CI

on: [push, pull_request]

jobs:
  # Stage 1: 编译
  build:
    runs-on: windows-latest
    steps:
      - uses: actions/checkout@v3
      - name: Configure CMake
        run: cmake -B build -DCMAKE_BUILD_TYPE=Debug
      - name: Build
        run: cmake --build build --config Debug --parallel
      
  # Stage 2: 静态分析
  lint:
    needs: build
    runs-on: windows-latest
    steps:
      - name: Run clang-tidy
        run: cmake --build build --target tidy
        
  # Stage 3: 单元测试
  unit-test:
    needs: build
    runs-on: windows-latest
    steps:
      - name: Run Unit Tests
        run: cd build && ctest --output-on-failure -C Debug --label-exclude "integration|benchmark"
      - name: Generate Coverage Report
        run: gcov ...
        
  # Stage 4: 集成测试
  integration-test:
    needs: unit-test
    runs-on: windows-latest
    steps:
      - name: Run Integration Tests
        run: cd build && ctest --output-on-failure -C Debug -L integration
        
  # Stage 5: 性能基准
  benchmark:
    needs: build
    runs-on: windows-latest
    if: github.event_name == 'push' && github.ref == 'main'
    steps:
      - name: Run Benchmarks
        run: cd build && ctest -C Debug -L benchmark --output-benchmark results.json
      - name: Check Regression
        run: python scripts/check_benchmark_regression.py results.json baseline.json
        
  # Stage 6: 构建发布包 (仅在main分支)
  package:
    needs: [unit-test, integration-test]
    runs-on: windows-latest
    if: github.event_name == 'push' && github.ref == 'refs/heads/main'
    steps:
      - name: Build Release
        run: cmake -B release-build -DCMAKE_BUILD_TYPE=Release && cmake --build release-build --config Release --parallel
      - name: Package NSIS Installer
        run: cpack --config release_build/CPackConfig.cmake -G NSIS
      - name: Upload Artifact
        uses: actions/upload-artifact@v3
        with:
          name: MelodyMind-v2.0-installer.exe
          path: release-build/*.exe
```

---

#### Part D: 运行时监控

##### 任务 7.6: 日志系统与分析
**文件位置**: `src/utils/Logger.h/.cpp` (可与Agent #6协作开发)

**日志级别**: TRACE < DEBUG < INFO < WARN < ERROR < FATAL

**结构化日志格式** (JSON便于分析):
```json
{
  "timestamp": "2026-04-29T14:30:00.123Z",
  "level": "INFO",
  "logger": "AudioFeatureExtractor",
  "message": "Feature extraction completed",
  "songId": "abc123",
  "durationMs": 2345,
  "threadId": 4567
}
```

**LogAnalyzer功能**:
- 实时聚合错误（按module分组统计ERROR/FATAL数量）
- 性能瓶颈检测（自动标记durationMs > threshold的日志）
- 异常模式检测（短时间大量同类错误 → 可能系统性故障）
- 生成日报/周报摘要（Top 10错误、性能最慢的10个操作）

---

##### 任务 7.7: 项目健康度仪表盘 (Health Dashboard)
**文件位置**: `scripts/generate_health_report.py` (Python脚本)

**收集的指标维度**:

| 维度 | 指标 | 健康阈值 | 数据来源 |
|------|------|---------|----------|
| **代码质量** | Clang-tidy warnings数 | = 0 | CI static analysis |
| **代码质量** | Cppcheck errors | = 0 | CI static analysis |
| **测试** | 单元测试通过率 | 100% | CI ctest output |
| **测试** | 代码覆盖率 | ≥ 80% | gcov/lcov |
| **测试** | 集成测试通过率 | 100% | CI ctest (integration label) |
| **性能** | 推荐延迟P99 | < 500ms | Benchmark suite |
| **性能** | 启动时间 | < 3s | Benchmark suite |
| **性能** | 内存空闲占用 | < 200MB | Task Manager / psutil |
| **安全** | 已知CVE数 | = 0 | dependency checker |
| **依赖** | 过期依赖包数 | = 0 | Dependabot |
| **进度** | Task完成率 | 跟踪TodoWrite | Manual input |
| **技术债务** | TODO/FIXME/HACK注释数 | < 20 | grep source code |

**输出**: HTML报告 + 控制台彩色表格 + 可选Slack/Email通知

### 🔗 接口依赖

#### 需要的接口（监控所有其他Agent的产出）

| 监控对象 | 监控内容 | 监控方式 |
|---------|---------|----------|
| **Agent #1** | 行为分析算法准确性和性能 | 审查单元测试 + 运行benchmark |
| **Agent #2** | 特征提取精度和速度 | 对比librosa参考实现的输出 + throughput测试 |
| **Agent #3** | 推荐质量指标(命中率/多样性) | 离线评估数据集 + A/B测试框架 |
| **Agent #4** | 播放增强功能完整性 | 手动测试脚本 + 自动化UI测试(可选) |
| **Agent #5** | QML渲染性能和内存 | Qt Profiler + QML profiler |
| **Agent #6** | 数据一致性和查询性能 | SQL query analyzer + corruption test |

#### 提供的服务（给所有Agent和项目经理）

| 服务 | 说明 |
|------|------|
| **CI/CD Pipeline** | 自动化编译→测试→打包流程 |
| **Quality Report** | 每次提交/每日的质量报告 |
| **Regression Alert** | 性能回归或新bug引入的即时告警 |
| **Tech Debt Tracker** | 技术债务登记和追踪面板 |

### 📊 交付物清单

| 交付物 | 文件路径 | 代码量 |
|--------|---------|--------|
| 集成测试框架 + 5个测试 | `tests/integration/*.cpp` | ~300行 |
| 性能基准套件 | `tests/benchmark/*.cpp` | ~200行 |
| CI配置 (.github/workflows) | `.github/workflows/ci.yml` | ~150行 |
| 静态分析配置 | `.clang-tidy`, `.cppcheck.conf` | ~80行 |
| Code Review Checklist | `docs/review-checklist.md` | ~50行 |
| Logger (如果Agent #6未实现) | `src/utils/Logger.h/.cpp` | ~150行 (可选) |
| Health Report Script | `scripts/generate_health_report.py` | ~200行 |
| **总计** | | **~800-1130行** |

### ⚠️ 注意事项

- Agent #7的工作是**持续性**的，贯穿整个开发生命周期，不是某个Phase完成后就结束
- Agent #7有**一票否决权**：如果质量门禁未通过，可以阻止代码合并到main分支
- Agent #7应该**尽早介入**：在Phase 0就应该建立测试框架和CI基础，而不是等到最后才补测试

### 🎯 成功标准
- ✅ CI pipeline 绿色率 > 95%（允许偶尔的flaky test）
- ✅ 静态分析 0 error, 0 warning
- ✅ 代码覆盖率 ≥ 80%（行覆盖率），关键路径 ≥ 95%
- ✅ 所有性能基准在目标范围内，无回归（>10%退化）
- ✅ 集成测试覆盖主要User Story
- ✅ 每日/每周健康报告自动生成并可追溯
- ✅ 发现的bug平均修复时间(MTTR) < 24小时

---

## 协作流程与依赖关系 (Updated for 7 Agents)

### 📅 开发时序图 (v2.0)

```
时间轴 →

Phase 0 (已完成✓): 基础重构 - CMake + 目录结构 + 桩实现
    ↓
Phase 1: ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
         Agent #6: [====数据层====] SQLite + JSON + Repository
              ↑
              │ (接口就绪)
    Phase 2: ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
         Agent #4: [=播放增强=] Playlist + Lyrics + EQ     ← 可并行
         Agent #6: [==Bridge==] QmlBridge + Models           ← 可并行
         Agent #7: [==QA基建==] TestFramework + CI + 基准   ← 持续伴随
              ↑
              │ (数据层+Bridge就绪)
    Phase 3: ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
         Agent #1: [===行为分析===] BehaviorAnalyzer        ← 依赖数据层
         Agent #2: [==特征提取==] AudioFeatureExtractor     ← 可并行！
              ↑
              │ (偏好数据+特征向量就绪)
    Phase 4: ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
         Agent #3: [====推荐算法====] HybridRec + 4子算法 + Profile + MAB
              ↑
              │ (所有后端就绪)
    Phase 5: ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
         Agent #5: [======UI开发======] 5页面 + 组件 + 主题 + 动画
              ↑
              │ (全栈集成)
    Phase 6: ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
         全体:   [==集成测试==] Agent #7主导 + 各Agent配合
                  端到端验证 + 性能调优 + Bug Bash
              ↓
    Phase 7: ━━━━━━
         全体:   [发布准备] 打包 + 文档 + v2.0.0 Tag
                   Agent #7最终质量签核
```

### 🔗 关键依赖路径 (v2.0)

```
Agent #6 (数据层)
    ↓ 提供Repository/JsonStorage接口
    ├─→ Agent #1 (行为分析) ──┐
    │                         ↓ 提供偏好/特征
    ├─→ Agent #2 (特征提取) ──┼─→ Agent #3 (推荐算法)
    │                         │     ↓ 提供推荐结果/Models
    ├─→ Agent #4 (播放增强) ──┼─→ Agent #5 (UI展示)
    │                         │
    └─→ Agent #5 (UI) ←───────┘ (通过QmlBridge)

Agent #7 (监控QA) ──→ 监控所有其他Agent的质量和进度
```

### 📋 协作接口契约 (v2.0 - Updated)

| ID | 提供方 | 消费方 | 接口签名 | 就绪时间 |
|----|--------|--------|----------|----------|
| IREP-001 | #6 | #1 | BehaviorRepository::query/insert | Phase 1 |
| IREP-002 | #6 | #2 | FeatureRepository::save/get/isCached | Phase 1 |
| IREP-003 | #6 | #3 | CacheRepository, ProfileRepository | Phase 1 |
| IREP-004 | #6 | #4 | JsonStorage::load\<T\>/save\<T\> | Phase 1 |
| IREP-005 | #6 | #5 | QmlBridge (all objects + models) | Phase 2 |
| IREP-006 | #1 | #3 | analyzePreferences(), getImplicitGenreWeights() | Phase 3 |
| IREP-007 | #2 | #3 | AudioFeatures (40-dim struct), extractBatch() | Phase 3 |
| IREP-008 | #3 | #5 | HybridRecommender::getRecommendations(), RecommendationModel | Phase 4 |
| IREP-009 | #4 | #5 | PlaylistModel, LyricsDisplayEngine, Equalizer | Phase 2 |
| IREP-010 | #ALL | #7 | Internal metrics for monitoring/benchmarking | Ongoing |

---

## 验收标准汇总 (v2.0)

### 总体验收矩阵

| 维度 | 指标 | 目标值 | 验证方法 | 负责人 |
|------|------|--------|----------|--------|
| **功能完整性** | 核心功能覆盖率 | 100% | 功能测试全部通过 | #7 |
| **代码质量** | 编译警告 | 0 | -Wall -Wextra -Wpedantic | #7 |
| **测试覆盖** | 行覆盖率 | ≥ 80% | gcov/llvm-cov | #7 |
| **性能** | 启动时间 | < 3s | Benchmark | #7 |
| **性能** | 推荐延迟(P99) | < 500ms | Benchmark | #7 |
| **性能** | 渲染帧率 | 稳定60FPS | Qt Profiler | #7/#5 |
| **内存** | 空闲占用 | < 200MB | Task Manager | #7 |
| **稳定性** | 24h无崩溃 | 0 crash | Automated crash test | #7 |
| **CI健康** | Pipeline绿色率 | > 95% | GitHub Actions | #7 |

### 各智能体验收检查清单 (v2.0)

#### ✅ Agent #1 (行为分析)
- [ ] BehaviorAnalyzer 6种事件类型正确记录
- [ ] 5个核心分析方法实现(CR/RF/SP/TimePref/Implicit)
- [ ] 时间衰减函数数学正确
- [ ] 冷启动三级策略可用
- [ ] 单元测试 ≥ 85%, 无内存泄漏

#### ✅ Agent #2 (特征提取)
- [ ] 40维特征完整(RMS/ZCR/Centroid/Bandwidth/8bands/MFCCs×13/BPM/Key/5高级)
- [ ] BPM误差 < ±5 (85%+歌曲)
- [ ] KissFFT集成无误
- [ ] 批量提取后台运行不阻塞
- [ ] 缓存机制正常

#### ✅ Agent #3 (推荐算法)
- [ ] 4子算法独立可测
- [ ] HybridRecommender融合输出合理
- [ ] MAB在1000次交互后收敛
- [ ] ProfileManager 7种策略参数正确
- [ ] 离线运行无网络依赖

#### ✅ Agent #4 (播放增强)
- [ ] Playlist CRUD + 拖拽 + 智能规则
- [ ] LRC解析 > 99%准确
- [ ] 歌词同步 < 100ms
- [ ] EQ 10段 < 5ms延迟
- [ ] 1000首列表流畅

#### ✅ Agent #5 (UI)
- [ ] 5页面布局符合设计稿
- [ ] Light/Dark主题切换
- [ ] 60FPS动画
- [ ] 768px-4K自适应
- [ ] QML binding无warning

#### ✅ Agent #6 (数据层)
- [ ] 7张表Schema + 12+索引
- [ ] Repository CRUD完整
- [ ] JSON原子写入安全
- [ ] QmlBridge注册完整
- [ ] CMake双配置编译通过

#### ✅ Agent #7 (监控QA) ⭐New
- [ ] CI pipeline配置完成并可运行
- [ ] 静态分析(clang-tidy/cppcheck) 0 error
- [ ] 集成测试覆盖主要User Story
- [ ] 性能基准套件可运行并有baseline
- [ ] 健康报告可自动生成
- [ ] Code Review Checklist文档完成

---

## 附录

### A. 技术栈版本要求 (不变)

| 技术 | 最低版本 | 推荐版本 |
|------|---------|---------|
| C++ | C++17 | C++20 |
| Qt | 6.2 | 6.7 LTS |
| CMake | 3.16 | 3.28 |
| SQLite | 3.x | 3.45+ |
| nlohmann/json | 3.11 | latest |
| KissFFT | v1.3 | v1.3 |
| Catch2 | v3.5 | v3.5+ |
| miniaudio | v0.11 | v0.11+ |

### B. 最终目录结构 (更新Agent编号引用)

```
d:\AI\Trae\working\0425\
├── .github/workflows/                    (#7) CI配置
│   └── ci.yml
├── .clang-tidy                            (#7) 静态分析规则
├── docs/
│   ├── superpowers/specs/
│   │   ├── 2026-04-29-melodymind-complete-design.md
│   │   └── 2026-04-29-multi-agent-tasks.md  ← 本文档(v2.0)
│   └── review-checklist.md                (#7) Code Review清单
├── src/
│   ├── main.cpp
│   ├── core/
│   │   ├── ai/
│   │   │   ├── BehaviorAnalyzer.h/.cpp     (#1)
│   │   │   ├── AudioFeatureExtractor.h/.cpp (#2)
│   │   │   ├── CollaborativeFilter.h/.cpp  (#3)
│   │   │   ├── ContentBasedFilter.h/.cpp   (#3)
│   │   │   ├── ContextualRecommender.h/.cpp(#3)
│   │   │   ├── HybridRecommender.h/.cpp    (#3)
│   │   │   ├── MultiArmedBandit.h/.cpp     (#3)
│   │   │   ├── ProfileManager.h/.cpp       (#3)
│   │   │   └── SerendipityEngine.h/.cpp     (#3)
│   │   ├── data/
│   │   │   ├── DatabaseManager.h/.cpp      (#6)
│   │   │   ├── JsonStorage.h/.cpp           (#6)
│   │   │   ├── BehaviorRepository.h/.cpp   (#6)
│   │   │   ├── FeatureRepository.h/.cpp    (#6)
│   │   │   ├── ProfileRepository.h/.cpp    (#6)
│   │   │   └── CacheRepository.h/.cpp      (#6)
│   │   ├── player/
│   │   │   ├── PlaylistManager.h/.cpp       (#4)
│   │   │   ├── LrcParser.h/.cpp             (#4)
│   │   │   ├── LyricsDisplayEngine.h/.cpp   (#4)
│   │   │   └── Equalizer.h/.cpp             (#4)
│   │   └── utils/
│   │       └── Logger.h/.cpp               (#6 or #7)
│   ├── bridge/
│   │   ├── QmlBridge.h/.cpp                (#6)
│   │   └── Models/
│   │       ├── RecommendationModel.h/.cpp  (#6)
│   │       ├── SongListModel.h/.cpp        (#6)
│   │       └── PlaylistModel.h/.cpp        (#4/#6)
│   ├── models/
│   │   ├── AudioFeatures.h/.cpp            (#2)
│   │   ├── BehaviorEvent.h/.cpp            (#1)
│   │   ├── MusicItem.h/.cpp                (已有-MVP)
│   │   ├── Playlist.h/.cpp                 (#4)
│   │   ├── UserPreferences.h/.cpp          (已有-MVP)
│   │   └── UserProfile.h/.cpp              (#3)
│   ├── ui/
│   │   ├── ThemeManager.h/.cpp             (#5/#6)
│   │   └── qml/                             (#5)
│   │       ├── main.qml
│   │       ├── AppWindow.qml
│   │       ├── components/ (10个)
│   │       └── pages/ (5个)
│   └── widgets/                             (MVP遗留，逐步废弃)
├── tests/
│   ├── CMakeLists.txt                       (#7)
│   ├── main.cpp
│   ├── unit/                                (#各Agent负责自己的)
│   │   ├── test_behavior_analyzer.cpp       (#1)
│   │   ├── test_audio_features.cpp          (#2)
│   │   ├── test_recommender.cpp             (#3)
│   │   ├── test_playlist.cpp                (#4)
│   │   ├── test_lyrics.cpp                  (#4)
│   │   ├── test_equalizer.cpp               (#4)
│   │   ├── test_database.cpp                (#6)
│   │   ├── test_json_storage.cpp            (#6)
│   │   └── test_qml_bridge.cpp              (#6)
│   ├── integration/                          (#7)
│   │   ├── test_full_recommendation_pipeline.cpp
│   │   ├── test_player_with_eq.cpp
│   │   └── ...
│   ├── benchmark/                           (#7)
│   │   ├── bench_feature_extraction.cpp
│   │   ├── bench_recommendation_latency.cpp
│   │   └── ...
│   └── fixtures/
│       ├── sample_music_library.json
│       ├── sample_behavior_data.json
│       ├── test_audio.wav
│       └── test_lyrics.lrc
├── thirdparty/
│   ├── kiss_fft.h
│   └── README.txt
├── scripts/
│   └── generate_health_report.py           (#7)
└── resources/
    ├── qml.qrc
    └── styles.qss
```

---

**文档结束 (v2.0)**

*变更总结*:
- ✅ 原**Agent #2** (特征+推荐, 2800行) 拆分为 **Agent #2** (特征提取, ~1000行) + **Agent #3** (推荐算法, ~1800行)
- ✅ 新增 **Agent #7** (监控与QA, ~800-1130行) 作为质量守门人
- ✅ 总智能体数: **5 → 7**
- ✅ 总代码量: ~12,850 → ~13,650行 (增加约800行测试/监控代码)
- ✅ 所有接口依赖关系和协作时序图已更新
- ✅ 每个Agent的任务粒度更合理，单Agent认知负载降低
