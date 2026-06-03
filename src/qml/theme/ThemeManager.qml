import QtQuick 2.12

QtObject {
    id: themeManager

    property bool isDarkMode: false

    // ========== 主色调 (橙红系) ==========
    readonly property color accent: "#f97316"
    readonly property color accentLight: "#fb923c"
    readonly property color accentDark: "#ea580c"
    readonly property color accentPressed: "#c2410c"

    // ========== 半透明辅助色 ==========
    readonly property color accentDim: Qt.rgba(0.976, 0.451, 0.086, 0.1)   // accent 10%
    readonly property color accentSemi: Qt.rgba(0.976, 0.451, 0.086, 0.2)  // accent 20%
    readonly property color accentActive: Qt.rgba(0.976, 0.451, 0.086, 0.3) // accent 30%

    // ========== 渐变色（AI助手页等使用） ==========
    readonly property color gradientStart: "#667eea"
    readonly property color gradientEnd: "#764ba2"

    // ========== 语义色 ==========
    readonly property color dangerColor: "#ff4757"
    readonly property color warningColor: "#ff9800"
    readonly property color successColor: "#22c55e"
    readonly property color starColor: "#FFD700"
    readonly property color hoverBackgroundColor: isDarkMode ? "#2A2A2A" : "#f0f0f5"

    // ========== 背景 ==========
    readonly property color backgroundPrimary: isDarkMode ? "#0A0A0A" : "#FFFFFF"
    readonly property color backgroundSecondary: isDarkMode ? "#141414" : "#F5F5F5"
    readonly property color backgroundTertiary: isDarkMode ? "#1E1E1E" : "#EEEEEE"
    readonly property color surfaceColor: isDarkMode ? "#2A2A2A" : "#FAFAFA"
    readonly property color cardBg: isDarkMode ? "#1A1A1A" : "#FFFFFF"

    // ========== 文字 ==========
    readonly property color textPrimary: isDarkMode ? "#FFFFFF" : "#333333"
    readonly property color textSecondary: isDarkMode ? "#AAAAAA" : "#666666"
    readonly property color textMuted: isDarkMode ? "#666666" : "#999999"
    readonly property color textInverse: "#FFFFFF"

    // ========== 边框/分割线 ==========
    readonly property color borderColor: isDarkMode ? "#333333" : "#E0E0E0"
    readonly property color dividerColor: isDarkMode ? "#2A2A2A" : "#EBEBEB"

    // ========== 导航栏 ==========
    readonly property color navBgColor: isDarkMode ? "#0D0D0D" : "#F8F8F8"
    readonly property color navTextColor: isDarkMode ? "#999999" : "#666666"
    readonly property color navTextActive: accent
    readonly property color navHoverBg: isDarkMode ? "#1A1A1A" : "#EEEEEE"

    // ========== Toast ==========
    readonly property color toastSuccess: "#f97316"
    readonly property color toastWarning: "#FF9500"
    readonly property color toastError: "#FF3B30"
    readonly property color toastInfo: "#007AFF"

    // ========== 覆盖层 ==========
    readonly property color darkOverlay: "#99000000"
    readonly property color lightOverlay: "#D9FFFFFF"

    // ========== 歌词专用色（固定暗色，不随主题切换） ==========
    readonly property color lyricsActiveLine: accent
    readonly property color lyricsPastLine: "#44FFFFFF"
    readonly property color lyricsFutureLine: "#77FFFFFF"
    readonly property color lyricsTranslation: "#99FFFFFF"
    readonly property color lyricsBackground: "#0a0a14"

    // ========== 字号 ==========
    readonly property int fontSizeMicro: 9
    readonly property int fontSizeTiny: 11
    readonly property int fontSizeSmall: 12
    readonly property int fontSizeBody: 13
    readonly property int fontSizeNav: 14
    readonly property int fontSizeSection: 16
    readonly property int fontSizeLarge: 18
    readonly property int fontSizeTitle: 20
    readonly property int fontSizeHero: 26
    readonly property int fontSizeBanner: 28
    readonly property int fontSizeHeadline: 24

    // ========== 间距 ==========
    readonly property int spacingMicro: 2
    readonly property int spacingTiny: 4
    readonly property int spacingSmall: 8
    readonly property int spacingSix: 6
    readonly property int spacingMedium: 12
    readonly property int spacingLarge: 16
    readonly property int spacingXLarge: 24
    readonly property int spacingPage: 32

    readonly property int paddingSmall: 8
    readonly property int paddingNormal: 12
    readonly property int paddingLarge: 16
    readonly property int paddingXLarge: 24
    readonly property int pageMargin: 20

    // ========== 圆角 ==========
    readonly property int radiusButton: 4
    readonly property int radiusSmall: 4
    readonly property int radiusCard: 8
    readonly property int radiusLarge: 12
    readonly property int radiusCover: 6
    readonly property int radiusPill: 18

    // ========== 布局尺寸 ==========
    readonly property int leftNavWidth: 200
    readonly property int bottomBarHeight: 70
    readonly property int titleBarHeight: 50
    readonly property int toolBarHeight: 52
    readonly property int inputHeight: 32
    readonly property int searchRowHeight: 56
    readonly property int logoAreaHeight: 60
    readonly property int navItemHeight: 40
    readonly property int navItemHeightSmall: 36
    readonly property int miniPlayerHeight: 56
    readonly property int songRowHeightLarge: 64
    readonly property int songRowHeightXLarge: 72
    readonly property int coverSizeSmall: 32
    readonly property int coverSizeMedium: 44
    readonly property int coverSizeLarge: 48
    readonly property int coverSizeXLarge: 180
    readonly property int miniPlayerWidth: 320
    readonly property int miniPlayerCoverSize: 180

    // ========== 按钮尺寸 ==========
    readonly property int buttonSizeIcon: 28
    readonly property int buttonSizeSmall: 32
    readonly property int buttonSizeTool: 32
    readonly property int buttonSizeMedium: 36
    readonly property int buttonSizePrimary: 40
    readonly property int buttonSizeLarge: 40
    readonly property int buttonSizeTextH: 28

    // ========== 卡片尺寸 ==========
    readonly property int cardWidth: 160
    readonly property int cardHeight: 200
    readonly property int cardHeightRecommend: 180
    readonly property int listItemHeight: 44
    readonly property int listItemWidth: 44
    readonly property int tagChipHeight: 24
    readonly property int sliderHeight: 6

    function toggleTheme() {
        isDarkMode = !isDarkMode
    }
}
