#include "BottomTabBar.h"
#include <QPushButton>
#include <QHBoxLayout>

BottomTabBar::BottomTabBar(QWidget *parent)
    : QWidget(parent)
{
    setupUI();
    applyStyles();
}

BottomTabBar::TabIndex BottomTabBar::currentIndex() const
{
    return m_currentIndex;
}

void BottomTabBar::setCurrentIndex(TabIndex index)
{
    if (m_currentIndex != index) {
        m_currentIndex = index;
        if (m_buttonGroup) {
            m_buttonGroup->button(static_cast<int>(index))->setChecked(true);
        }
        emit tabChanged(index);
    }
}

void BottomTabBar::setupUI()
{
    setFixedHeight(48);
    setStyleSheet(QStringLiteral("background: #FFFFFF; border-top: 1px solid #F5F1E8;"));

    QHBoxLayout *layout = new QHBoxLayout(this);
    layout->setContentsMargins(20, 4, 20, 4);
    layout->setSpacing(0);

    m_buttonGroup = new QButtonGroup(this);
    m_buttonGroup->setExclusive(true);

    struct TabInfo {
        QString icon;
        QString text;
        TabIndex index;
    };

    QList<TabInfo> tabs = {
        { QStringLiteral("\xF0\x9F\x8F\xA0"), QStringLiteral("首页"), TabIndex::Home },
        { QStringLiteral("\xF0\x9F\x93\x9A"), QStringLiteral("音乐库"), TabIndex::Library },
        { QStringLiteral("\xE2\xAD\x90"), QStringLiteral("推荐"), TabIndex::Recommend },
        { QStringLiteral("\xE2\x9A\x99\xEF\xB8\x8F"), QStringLiteral("设置"), TabIndex::Settings }
    };

    for (const auto &tab : tabs) {
        QPushButton *button = new QPushButton(this);
        button->setText(tab.icon + QStringLiteral("\n") + tab.text);
        button->setCheckable(true);
        button->setFixedSize(80, 42);
        button->setCursor(Qt::PointingHandCursor);

        m_buttonGroup->addButton(button, static_cast<int>(tab.index));
        layout->addWidget(button);

        connect(button, &QPushButton::toggled, this, [this, tab](bool checked) {
            if (checked) {
                m_currentIndex = tab.index;
                emit tabChanged(tab.index);
            }
        });
    }

    layout->addStretch();

    m_buttonGroup->button(static_cast<int>(TabIndex::Home))->setChecked(true);
}

void BottomTabBar::applyStyles()
{
    QString style = R"(
        QPushButton {
            border: none;
            background: transparent;
            color: #AAAAAA;
            font-size: 11px;
            font-weight: normal;
            text-align: center;
            padding: 4px 8px;
            border-radius: 6px;
        }
        QPushButton:hover {
            background: #F5F1E8;
            color: #888888;
        }
        QPushButton:checked {
            color: #B8956A;
            font-weight: 600;
        }
    )";

    setStyleSheet(style);
}
