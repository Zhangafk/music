# ADR-004: QML 数据绑定模型选择——ListModel vs JS Array

| 属性 | 值 |
|------|-----|
| 状态 | 已采纳（纠错后） |
| 日期 | 2026-05-11 |
| 决策者 | 张子轩 |
| AI 工具 | Trae IDE (GLM-5v-Turbo) + WorkBuddy |

## 背景与问题

在实现歌曲列表展示（`LibraryPage.qml`）和推荐列表（`HomePage.qml`）时，C++ 端通过 `QmlBridge` 的信号 `scanCompleted(int count, const QVariantList &songList)` 将扫描结果传递给 QML。QML 端需要将这些歌曲数据渲染为可滚动的列表，支持点击播放。

当时面临两种数据绑定方式的选择：
1. **`ListModel`**：QML 原生数据模型，支持 `model.role` 语法
2. **JS Array**：JavaScript 原生数组，通过 `modelData.xxx` 访问

## AI 原始建议

> 在 `HomePage.qml` 中，Trae 给出的推荐列表 delegate 代码使用了 `model.title` / `model.artist` / `model.albumArt` 等方式访问数据：
>
> ```qml
> ListView {
>     model: qmlBridge.recommendationList  // JS Array
>     delegate: Rectangle {
>         Text { text: model.title }      // ❌ 实际应为 modelData.title
>         Text { text: model.artist }     // ❌ 实际应为 modelData.artist
>     }
> }
> ```
>
> 在 AI 助手的对话界面（`AIAssistantPage.qml`）中，AI 甚至建议使用 JS 数组的 `.append()` / `.get()` 方法操作聊天历史。

## 人工分析

### ✅ AI 方案中可取之处
- 使用 JS Array 作为 ListView 的 model 确实是合法的 QML 语法，且性能在 1000 条以内可接受
- 在 C++ 端使用 `QVariantList` 直接传递数据避免了额外的 `ListModel` 构造开销

### ❌ AI 方案中的问题
1. **数据访问语法错误（核心 bug）**：
   - **QML 关键规则**：当 `ListView` 的 `model` 是 JS Array 时，delegate 中必须用 `modelData.xxx` 访问数据，而非 `model.xxx`
   - `model.xxx` 仅在 `model` 是 `ListModel` 时有效
   - 这个错误导致所有列表项显示 "undefined"，歌曲名显示为 "Unknown"——这是用户反馈的"5大问题"之首

2. **AI 产生了"幻觉 API"**：
   - JS Array 没有 `.append()` 和 `.get()` 方法（那是 `ListModel` 的方法）
   - AI 在同一个 QML 文件中混用了两种模型的 API，导致运行时 `TypeError: array.append is not a function`

3. **没有解释两种模型的取舍**：
   - `ListModel`：支持 `model.role` / `.append()` / `.set()` / `.remove()`，数据操作方便但需要在 QML 侧手动构建
   - JS Array：C++ 端直接传递，简单高效，但 delegate 用 `modelData` 且不支持动态增删（需替换整个数组）
   - AI 没有评估两种方案并给出选择理由，而是混用了两种方案

### 🔧 我的修正/补充
1. **统一语法规则**：遍历所有 6 个 QML 文件，将 JS Array ListView delegate 中的 `model.xxx` 全部替换为 `modelData.xxx`
2. **AI 助手界面重构**：将 `AIAssistantPage.qml` 中的聊天历史从 JS Array 改为 `ListModel`，因为聊天历史需要频繁追加消息（流式响应），`ListModel.append()` 更高效
3. **建立 QML 开发规范**：在 WorkBuddy MEMORY.md 中记录——
   ```
   JS数组作ListView model时: delegate中用 modelData.xxx
   ListModel作model时: delegate中用 model.xxx
   Connections的target为null时: 添加 ignoreUnknownSignals: true
   ```
   这样在后续开发中 AI 能直接引用这些规范，避免重复犯错

## 最终决策

**场景决定模型选择**：

| 场景 | 模型 | 理由 |
|------|------|------|
| C++ 一次性推送的歌曲列表 | JS Array + `modelData` | 性能最优，不需要频繁修改 |
| AI 助手聊天历史 | `ListModel` + `model.role` | 需要流式追加消息，`ListModel.append()` 高效 |
| 播放队列 | JS Array + `modelData` | C++ 端维护队列，QML 只读展示 |

## 后果

### ✅ 正面影响
- 修复后所有列表正确显示中文歌曲名、艺术家、封面图
- 将 QML 关键规则写入 MEMORY.md 后，后续 AI 交互中不再出现同类错误——验证了"结构化上下文"的价值
- 明确了两种模型的适用场景，代码风格统一

### ⚠️ 需关注的风险
- 随着歌曲库增长（> 2000 首），JS Array 一次性传递可能导致 UI 线程阻塞，需要分页加载
- `ListModel` 在 QML 侧的 `.get()` / `.set()` 是 O(n) 操作，大批量修改时仍需从 C++ 侧替换整个模型