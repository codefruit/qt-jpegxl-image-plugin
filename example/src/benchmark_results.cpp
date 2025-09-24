#include "benchmark_results.h"

#include <QFileInfo>
#include <QTextStream>

#include <algorithm>

static QStringList compressionTypes = {"balanced", "lossless", "web", "quality_100", "max_compression"};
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

    out << "\n" << QString("=").repeated(80) << "\n";
    out << "                       JPEG XL Plugin Test Results\n";
    out << QString("=").repeated(80) << "\n";

    out << QString("Total tested images: %1\n").arg(getTotalImagesCount());
    out << QString("Successfully loaded: %1\n").arg(getSuccessfulLoadsCount());
    out << QString("Failed: %1\n").arg(getFailedLoadsCount());
    out << QString("Success rate: %1%\n").arg(getSuccessfulLoadsCount() * 100.0 / getTotalImagesCount(), 0, 'f', 1);
    out << QString("Average load time: %1\n").arg(formatTime(static_cast<qint64>(getAverageLoadTime())));
    out << "\n";
}

void BenchmarkResults::printDetailedResults() const
{
    printCategoryHeader("DETAILED RESULTS");

    QTextStream out(stdout);

    for (const QString& compression : compressionTypes) {
        auto results = getResultsByCompression(compression);
        if (results.isEmpty()) continue;

        out << QString("\n--- %1 (%2 images) ---\n").arg(compression.toUpper()).arg(results.size());

        double avgTime, minTime, maxTime;
        qint64 totalSize;
        calculateStatistics(results, avgTime, minTime, maxTime, totalSize);

        out << QString("  Average load time: %1\n").arg(formatTime(static_cast<qint64>(avgTime)));
        out << QString("  Fastest load time: %1\n").arg(formatTime(static_cast<qint64>(minTime)));
        out << QString("  Slowest load time: %1\n").arg(formatTime(static_cast<qint64>(maxTime)));
        out << QString("  Total file size: %1\n").arg(formatFileSize(totalSize));

        QStringList sizeCategories = {"small", "medium", "large"};
        for (const QString& size : sizeCategories) {
            auto sizeResults = getResultsBySize(size);
            sizeResults.erase(std::remove_if(sizeResults.begin(), sizeResults.end(),
                [&compression](const ImageInfo& info) {
                    return info.compressionType != compression;
                }), sizeResults.end());

            if (!sizeResults.isEmpty()) {
                double sizeAvgTime = getAverageLoadTimeBySize(size);
                out << QString("    %1 (%2 images): %3 avg\n")
                       .arg(size).arg(sizeResults.size()).arg(formatTime(static_cast<qint64>(sizeAvgTime)));
            }
        }
    }
}

void BenchmarkResults::printCategoryStatistics() const
{
    printCategoryHeader("CATEGORY STATISTICS");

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

    // By compression types
    out << "\n=== BY COMPRESSION TYPES ===\n";
    for (const QString& compression : compressionTypes) {
        auto results = getResultsByCompression(compression);
        if (results.isEmpty()) continue;

        double avgTime = getAverageLoadTimeByCompression(compression);
        out << QString("%1: %2 images, %3 average\n")
               .arg(compression.leftJustified(15))
               .arg(QString::number(results.size()).rightJustified(3))
               .arg(formatTime(static_cast<qint64>(avgTime)));
    }
}

QVector<ImageInfo> BenchmarkResults::getResultsByCompression(const QString& compressionType) const
{
    QVector<ImageInfo> filtered;
    for (const ImageInfo& info : m_results) {
        if (info.compressionType == compressionType && info.loadSuccess) {
            filtered.append(info);
        }
    }
    return filtered;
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

double BenchmarkResults::getAverageLoadTimeByCompression(const QString& compressionType) const
{
    auto results = getResultsByCompression(compressionType);
    if (results.isEmpty()) return 0.0;

    qint64 total = 0;
    for (const ImageInfo& info : results) {
        total += info.loadTimeNs;
    }
    return static_cast<double>(total) / results.size();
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

void BenchmarkResults::printCategoryHeader(const QString& title) const
{
    QTextStream out(stdout);
    out << "\n" << QString("-").repeated(80) << "\n";
    out << QString("%1").arg(title) << "\n";
    out << QString("-").repeated(80) << "\n";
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

QString BenchmarkResults::formatFileSize(qint64 bytes) const
{
    if (bytes < 1024) {
        return QString("%1 B").arg(bytes);
    } else if (bytes < 1024 * 1024) {
        return QString("%1 KB").arg(bytes / 1024.0, 0, 'f', 1);
    } else {
        return QString("%1 MB").arg(bytes / (1024.0 * 1024.0), 0, 'f', 2);
    }
}

void BenchmarkResults::calculateStatistics(const QVector<ImageInfo>& results,
                                          double& avgTime, double& minTime, double& maxTime,
                                          qint64& totalSize) const
{
    if (results.isEmpty()) {
        avgTime = minTime = maxTime = 0.0;
        totalSize = 0;
        return;
    }

    qint64 totalTime = 0;
    totalSize = 0;
    minTime = results.first().loadTimeNs;
    maxTime = results.first().loadTimeNs;

    for (const ImageInfo& info : results) {
        totalTime += info.loadTimeNs;
        totalSize += info.fileSize;
        minTime = std::min(minTime, static_cast<double>(info.loadTimeNs));
        maxTime = std::max(maxTime, static_cast<double>(info.loadTimeNs));
    }

    avgTime = static_cast<double>(totalTime) / results.size();
}