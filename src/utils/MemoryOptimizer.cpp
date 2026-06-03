#include "MemoryOptimizer.h"
#include <QDebug>
#ifdef Q_OS_WIN
#include <windows.h>
#include <psapi.h>
#endif

MemoryOptimizer::MemoryOptimizer(QObject *parent)
    : QObject(parent)
    , m_cleanupTimer(new QTimer(this))
{
    connect(m_cleanupTimer, &QTimer::timeout, this, &MemoryOptimizer::performOptimization);
}

MemoryOptimizer::~MemoryOptimizer()
{
    stopOptimization();
}

void MemoryOptimizer::startOptimization(int intervalMinutes)
{
    m_cleanupTimer->start(intervalMinutes * 60 * 1000);
    qDebug() << "[MemoryOptimizer] Started, interval:" << intervalMinutes << "minutes";
}

void MemoryOptimizer::stopOptimization()
{
    m_cleanupTimer->stop();
    qDebug() << "[MemoryOptimizer] Stopped";
}

qint64 MemoryOptimizer::currentMemoryUsage() const
{
#ifdef Q_OS_WIN
    PROCESS_MEMORY_COUNTERS pmc;
    GetProcessMemoryInfo(GetCurrentProcess(), &pmc, sizeof(pmc));
    return pmc.WorkingSetSize / 1024;  // Convert to KB
#else
    return 0;  // Non-Windows platform not supported yet
#endif
}

void MemoryOptimizer::optimizeNow()
{
    performOptimization();
}

void MemoryOptimizer::performOptimization()
{
    qDebug() << "[MemoryOptimizer] Starting cleanup...";
    qint64 beforeMem = currentMemoryUsage();
    
    compactMemory();
    
    qint64 afterMem = currentMemoryUsage();
    qint64 freed = beforeMem - afterMem;
    
    emit optimizationCompleted(freed);
    
    if (afterMem > MEMORY_WARNING_THRESHOLD) {
        emit memoryWarning(afterMem, MEMORY_WARNING_THRESHOLD);
        qWarning() << "[MemoryOptimizer] WARNING: High memory usage:" << afterMem << "KB";
    }
    
    qDebug() << "[MemoryOptimizer] Cleanup complete. Freed:" << freed << "KB";
}

void MemoryOptimizer::compactMemory()
{
#ifdef Q_OS_WIN
    SetProcessWorkingSetSize(GetCurrentProcess(), -1, -1);
#endif
}
