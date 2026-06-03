#ifndef BENCHMARK_RUNNER_H
#define BENCHMARK_RUNNER_H

#include <QObject>
#include <QString>
#include <QVector>
#include <QJsonObject>
#include <QJsonDocument>
#include <QFile>
#include <functional>
#include <chrono>
#include <algorithm>
#include <cmath>

class BenchmarkRunner : public QObject {
    Q_OBJECT
public:
    struct Result {
        QString name;
        double meanMs = 0.0;
        double p50Ms = 0.0;
        double p90Ms = 0.0;
        double p99Ms = 0.0;
        double minMs = 0.0;
        double maxMs = 0.0;
        int iterations = 0;
        bool passed = true;
        double targetMs = 0.0;
        
        QJsonObject toJson() const {
            QJsonObject obj;
            obj["name"] = name;
            obj["mean_ms"] = meanMs;
            obj["p50_ms"] = p50Ms;
            obj["p90_ms"] = p90Ms;
            obj["p99_ms"] = p99Ms;
            obj["min_ms"] = minMs;
            obj["max_ms"] = maxMs;
            obj["iterations"] = iterations;
            obj["passed"] = passed;
            obj["target_ms"] = targetMs;
            return obj;
        }
        
        static Result fromJson(const QJsonObject &obj) {
            Result r;
            r.name = obj["name"].toString();
            r.meanMs = obj["mean_ms"].toDouble();
            r.p50Ms = obj["p50_ms"].toDouble();
            r.p90Ms = obj["p90_ms"].toDouble();
            r.p99Ms = obj["p99_ms"].toDouble();
            r.minMs = obj["min_ms"].toDouble();
            r.maxMs = obj["max_ms"].toDouble();
            r.iterations = obj["iterations"].toInt();
            r.passed = obj["passed"].toBool();
            r.targetMs = obj["target_ms"].toDouble();
            return r;
        }
    };
    
    explicit BenchmarkRunner(QObject *parent = nullptr);
    
    Result runBenchmark(
        const QString &benchmarkName,
        std::function<void()> func,
        int warmup = 5,
        int iterations = 100,
        double maxAcceptableMs = 0.0
    );
    
    QVector<Result> runAllBenchmarks(
        const QVector<std::pair<QString, std::function<void()>>> &benchmarks,
        int warmup = 5,
        int iterations = 100
    );
    
    bool saveResultsToJson(const QVector<Result> &results, const QString &outputPath);
    QVector<Result> loadResultsFromJson(const QString &filePath);
    
    bool compareWithBaseline(
        const QVector<Result> &currentResults,
        const QString &baselinePath,
        double regressionThreshold = 1.10
    );
    
    void printSummaryTable(const QVector<Result> &results);

private:
    QVector<double> collectSamples(std::function<void()> func, int count);
    double calculatePercentile(const QVector<double> &samples, double percentile);
    double calculateMean(const QVector<double> &samples);
};

#endif // BENCHMARK_RUNNER_H
