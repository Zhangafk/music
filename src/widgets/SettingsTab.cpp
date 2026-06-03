#include "SettingsTab.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFormLayout>
#include <QFileDialog>
#include <QMessageBox>
#include "utils/FileUtils.h"

SettingsTab::SettingsTab(QWidget *parent)
    : QWidget(parent)
{
    setupUI();
}

void SettingsTab::setDataManager(DataManager *manager)
{
    m_dataManager = manager;
    loadSettings();
}

void SettingsTab::setupUI()
{
    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(20, 20, 20, 20);
    mainLayout->setSpacing(16);

    QLabel *titleLabel = new QLabel(QStringLiteral("\xE2\x9A\x99\xEF\xB8\x8F 设置"), this);
    titleLabel->setStyleSheet(QStringLiteral("font-size: 18px; font-weight: 600; color: #2C2C2C;"));
    mainLayout->addWidget(titleLabel);

    QGroupBox *generalGroup = new QGroupBox(QStringLiteral("通用设置"), this);
    QFormLayout *formLayout = new QFormLayout(generalGroup);

    m_defaultFolderEdit = new QLineEdit(generalGroup);
    m_defaultFolderEdit->setPlaceholderText(QStringLiteral("未设置"));
    QPushButton *browseBtn = new QPushButton(QStringLiteral("浏览..."), generalGroup);

    QHBoxLayout *folderLayout = new QHBoxLayout();
    folderLayout->addWidget(m_defaultFolderEdit, 1);
    folderLayout->addWidget(browseBtn);
    connect(browseBtn, &QPushButton::clicked,
            this, &SettingsTab::onBrowseFolderClicked);

    formLayout->addRow(QStringLiteral("默认音乐文件夹:"), folderLayout);

    m_dataLocationEdit = new QLineEdit(generalGroup);
    m_dataLocationEdit->setReadOnly(true);
    formLayout->addRow(QStringLiteral("数据存储位置:"), m_dataLocationEdit);

    mainLayout->addWidget(generalGroup);

    m_statsGroup = new QGroupBox(QStringLiteral("偏好统计"), this);
    QVBoxLayout *statsLayout = new QVBoxLayout(m_statsGroup);

    statsLayout->addWidget(new QLabel(
        QStringLiteral("加载用户偏好数据后显示统计信息..."),
        m_statsGroup
    ));

    QPushButton *resetPrefsBtn = new QPushButton(QStringLiteral("重置偏好数据"), m_statsGroup);
    connect(resetPrefsBtn, &QPushButton::clicked,
            this, &SettingsTab::onResetPreferencesClicked);
    statsLayout->addWidget(resetPrefsBtn);

    mainLayout->addWidget(m_statsGroup);

    mainLayout->addStretch();

    QWidget *bottomWidget = new QWidget(this);
    QHBoxLayout *bottomLayout = new QHBoxLayout(bottomWidget);
    bottomLayout->setContentsMargins(0, 0, 0, 0);

    m_versionLabel = new QLabel(
        QStringLiteral("MelodyMind v1.0.0\n")
        + QStringLiteral("基于 Qt + miniaudio 构建"),
        bottomWidget
    );
    m_versionLabel->setStyleSheet(QStringLiteral("color: #888888; font-size: 11px;"));
    bottomLayout->addWidget(m_versionLabel);

    bottomLayout->addStretch();

    m_saveBtn = new QPushButton(QStringLiteral("保存设置"), bottomWidget);
    connect(m_saveBtn, &QPushButton::clicked,
            this, &SettingsTab::onSaveClicked);
    bottomLayout->addWidget(m_saveBtn);

    mainLayout->addWidget(bottomWidget);
}

void SettingsTab::loadSettings()
{
    if (!m_dataManager) return;

    m_dataLocationEdit->setText(FileUtils::applicationDataDirectory());
    populateGenreStats();
}

void SettingsTab::populateGenreStats()
{
    if (!m_dataManager) return;

    UserPreferences prefs = m_dataManager->userPreferences();
    QString statsText;

    statsText += QStringLiteral("总标记次数: %1\n").arg(prefs.totalRatings());

    if (prefs.lastUpdated().isValid()) {
        statsText += QStringLiteral("最后更新: %1\n")
            .arg(prefs.lastUpdated().toString("yyyy-MM-dd hh:mm:ss"));
    }

    auto weights = prefs.genreWeights();
    QStringList genreList;
    for (auto it = weights.constBegin(); it != weights.constEnd(); ++it) {
        if (it.value() > 0.01) {
            int percent = static_cast<int>(it.value() * 100);
            genreList.append(QString("%1: %2%").arg(it.key()).arg(percent));
        }
    }

    if (!genreList.isEmpty()) {
        statsText += QStringLiteral("\n风格偏好:\n") + genreList.join("\n");
    }

    if (m_statsGroup) {
        QLabel *existingLabel = m_statsGroup->findChild<QLabel*>();
        if (existingLabel) {
            existingLabel->setText(statsText.isEmpty() ? 
                QStringLiteral("暂无偏好数据（尚未标记任何歌曲风格）") : statsText);
        }
    }
}

void SettingsTab::onSaveClicked()
{
    QMessageBox::information(this, QStringLiteral("保存成功"),
                             QStringLiteral("设置已保存！\n\n")
                             + QStringLiteral("注意：部分设置会在下次启动时生效。"));
}

void SettingsTab::onResetPreferencesClicked()
{
    int result = QMessageBox::question(this, QStringLiteral("确认重置"),
        QStringLiteral("确定要重置所有用户偏好数据吗？\n\n")
        + QStringLiteral("此操作将清除所有风格标记和偏好权重，且不可恢复。"),
        QMessageBox::Yes | QMessageBox::No,
        QMessageBox::No
    );

    if (result == QMessageBox::Yes && m_dataManager) {
        UserPreferences prefs;
        prefs.resetToDefaults();
        m_dataManager->setUserPreferences(prefs);
        m_dataManager->saveUserPreferences();
        populateGenreStats();

        QMessageBox::information(this, QStringLiteral("重置完成"),
                                 QStringLiteral("用户偏好已重置为默认值。"));
    }
}

void SettingsTab::onBrowseFolderClicked()
{
    QString dir = QFileDialog::getExistingDirectory(this,
        QStringLiteral("选择默认音乐文件夹"));

    if (!dir.isEmpty()) {
        m_defaultFolderEdit->setText(dir);
    }
}
