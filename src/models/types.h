#ifndef TYPES_H
#define TYPES_H

#include <QString>
#include <QStringList>
#include <QMap>
#include <QVector>

struct TimeSlotPreference {
    QString name;
    double percentage = 0.0;
};

enum class ActivityLevel {
    Light,
    Moderate,
    Heavy
};

#endif // TYPES_H
