#include "BenchmarkRunner.h"
#include <QDebug>
#include <QJsonArray>
#include <algorithm>
#include <numeric>

using namespace std::chrono;

BenchmarkRunner::BenchmarkRunner(QObject *parent)
    : QObject(parent) {
}

BenchmarkRunner::Result BenchmarkRunner::runBenchmark(
    const QString &benchmarkName,
    std::function<void()> func,
    int warmup,
    int iterations,
    double maxAcceptableMs
) {
    Result result;
    result.name = benchmarkName;
    result.targetMs = maxAcceptableMs;
    
    qDebug() << "[Benchmark] Running:" << benchmarkName 
             << "(warmup=" << warmup << ", iterations=" << iterations << ")";
    
    if (warmup > 0) {
        for (int i = 0; i < warmup; ++i) {
            func();
        }
    }
    
    QVector<double> samples = collectSamples(func, iterations);
    
    if (samples.isEmpty()) {
        qWarning() << "[Benchmark] No samples collected for:" << benchmarkName;
        return result;
    }
    
    result.iterations = iterations;
    result.meanMs = calculateMean(samples);
    result.minMs = *std::min_element(samples.begin(), samples.end());
    result.maxMs = *std::max_element(samples.begin(), samples.end());
    result.p50Ms = calculatePercentile(samples, 50.0);
    result.p90Ms = calculatePercentile(samples, 90.0);
    result.p99Ms = calculatePercentile(samples, 99.0);
    
    if (maxAcceptableMs > 0) {
        result.passed = (result.p99Ms <= maxAcceptableMs);
        
        if (!result.passed) {
            qWarning() << "[Benchmark] FAILED:" << benchmarkName 
                       << "- P99(" << result.p99Ms << "ms) exceeds target (" 
                       << maxAcceptableMs << "ms)";
        } else {
            qDebug() << "[Benchmark] PASSED:" << benchmarkName 
                     << "- P99:" << result.p99Ms << "ms (target:" << maxAcceptableMs << "ms)";
        }
    } else {
        qDebug() << "[Benchmark] Completed:" << benchmarkName 
                 << "- Mean:" << result.meanMs << "ms, P99:" << result.p99Ms << "ms";
    }
    
    return result;
}

QVector<BenchmarkRunner::Result> BenchmarkRunner::runAllBenchmarks(
    const QVector<std::pair<QString, std::function<void()>>> &benchmarks,
    int warmup,
    int iterations
) {
    QVector<Result> results;
    
    for (const auto &bench : benchmarks) {
        Result result = runBenchmark(bench.first, bench.second, warmup, iterations);
        results.append(result);
    }
    
    printSummaryTable(results);
    
    return results;
}

bool BenchmarkRunner::saveResultsToJson(
    const QVector<Result> &results,
    const QString &outputPath
) {
    QJsonArray resultsArray;
    
    for (const auto &result : results) {
        resultsArray.append(result.toJson());
    }
    
    QJsonObject rootObj;
    rootObj["timestamp"] = QDateTime::currentDateTime().toString(Qt::ISODate);
    rootObj["benchmarks"] = resultsArray;
    
    QJsonDocument doc(rootObj);
    QFile file(outputPath);
    
    if (file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        file.write(doc.toJson(QJsonDocument::Indented));
        file.close();
        
        qDebug() << "[Benchmark] Results saved to:" << outputPath;
        return true;
    }
    
    qWarning() << "[Benchmark] Cannot save results to:" << outputPath;
    return false;
}

QVector<BenchmarkRunner::Result> BenchmarkRunner::loadResultsFromJson(const QString &filePath) {
    QVector<Result> results;
    
    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        qWarning() << "[Benchmark] Cannot open baseline file:" << filePath;
        return results;
    }
    
    QByteArray data = file.readAll();
    file.close();
    
    QJsonDocument doc = QJsonDocument::fromJson(data);
    
    if (!doc.isObject()) {
        qWarning() << "[Benchmark] Invalid JSON in baseline file";
        return results;
    }
    
    QJsonObject rootObj = doc.object();
    QJsonArray resultsArray = rootObj["benchmarks"].toArray();
    
    for (const auto &value : resultsArray) {
        results.append(Result::fromJson(value.toObject()));
    }
    
    return results;
}

bool BenchmarkRunner::compareWithBaseline(
    const QVector<Result> &currentResults,
    const QString &baselinePath,
    double regressionThreshold
) {
    QVector<Result> baselineResults = loadResultsFromJson(baselinePath);
    
    if (baselineResults.isEmpty()) {
        qWarning() << "[Benchmark] Empty or missing baseline file";
        return true;
    }
    
    bool allPassed = true;
    
    for (const auto &current : currentResults) {
        bool foundBaseline = false;
        
        for (const auto &baseline : baselineResults) {
            if (baseline.name == current.name) {
                foundBaseline = true;
                
                double regressionRatio = (baseline.meanMs > 0) 
                    ? (current.meanMs / baseline.meanMs) 
                    : 1.0;
                
                bool isRegression = (regressionRatio > regressionThreshold);
                
                if (isRegression) {
                    allPassed = false;
                    qWarning() << "[Benchmark] REGRESSION DETECTED:" << current.name
                               << "| Baseline:" << baseline.meanMs << "ms"
                               << "| Current:" << current.meanMs << "ms"
                               << "| Ratio:" << QString::number(regressionRatio, 'f', 2) + "x";
                } else {
                    qDebug() << "[Benchmark] OK:" << current.name
                             << "| Ratio:" << QString::number(regressionRatio, 'f', 2) + "x";
                }
                
                break;
            }
        }
        
        if (!foundBaseline) {
            qDebug() << "[Benchmark] No baseline for:" << current.name << "(new benchmark?)";
        }
    }
    
    return allPassed;
}

void BenchmarkRunner::printSummaryTable(const QVector<Result> &results) {
    qDebug() << "\n========================================";
    qDebug() << "       BENCHMARK RESULTS SUMMARY";
    qDebug() << "========================================";
    qDebug() << QString("%1 | %2 | %3 | %4 | %5")
                  .arg("Benchmark", -30)
                  .arg("Mean(ms)", -10)
                  .arg("P50(ms)", -9)
                  .arg("P99(ms)", -9)
                  .arg("Status", -8);
    qDebug() << "----------------------------------------";
    
    for (const auto &r : results) {
        QString status = r.passed ? "✅ PASS" : "❌ FAIL";
        qDebug() << QString("%1 | %2 | %3 | %4 | %5")
                      .arg(r.name, -30)
                      .arg(r.meanMs, -10, 'f', 3)
                      .arg(r.p50Ms, -9, 'f', 3)
                      .arg(r.p99Ms, -9, 'f', 3)
                      .arg(status, -8);
    }
    
    qDebug() << "========================================\n";
}

QVector<double> BenchmarkRunner::collectSamples(std::function<void()> func, int count) {
    QVector<double> samples;
    samples.reserve(count);
    
    for (int i = 0; i < count; ++i) {
        auto start = high_resolution_clock::now();
        
        func();
        
        auto end = high_resolution_clock::now();
        auto duration = duration_cast<microseconds>(end - start);
        
        samples.append(static_cast<double>(duration.count()) / 1000.0); // Convert to ms
    }
    
    return samples;
}

double BenchmarkRunner::calculatePercentile(const QVector<double> &samples, double percentile) {
    if (samples.isEmpty()) return 0.0;
    
    QVector<double> sorted = samples;
    std::sort(sorted.begin(), sorted.end());
    
    double index = (percentile / 100.0) * (sorted.size() - 1);
    int lower = static_cast<int>(std::floor(index));
    int upper = static_cast<int>(std::ceil(index));
    
    if (lower == upper || upper >= sorted.size()) {
        return sorted[lower];
    }
    
    double fraction = index - lower;
    return sorted[lower] * (1.0 - fraction) + sorted[upper] * fraction;
}

double BenchmarkRunner::calculateMean(const QVector<double> &samples) {
    if (samples.isEmpty()) return 0.0;
    
    double sum = std::accumulate(samples.begin(), samples.end(), 0.0);
    return sum / samples.size();
}
