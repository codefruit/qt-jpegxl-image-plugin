#include "benchmark_results.h"

#include <QFileInfo>
#include <QTextStream>

#include <algorithm>

static QStringList sizeCategories = {"small", "medium", "large"};

BenchmarkResults::BenchmarkResults()
{
}

void BenchmarkResults::addResult(const ImageInfo& info)
{
    m_results.append(info);
}

void BenchmarkResults::printSummary() const
{
    QTextStream out(stdout);

    out << "\n=== JPEG XL Plugin Test Results ===\n";

    out << QString("Total tested images: %1\n").arg(getTotalImagesCount());
    out << QString("Successfully loaded: %1\n").arg(getSuccessfulLoadsCount());
    out << QString("Failed: %1\n").arg(getFailedLoadsCount());
    out << QString("Success rate: %1%\n").arg(getSuccessfulLoadsCount() * 100.0 / getTotalImagesCount(), 0, 'f', 1);
    out << QString("Average load time: %1\n").arg(formatTime(static_cast<qint64>(getAverageLoadTime())));
}

void BenchmarkResults::printCategoryStatistics() const
{
    QTextStream out(stdout);

    // By size categories
    out << "\n=== BY SIZE CATEGORIES ===\n";
    for (const QString& size : sizeCategories) {
        auto results = getResultsBySize(size);
        if (results.isEmpty()) continue;

        double avgTime = getAverageLoadTimeBySize(size);
        out << QString("%1: %2 images, %3 average\n")
               .arg(size.leftJustified(8))
               .arg(QString::number(results.size()).rightJustified(3))
               .arg(formatTime(static_cast<qint64>(avgTime)));
    }
}

QVector<ImageInfo> BenchmarkResults::getResultsBySize(const QString& sizeCategory) const
{
    QVector<ImageInfo> filtered;
    for (const ImageInfo& info : m_results) {
        if (info.sizeCategory == sizeCategory && info.loadSuccess) {
            filtered.append(info);
        }
    }
    return filtered;
}

double BenchmarkResults::getAverageLoadTime() const
{
    if (m_results.isEmpty()) return 0.0;

    qint64 total = 0;
    int count = 0;
    for (const ImageInfo& info : m_results) {
        if (info.loadSuccess) {
            total += info.loadTimeNs;
            count++;
        }
    }
    return count > 0 ? static_cast<double>(total) / count : 0.0;
}

double BenchmarkResults::getAverageLoadTimeBySize(const QString& sizeCategory) const
{
    auto results = getResultsBySize(sizeCategory);
    if (results.isEmpty()) return 0.0;

    qint64 total = 0;
    for (const ImageInfo& info : results) {
        total += info.loadTimeNs;
    }
    return static_cast<double>(total) / results.size();
}

int BenchmarkResults::getSuccessfulLoadsCount() const
{
    int count = 0;
    for (const ImageInfo& info : m_results) {
        if (info.loadSuccess) count++;
    }
    return count;
}

int BenchmarkResults::getFailedLoadsCount() const
{
    return getTotalImagesCount() - getSuccessfulLoadsCount();
}

QString BenchmarkResults::formatTime(qint64 nanoseconds) const
{
    if (nanoseconds < 1000) {
        return QString("%1 ns").arg(nanoseconds);
    } else if (nanoseconds < 1000000) {
        return QString("%1 μs").arg(nanoseconds / 1000.0, 0, 'f', 1);
    } else if (nanoseconds < 1000000000) {
        return QString("%1 ms").arg(nanoseconds / 1000000.0, 0, 'f', 2);
    } else {
        return QString("%1 s").arg(nanoseconds / 1000000000.0, 0, 'f', 3);
    }
}