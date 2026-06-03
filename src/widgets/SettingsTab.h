#ifndef SETTINGSTAB_H
#define SETTINGSTAB_H

#include <QWidget>
#include <QLineEdit>
#include <QPushButton>
#include <QLabel>
#include <QGroupBox>
#include "core/DataManager.h"

class SettingsTab : public QWidget
{
    Q_OBJECT

public:
    explicit SettingsTab(QWidget *parent = nullptr);

    void setDataManager(DataManager *manager);

private slots:
    void onSaveClicked();
    void onResetPreferencesClicked();
    void onBrowseFolderClicked();

private:
    void setupUI();
    void loadSettings();
    void populateGenreStats();

    DataManager *m_dataManager = nullptr;

    QLineEdit *m_defaultFolderEdit = nullptr;
    QLineEdit *m_dataLocationEdit = nullptr;
    QPushButton *m_saveBtn = nullptr;
    QGroupBox *m_statsGroup = nullptr;
    QLabel *m_versionLabel = nullptr;
};

#endif // SETTINGSTAB_H
