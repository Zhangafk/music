#ifndef SERENDIPITYENGINE_H
#define SERENDIPITYENGINE_H

#include <QObject>

class SerendipityEngine : public QObject {
    Q_OBJECT
public:
    explicit SerendipityEngine(QObject *parent = nullptr);
};

#endif
