# ADR-003: DeepSeek LLM 集成与流式响应架构设计

| 属性 | 值 |
|------|-----|
| 状态 | 已采纳 |
| 日期 | 2026-05-11 |
| 决策者 | 张子轩 |
| AI 工具 | Trae IDE (GLM-5v-Turbo) + WorkBuddy |

## 背景与问题

项目的 AI 功能需要从"本地关键词匹配"升级为"LLM 语义理解"。用户可以通过自然语言与播放器交互——

- "给我推荐几首适合下雨天听的歌"
- "我现在心情不好，来点治愈的"
- "找一些类似周杰伦风格的歌"

选择 DeepSeek API 的原因：兼容 OpenAI 格式、中文理解能力强、成本可控。需要设计一个既能做智能对话、又能流式输出（打字机效果）的服务层。

## AI 原始建议

> Trae 建议创建一个 `DeepSeekService` 类，完全兼容 OpenAI Chat Completions API：
> - 所有请求统一走 `sendRequest()` 方法
> - 使用 `QNetworkAccessManager` 发送 HTTP POST
> - 支持流式响应（SSE），通过 `onStreamingReply()` 处理 `data: [DONE]` 终止
> - 设计 6 个核心功能：chat / analyzeEmotion / recommendByEmotion / understandSearchQuery / generateScenarioPlaylist / smartRecommend
>
> AI 给出了完整的类声明，包含 96 行的头文件。

## 人工分析

### ✅ AI 方案中可取之处
- **API 兼容性设计**正确：通过 `m_baseUrl` 可配置，默认指向 `api.deepseek.com`，但可切换到任何 OpenAI 兼容端点（如 GLM-5v-Turbo 本地部署）
- **流式响应设计**关键：AI 在 `PendingRequest` 结构体中维护 `accumulatedResponse` 累积缓冲区，解决了 SSE 分片到达的拼接问题
- **功能划分合理**：6 个核心功能覆盖了音乐助手的典型场景，且每个功能的返回信号独立
- **请求队列设计**：`QMap<QNetworkReply*, PendingRequest>` 支持并发请求，每个请求追踪自己的状态

### ❌ AI 方案中的问题
1. **System Prompt 设计过于宽泛**：
   - AI 给的 System Prompt 长达 2000+ 字符，要求模型"同时扮演音乐推荐师、情绪分析师、歌词解读师"
   - 实测发现 prompt 过长会导致模型响应速度下降 30%，且容易产生"角色混淆"——在推荐音乐时突然开始分析歌词情绪

2. **错误处理不完善**：
   - AI 只处理了 HTTP 层面的错误（401/429/500），但未处理 JSON 解析失败的情况
   - DeepSeek API 有时会返回非 JSON 格式的错误信息（Nginx 502 页面），直接 `QJsonDocument::fromJson()` 会静默失败
   - 没有请求超时机制——如果 DeepSeek 服务器无响应，UI 会永久处于"加载中"

3. **流式响应的 UI 同步问题**：
   - AI 的 `chatResponse(response, isComplete)` 信号在 `isComplete=false` 时用于增量更新
   - 但没有考虑 QML 端 ListView 在快速追加文本时的性能问题——每收到一个 chunk 就触发一次完整的 ListView 重绘
   - `onStreamingReply()` 中没有限流（throttle），网络条件好时可能每秒触发 50+ 次 UI 更新

4. **API Key 硬编码风险**：
   - AI 最初在构造函数中硬编码了默认 API Key——这在代码审阅中被发现并修正
   - 安全隐患：即使后来改为 QSettings 持久化，Git 历史中仍可能残留硬编码 Key

### 🔧 我的修正/补充
1. **System Prompt 分层设计**：

   ```
   System Prompt = 角色定义（固定）+ 当前任务指令（动态注入）
   ```
   每次 API 调用时根据 `requestType` 动态拼接任务指令，避免单一长 prompt 导致的角色混淆。

2. **三层错误处理**：
   ```
   Layer 1: HTTP 错误码解析 → 用户可理解的错误提示
   Layer 2: JSON 解析容错 → 尝试从非 JSON 响应中提取有用信息
   Layer 3: 请求超时 → QTimer 30s 超时自动取消请求
   ```

3. **流式响应限流**：在 QML 端使用 `Timer` 做 80ms 的批量渲染（而非每 chunk 渲染），减少 DOM 操作次数。

4. **移除硬编码 Key**：在 Git 提交前使用 `git filter-branch` 清除历史中的 Key，改用 QSettings + 用户手动配置。

## 最终决策

采用 `DeepSeekService` 作为 AI 推理层，核心架构：

- **网络层**：`QNetworkAccessManager` + SSE 流式解析
- **请求追踪**：`PendingRequest` 结构体维护每个请求的状态（requestType / accumulatedResponse / context）
- **System Prompt**：角色定义固定 + 任务指令动态拼接
- **错误处理**：HTTP → JSON → Timeout 三层防护
- **信号系统**：每个功能有独立的完成信号（`chatResponse` / `emotionAnalyzed` / `recommendationsReady` 等），方便 QML 端针对性处理

## 后果

### ✅ 正面影响
- 用户输入"心情不好" → DeepSeek 分析情绪为"melancholy" → 推荐舒缓音乐，整个流程语义准确
- 流式响应实现了打字机效果，用户体验接近 ChatGPT
- API 端点可切换设计为后续迁移到 GLM-5v-Turbo 本地部署预留了灵活性

### ⚠️ 需关注的风险
- DeepSeek API 的可用性依赖网络，离线场景需要完全降级到本地规则引擎
- 当前 `recommendByEmotion` 每次请求会发送全量歌曲库摘要，库 > 500 首时 token 消耗过大
- 流式响应的 QML 渲染优化在极端网络延迟下仍有卡顿可能