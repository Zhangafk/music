# MelodyMind UI 优化实施计划

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** 修复乱码和QML错误，重构AppWindow拆分页面到独立文件，美化UI样式

**Architecture:** 将 `AppWindow.qml` 中的内联页面提取到 `src/qml/pages/` 下的独立文件，使用 `Loader` 动态加载；统一使用 `ThemeManager.qml`；修复所有QML运行时错误

**Tech Stack:** Qt5, QML, Qt Quick Controls 2.12

---

## 文件结构变更

**修改文件：**
- `src/qml/AppWindow.qml` — 精简为导航+页面容器框架
- `qml.qrc` — 更新资源映射，使用独立页面文件
- `src/qml/pages/HomePage.qml` — 完善首页内容
- `src/qml/pages/LibraryPage.qml` — 完善音乐库页面
- `src/qml/pages/PlaylistPage.qml` — 完善播放列表页面
- `src/qml/pages/LyricsPage.qml` — 完善歌词页面
- `src/qml/pages/SettingsPage.qml` — 完善设置页面
- `src/qml/widgets/BottomPlayerBar.qml` — 修复playerController引用
- `src/qml/widgets/LeftNavigationPane.qml` — 修复并完善导航

**关键约束：**
- 保持与现有C++后端（QmlBridge）的兼容性
- 不修改C++代码
- 保持暗黑/亮色主题切换功能

---

## Task 1: 修复中文乱码问题

**问题：** `src/qml/pages/` 下的多个QML文件中中文字符显示为乱码（`����`）

**Files:**
- Modify: `src/qml/pages/LibraryPage.qml`
- Modify: `src/qml/pages/PlaylistPage.qml`
- Modify: `src/qml/pages/LyricsPage.qml`
- Modify: `src/qml/pages/SettingsPage.qml`

- [ ] **Step 1: 检查并修复 LibraryPage.qml 乱码**

使用SearchReplace将所有乱码字符替换为正确的中文字符：
- `���ֿ�` → `音乐库`
- `���������������ҡ�ר��...` → `搜索歌曲、歌手、专辑...`
- `?` → `🔍` (视图切换按钮)
- `�л����б���ͼ` / `�л���������ͼ` → `切换为列表视图` / `切换为网格视图`
- `����ѡ��` → `排序选项`
- `ȫ��` → `全部`
- `������` / `��` → `按歌名 升序` / `降序`
- `��������` → `按艺术家`
- `��ר��` → `按专辑`
- `��ʱ��` → `按时长`
- `������ʱ��` → `按添加时间`
- `�����Ŵ���` → `按播放次数`
- `�� %1 ��` → `共 %1 首`
- `���޸���...` → `暂无歌曲，点击扫描按钮导入音乐`

- [ ] **Step 2: 修复 PlaylistPage.qml 乱码**

- `�����б�` → `播放列表`
- `�½��б�` → `新建列表`
- `����` → `导入`
- `����` → `导出`
- `���� M3U �ļ�...` → `导入 M3U 文件...`
- `���� PLS �ļ�...` → `导入 PLS 文件...`
- `�� %1 �׸���` → `%1 首歌曲`
- `?` → `⋮` (更多按钮)
- `���ܹ���` → `智能管理`
- `���?` → `清空`
- `ѡ��һ�������б�` → `选择一个播放列表`
- `�����б�Ϊ��...` → `播放列表为空，拖拽歌曲到此处或使用智能管理功能`
- `�� ������ѡ��һ�������б�` → `← 在左侧选择一个播放列表`
- `�½������б�` → `新建播放列表`
- `���벥���б�����` → `输入播放列表名称`
- `���ܹ���༭��?` → `智能管理编辑器`
- `ɸѡ����` → `筛选条件`
- `���?` → `风格`
- `BPM��Χ:` → `BPM范围:`
- `�������?` → `发行年份:`
- `����:` → `其他:`
- `ֻ��ʾ��ϲ��` → `只显示我喜欢的`
- `�ų��������?` → `排除已播放的`
- `Ӧ��Ԥ��ģ��` → `应用预设模板`
- `�������?` → `最近添加`
- `�����` → `最常播放`
- `�����ܰ�` → `探索发现`
- `��δ����` → `从未播放`
- `������` → `重命名`
- `�����б�` → `复制列表`
- `ɾ���б�` → `删除列表`
- `��ϲ��������` → `我喜欢的音乐`
- `����רעBGM` → `工作专注BGM`
- `�˶�ȼ��` → `运动燃脂`
- `�����ܰ�` → `每周新发现`
- `��ҹ����` → `深夜放松`

- [ ] **Step 3: 修复 LyricsPage.qml 乱码**

- `?? ���?` → `🎤 歌词`
- `��С����` → `缩小字体`
- `�Ŵ�����` → `放大字体`
- `��׼` → `标准`
- `ȫ��` → `全屏`
- `˫��` → `双语`
- `?` → `✕` (关闭按钮)
- `���޸��?` → `暂无歌词`
- `��ǰ���ŵĸ���û�п��õĸ���ļ�?` → `当前播放的歌曲没有可用的歌词文件`

- [ ] **Step 4: 修复 SettingsPage.qml 乱码**

- `����` → `设置`
- `����������...` → `搜索设置项...`
- `ͨ������` → `通用设置`
- `��������:` → `界面语言:`
- `��������` / `English` / `�ձ��Z` → `简体中文` / `English` / `日本語`
- `����ģʽ:` → `主题模式:`
- `����ϵͳ` / `ǳɫģʽ` / `��ɫģʽ` → `跟随系统` / `浅色模式` / `深色模式`
- `������Ϊ:` → `启动行为:`
- `�ָ��ϴ�״̬` / `��ʾ��ҳ` / `��ʾ���ֿ�` → `恢复上次状态` / `显示首页` / `显示音乐库`
- `��������֪ͨ` → `启用桌面通知`
- `��С����ϵͳ����` → `最小化到系统托盘`
- `��������` → `播放设置`
- `�����?` → `音频输出:`
- `Ĭ���豸` / `������` / `����` → `默认设备` / `扬声器` / `耳机`
- `��������:` → `音质选择:`
- `����Ʒ��` / `��Ʒ��` / `��׼Ʒ��` / `��ʡ����` → `无损品质` / `高品质` / `标准品质` / `节省流量`
- `�������뵭��:` → `淡入淡出:`
- `����ʱ��ͣϵͳ��Ч` → `来电时暂停系统音效`
- `������ (EQ)` → `均衡器 (EQ)`
- `Ԥ��:` → `预设:`
- `ƽ̹ Flat` / `�ŵ� Classical` / `���� Pop` / `ҡ�� Rock` / `��ʿ Jazz` / `���� Electronic` / `���� Vocal` / `������ǿ BassBoost` / `������ǿ TrebleBoost` / `�ֳ� Live` → `平坦 Flat` / `古典 Classical` / `流行 Pop` / `摇滚 Rock` / `爵士 Jazz` / `电子 Electronic` / `人声 Vocal` / `低音增强 BassBoost` / `高音增强 TrebleBoost` / `现场 Live`
- `����` → `重置`
- `AI �Ƽ�����` → `AI 推荐设置`
- `�㷨Ȩ�ص���` → `算法权重调整`
- `�û��������?` → `用户标签偏好`
- `רע����` / `�˶�����` / `��ҹ����` / `��ĩ����` / `���ɾ���` / `˯������` → `专注工作` / `运动健身` / `深夜放松` / `周末派对` / `通勤路上` / `睡前助眠`
- `���ݹ���` → `数据管理`
- `���������ļ���...` → `导入音乐文件夹...`
- `�����û�����...` → `导出用户数据...`
- `�������?` → `清除缓存`
- `���ݿ�λ��:` → `数据库位置:`
- `���?..` → `浏览...`
- `����` → `关于`
- `AI �������ֲ�����` → `AI 智能音乐播放器`
- `�汾��:` → `版本号:`
- `Qt�汾:` → `Qt版本:`
- `������:` → `编译器:`
- `�ܹ�:` → `架构:`
- `������` → `检查更新`
- `�鿴��Դ����` → `查看开源许可`
- `? 2026 MelodyMind Team. All rights reserved.` → `© 2026 MelodyMind Team. All rights reserved.`
- `ȷ���������?` → `确认清除缓存?`
- `ȷ��Ҫ������л���������...` → `确认要清除所有缓存数据吗？这将删除歌词缓存、推荐历史等，但不会影响音乐库和播放列表。`

---

## Task 2: 修复 QML 运行时错误

**Files:**
- Modify: `src/qml/AppWindow.qml`
- Modify: `src/qml/widgets/BottomPlayerBar.qml`

- [ ] **Step 1: 修复 `setEqualizerEnabled` 和 `setCurrentTheme` 不存在的问题**

在 `AppWindow.qml` 中，找到调用这些方法的代码，添加存在性检查或注释掉：

```qml
// 替换前:
qmlBridge.setEqualizerEnabled(true)
// 替换后:
if (qmlBridge.setEqualizerEnabled !== undefined) {
    qmlBridge.setEqualizerEnabled(true)
}
```

- [ ] **Step 2: 修复 `QString` 未定义错误**

`QString` 是C++类型，QML中不可用。将所有 `QString(...)` 替换为 QML 的 `String(...)`：

```qml
// 替换前:
text: QString("共 %1 首歌曲").arg(qmlBridge.scannedSongsList.length)
// 替换后:
text: "共 " + qmlBridge.scannedSongsList.length + " 首歌曲"
```

- [ ] **Step 3: 修复 `progressBarDetail` 未定义**

在 `AppWindow.qml` 中搜索 `progressBarDetail`，如果该组件不存在，添加定义或移除引用。

- [ ] **Step 4: 修复 `onScanProgress` 连接错误**

`Connections` 中引用了不存在的信号。检查 `QmlBridge` 中实际可用的信号并修正。

- [ ] **Step 5: 修复 BottomPlayerBar.qml 中的 `playerController` 引用问题**

当前 `BottomPlayerBar.qml` 中使用了 `playerController` 对象，但实际应该直接调用 `qmlBridge` 的方法。需要将 `playerController` 的调用改为直接调用 `qmlBridge`。

---

## Task 3: 重构 AppWindow.qml — 提取页面到独立文件

**Files:**
- Modify: `src/qml/AppWindow.qml`
- Modify: `src/qml/pages/HomePage.qml`
- Modify: `src/qml/pages/LibraryPage.qml`
- Modify: `src/qml/pages/PlaylistPage.qml`
- Modify: `src/qml/pages/LyricsPage.qml`
- Modify: `src/qml/pages/SettingsPage.qml`

- [ ] **Step 1: 创建新的精简版 AppWindow.qml 框架**

新的 `AppWindow.qml` 只包含：
- 窗口定义和主题管理器引用
- 左侧导航栏（使用 `LeftNavigationPane`）
- 底部播放栏（使用 `BottomPlayerBar`）
- 主内容区使用 `StackView` 或 `Loader` 加载页面
- 全局对话框和快捷键

```qml
import QtQuick 2.12
import QtQuick.Controls 2.12
import QtQuick.Layouts 1.12
import QtQuick.Dialogs 1.3
import "theme"

ApplicationWindow {
    id: appWindow
    visible: true
    width: 1280
    height: 900
    minimumWidth: 1024
    minimumHeight: 768
    title: qsTr("MelodyMind v4.0 - AI智能音乐播放器")
    color: themeManager.backgroundPrimary

    // 引用全局主题
    ThemeManager { id: themeManager }

    // 当前页面状态
    property string currentPage: "home"

    // 文件对话框
    FileDialog {
        id: musicFolderDialog
        title: "选择音乐文件夹"
        folder: shortcuts.home
        selectFolder: true
        onAccepted: {
            var selectedPath = fileUrl.toString().replace("file:///", "")
            qmlBridge.scanMusicLibrary(selectedPath)
            currentPage = "library"
        }
    }

    // 左侧导航
    LeftNavigationPane {
        id: leftNav
        anchors.left: parent.left
        anchors.top: parent.top
        anchors.bottom: bottomBar.top
        onPageSelected: function(page) {
            currentPage = page
            if (page === "library" && qmlBridge.scannedSongsList.length === 0) {
                musicFolderDialog.open()
            }
        }
    }

    // 主内容区 - 使用Loader加载页面
    Loader {
        id: pageLoader
        anchors.left: leftNav.right
        anchors.right: parent.right
        anchors.top: parent.top
        anchors.bottom: bottomBar.top
        source: getPageSource(currentPage)
    }

    function getPageSource(page) {
        switch(page) {
            case "home": return "qrc:/qml/pages/HomePage.qml"
            case "library": return "qrc:/qml/pages/LibraryPage.qml"
            case "recommendation": return "qrc:/qml/pages/RecommendPage.qml"
            case "playlist": return "qrc:/qml/pages/PlaylistPage.qml"
            case "lyrics": return "qrc:/qml/pages/LyricsPage.qml"
            case "settings": return "qrc:/qml/pages/SettingsPage.qml"
            default: return "qrc:/qml/pages/HomePage.qml"
        }
    }

    // 底部播放栏
    BottomPlayerBar {
        id: bottomBar
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: parent.bottom
    }
}
```

- [ ] **Step 2: 完善 HomePage.qml**

将 `AppWindow.qml` 中的首页内容提取到 `HomePage.qml`，并修复所有引用：
- 使用 `themeManager` 引用（通过 `AppWindow` 的上下文或导入）
- 保持推荐网格和最近播放列表的功能
- 添加缺失的 `formatDuration` 函数

- [ ] **Step 3: 完善 LibraryPage.qml**

- 修复乱码后的完整音乐库页面
- 保持搜索、扫描、列表展示功能
- 确保与 `qmlBridge` 的连接正常

- [ ] **Step 4: 创建 RecommendPage.qml**

当前没有独立的推荐页面文件，需要创建：
- 从 `AppWindow.qml` 中提取推荐页面内容
- 包含AI推荐刷新功能和推荐卡片展示

- [ ] **Step 5: 完善其他页面**

- `PlaylistPage.qml` — 播放列表管理
- `LyricsPage.qml` — 歌词显示
- `SettingsPage.qml` — 设置页面

---

## Task 4: 更新 qml.qrc 资源文件

**Files:**
- Modify: `qml.qrc`

- [ ] **Step 1: 更新资源映射**

确保所有独立页面文件都被正确包含：

```xml
<RCC>
    <qresource prefix="/qml">
        <file alias="AppWindow.qml">src/qml/AppWindow.qml</file>
        <file alias="ThemeManager.qml">src/qml/theme/ThemeManager.qml</file>
        
        <!-- Pages -->
        <file alias="pages/HomePage.qml">src/qml/pages/HomePage.qml</file>
        <file alias="pages/LibraryPage.qml">src/qml/pages/LibraryPage.qml</file>
        <file alias="pages/PlaylistPage.qml">src/qml/pages/PlaylistPage.qml</file>
        <file alias="pages/LyricsPage.qml">src/qml/pages/LyricsPage.qml</file>
        <file alias="pages/SettingsPage.qml">src/qml/pages/SettingsPage.qml</file>
        <file alias="pages/RecommendPage.qml">src/qml/pages/RecommendPage.qml</file>
        
        <!-- Widgets -->
        <file alias="widgets/BottomPlayerBar.qml">src/qml/widgets/BottomPlayerBar.qml</file>
        <file alias="widgets/LeftNavigationPane.qml">src/qml/widgets/LeftNavigationPane.qml</file>
        
        <!-- Components -->
        <file alias="components/MusicCard.qml">src/qml/components/MusicCard.qml</file>
        <file alias="components/SearchBar.qml">src/qml/components/SearchBar.qml</file>
        <file alias="components/SongListItemDelegate.qml">src/qml/components/SongListItemDelegate.qml</file>
        <file alias="components/RecommendationCardDelegate.qml">src/qml/components/RecommendationCardDelegate.qml</file>
        <file alias="components/RecentSongListItemDelegate.qml">src/qml/components/RecentSongListItemDelegate.qml</file>
        
        <!-- Images -->
        <file alias="images/default-cover.png">resources/images/default-cover.png</file>
        <file alias="images/default-album.png">resources/images/default-album.png</file>
        <file alias="images/default-playlist.png">resources/images/default-playlist.png</file>
    </qresource>
</RCC>
```

---

## Task 5: UI 美化优化

**Files:**
- Modify: `src/qml/theme/ThemeManager.qml`
- Modify: `src/qml/widgets/LeftNavigationPane.qml`
- Modify: `src/qml/widgets/BottomPlayerBar.qml`

- [ ] **Step 1: 优化导航栏样式**

- 添加选中项的高亮动画
- 优化图标和文字的对齐
- 添加悬停效果

- [ ] **Step 2: 优化底部播放栏**

- 修复进度条显示
- 优化播放控制按钮样式
- 添加音量控制滑块美化

- [ ] **Step 3: 统一页面过渡动画**

在 `AppWindow.qml` 中为 `Loader` 添加页面切换动画：

```qml
Loader {
    id: pageLoader
    // ...
    
    Behavior on opacity {
        NumberAnimation { duration: 200 }
    }
    
    onSourceChanged: {
        opacity = 0
        timer.restart()
    }
    
    Timer {
        id: timer
        interval: 200
        onTriggered: pageLoader.opacity = 1
    }
}
```

---

## Task 6: 编译验证

**Files:**
- 使用现有构建脚本

- [ ] **Step 1: 运行构建脚本**

执行 `build-v2/build_qt5.bat` 或相应的构建命令来验证修改后的代码是否能正常编译。

- [ ] **Step 2: 运行程序验证**

启动 `build-v2/bin/MelodyMind.exe`，检查：
- 页面切换是否正常
- 中文显示是否正确
- QML 警告是否减少
- 主题切换是否正常

---

## Self-Review Checklist

- [ ] 所有乱码字符都已替换为正确的中文
- [ ] `QString` 已替换为 QML 兼容的字符串操作
- [ ] `AppWindow.qml` 已精简为框架，页面逻辑已提取
- [ ] `qml.qrc` 已更新，包含所有新页面
- [ ] `BottomPlayerBar.qml` 中的 `playerController` 引用已修复
- [ ] 所有页面文件都能独立加载
- [ ] 编译无错误
- [ ] 运行时无 QML 错误
