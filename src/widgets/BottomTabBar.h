#ifndef BOTTOMTABBAR_H
#define BOTTOMTABBAR_H

#include <QWidget>
#include <QButtonGroup>

class BottomTabBar : public QWidget
{
    Q_OBJECT

public:
    enum class TabIndex {
        Home = 0,
        Library = 1,
        Recommend = 2,
        Settings = 3
    };

    explicit BottomTabBar(QWidget *parent = nullptr);

    TabIndex currentIndex() const;

public slots:
    void setCurrentIndex(TabIndex index);

signals:
    void tabChanged(TabIndex index);

private:
    void setupUI();
    void applyStyles();

    QButtonGroup *m_buttonGroup = nullptr;
    TabIndex m_currentIndex = TabIndex::Home;
};

#endif // BOTTOMTABBAR_H
