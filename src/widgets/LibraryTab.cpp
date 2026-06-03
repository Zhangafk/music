#include "LibraryTab.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QFileDialog>
#include <QMessageBox>
#include <QMenu>
#include <QInputDialog>
#include <QComboBox>

LibraryTab::LibraryTab(QWidget *parent)
    : QWidget(parent)
{
    setupUI();
}

void LibraryTab::setDataManager(DataManager *manager)
{
    m_dataManager = manager;
    refreshSongList();
}

void LibraryTab::setMusicScanner(MusicScanner *scanner)
{
    m_musicScanner = scanner;
    if (m_musicScanner) {
        connect(m_musicScanner, &MusicScanner::scanProgress,
                this, &LibraryTab::onScanProgress);
        connect(m_musicScanner, &MusicScanner::scanCompleted,
                this, &LibraryTab::onScanCompleted);
    }
}

void LibraryTab::setGenreTagger(GenreTagger *tagger)
{
    m_genreTagger = tagger;
}

void LibraryTab::refreshSongList()
{
    if (m_dataManager) {
        populateTable(m_dataManager->musicLibrary());
    }
}

void LibraryTab::setupUI()
{
    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(20, 20, 20, 20);
    mainLayout->setSpacing(12);

    QWidget *toolbarWidget = new QWidget(this);
    QHBoxLayout *toolbarLayout = new QHBoxLayout(toolbarWidget);
    toolbarLayout->setContentsMargins(0, 0, 0, 0);

    m_folderPathEdit = new QLineEdit(toolbarWidget);
    m_folderPathEdit->setPlaceholderText(QStringLiteral("选择要扫描的音乐文件夹..."));
    m_folderPathEdit->setReadOnly(true);
    toolbarLayout->addWidget(m_folderPathEdit, 1);

    m_selectFolderBtn = new QPushButton(QStringLiteral("选择文件夹"), toolbarWidget);
    connect(m_selectFolderBtn, &QPushButton::clicked,
            this, &LibraryTab::onSelectFolderClicked);
    toolbarLayout->addWidget(m_selectFolderBtn);

    m_scanBtn = new QPushButton(QStringLiteral("扫描音乐库"), toolbarWidget);
    m_scanBtn->setEnabled(false);
    connect(m_scanBtn, &QPushButton::clicked,
            this, &LibraryTab::onScanClicked);
    toolbarLayout->addWidget(m_scanBtn);

    mainLayout->addWidget(toolbarWidget);

    m_songTable = new QTableWidget(this);
    m_songTable->setColumnCount(5);
    m_songTable->setHorizontalHeaderLabels({
        QStringLiteral("标题"), QStringLiteral("艺术家"),
        QStringLiteral("时长"), QStringLiteral("风格"), QStringLiteral("路径")
    });
    m_songTable->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
    m_songTable->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
    m_songTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_songTable->setSelectionMode(QAbstractItemView::SingleSelection);
    m_songTable->setAlternatingRowColors(true);
    m_songTable->setContextMenuPolicy(Qt::CustomContextMenu);

    connect(m_songTable, &QTableWidget::cellDoubleClicked,
            this, &LibraryTab::onSongDoubleClicked);
    connect(m_songTable, &QTableWidget::customContextMenuRequested,
            this, &LibraryTab::onCustomContextMenuRequested);

    mainLayout->addWidget(m_songTable, 1);

    m_statusLabel = new QLabel(QStringLiteral("就绪"), this);
    m_statusLabel->setStyleSheet(QStringLiteral("color: #888888; font-size: 12px;"));
    mainLayout->addWidget(m_statusLabel);
}

void LibraryTab::populateTable(const QList<MusicItem> &songs)
{
    m_songTable->setRowCount(0);

    for (const auto &song : songs) {
        int row = m_songTable->rowCount();
        m_songTable->insertRow(row);

        m_songTable->setItem(row, 0, new QTableWidgetItem(song.title()));
        m_songTable->setItem(row, 1, new QTableWidgetItem(song.artist()));

        int secs = song.durationSeconds();
        QString durationStr = QString("%1:%2")
            .arg(secs / 60, 2, 10, QChar('0'))
            .arg(secs % 60, 2, 10, QChar('0'));
        m_songTable->setItem(row, 2, new QTableWidgetItem(durationStr));

        QTableWidgetItem *genreItem = new QTableWidgetItem(song.genre());
        if (song.genre().isEmpty()) {
            genreItem->setText(QStringLiteral("未分类"));
            genreItem->setForeground(QColor("#AAAAAA"));
        }
        m_songTable->setItem(row, 3, genreItem);

        m_songTable->setItem(row, 4, new QTableWidgetItem(song.filePath()));
        m_songTable->item(row, 4)->setForeground(QColor("#888888"));
    }

    m_statusLabel->setText(QStringLiteral("共 %1 首歌曲").arg(songs.size()));
}

void LibraryTab::onSelectFolderClicked()
{
    QString dir = QFileDialog::getExistingDirectory(
        this, QStringLiteral("选择音乐文件夹"),
        m_currentFolderPath.isEmpty() ? QDir::homePath() : m_currentFolderPath
    );

    if (!dir.isEmpty()) {
        m_currentFolderPath = dir;
        m_folderPathEdit->setText(dir);
        m_scanBtn->setEnabled(true);
    }
}

void LibraryTab::onScanClicked()
{
    if (!m_musicScanner || m_currentFolderPath.isEmpty()) {
        return;
    }

    if (!m_dataManager->musicLibrary().isEmpty()) {
        int result = QMessageBox::question(
            this,
            QStringLiteral("确认重新扫描"),
            QStringLiteral("当前音乐库已有 %1 首歌曲。\n\n").arg(m_dataManager->musicLibrary().size())
            + QStringLiteral("重新扫描将会清空当前列表并重新加载。\n\n")
            + QStringLiteral("确定要继续吗？"),
            QMessageBox::Yes | QMessageBox::No,
            QMessageBox::No
        );

        if (result != QMessageBox::Yes) {
            m_scanBtn->setEnabled(true);
            return;
        }
    }

    m_scanBtn->setEnabled(false);
    m_statusLabel->setText(QStringLiteral("正在扫描..."));
    m_musicScanner->scanDirectory(m_currentFolderPath);
}

void LibraryTab::onScanProgress(int current, int total, const QString &fileName)
{
    m_statusLabel->setText(QStringLiteral("正在扫描 (%1/%2): %3")
        .arg(current).arg(total).arg(fileName));
}

void LibraryTab::onScanCompleted(int totalFound, const QList<MusicItem> &songs)
{
    m_dataManager->clearMusicLibrary();

    for (const auto &song : songs) {
        m_dataManager->addSong(song);
    }
    m_dataManager->saveMusicLibrary();

    refreshSongList();

    m_statusLabel->setText(QStringLiteral("扫描完成，共发现 %1 首歌曲").arg(totalFound));
    m_scanBtn->setEnabled(true);

    QMessageBox::information(this, QStringLiteral("扫描完成"),
                             QStringLiteral("共发现 ") + QString::number(totalFound) +
                             QStringLiteral(" 首歌曲！\n\n音乐库已更新。"));
}

void LibraryTab::onSongDoubleClicked(int row, int column)
{
    Q_UNUSED(column)

    if (!m_dataManager || row < 0 || row >= m_dataManager->musicLibrary().size()) {
        return;
    }

    MusicItem song = m_dataManager->musicLibrary().at(row);
    emit songSelected(song);
}

void LibraryTab::onCustomContextMenuRequested(const QPoint &pos)
{
    Q_UNUSED(pos)

    QModelIndex index = m_songTable->indexAt(pos);
    if (!index.isValid()) return;

    int row = index.row();
    if (row < 0 || row >= m_dataManager->musicLibrary().size()) return;

    m_contextMenuSong = m_dataManager->musicLibrary().at(row);

    QMenu contextMenu(this);
    QAction *tagAction = contextMenu.addAction(QStringLiteral("标记风格..."));
    QAction *selectedAction = contextMenu.exec(m_songTable->mapToGlobal(pos));

    if (selectedAction == tagAction) {
        onTagSongActionTriggered();
    }
}

void LibraryTab::onTagSongActionTriggered()
{
    showTagDialog(m_contextMenuSong);
}

void LibraryTab::showTagDialog(const MusicItem &song)
{
    if (!m_genreTagger || !m_dataManager) return;

    QStringList genres = GenreTagger::availableGenres();
    bool ok;
    QString selectedGenre = QInputDialog::getItem(this,
        QStringLiteral("标记风格 - %1").arg(song.title()),
        QStringLiteral("请选择音乐风格："),
        genres,
        genres.indexOf(song.genre()),
        false,
        &ok
    );

    if (ok && !selectedGenre.isEmpty()) {
        MusicItem mutableSong = song;
        bool isNewTag = song.genre().isEmpty() || song.genre() != selectedGenre;

        if (m_genreTagger->tagSong(mutableSong, selectedGenre)) {
            m_dataManager->updateSong(mutableSong);
            m_dataManager->saveMusicLibrary();

            if (isNewTag) {
                UserPreferences prefs = m_dataManager->userPreferences();
                m_genreTagger->updatePreferencesForTag(prefs, selectedGenre, isNewTag);
                m_dataManager->setUserPreferences(prefs);
                m_dataManager->saveUserPreferences();
            }

            refreshSongList();
        }
    }
}
