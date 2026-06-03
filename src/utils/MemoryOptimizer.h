#ifndef MEMORYOPTIMIZER_H
#define MEMORYOPTIMIZER_H

#include <QObject>
#include <QTimer>

class MemoryOptimizer : public QObject {
    Q_OBJECT
    
public:
    explicit MemoryOptimizer(QObject *parent = nullptr);
    ~MemoryOptimizer();
    
    void startOptimization(int intervalMinutes = 30);
    void stopOptimization();
    void optimizeNow();
    
    qint64 currentMemoryUsage() const;
    
signals:
    void optimizationCompleted(qint64 memoryFreed);
    void memoryWarning(qint64 currentUsage, qint64 threshold);
    
private slots:
    void performOptimization();
    
private:
    void compactMemory();
    
    QTimer *m_cleanupTimer;
    static const qint64 MEMORY_WARNING_THRESHOLD = 200 * 1024;  // 200MB warning threshold
};

#endif // MEMORYOPTIMIZER_H
