#ifndef BENCHMARK_RESULTS_H
#define BENCHMARK_RESULTS_H

#include <QString>
#include <QMap>
#include <QVector>
#include <QElapsedTimer>
#include <QSize>
#include <QDebug>

struct ImageInfo
{
    QString filePath;
    QString fileName;
    QString compressionType; // balanced, lossless, web, quality_100, max_compression
    QString sizeCategory;    // small, medium, large
    QSize imageSize;         // Actual image dimensions
    qint64 fileSize;         // File size in bytes
    qint64 loadTimeNs;       // Loading time in nanoseconds
    bool loadSuccess;        // Whether image loaded successfully

    ImageInfo() : loadTimeNs(0), loadSuccess(false) {}
};

class BenchmarkResults
{
public:
    BenchmarkResults();

    void addResult(const ImageInfo &info);
    void printSummary() const;
    void printDetailedResults() const;
    void printCategoryStatistics() const;

    const QVector<ImageInfo> &getAllResults() const { return m_results; }
    QVector<ImageInfo> getResultsByCompression(const QString &compressionType) const;
    QVector<ImageInfo> getResultsBySize(const QString &sizeCategory) const;

    double getAverageLoadTime() const;
    double getAverageLoadTimeByCompression(const QString &compressionType) const;
    double getAverageLoadTimeBySize(const QString &sizeCategory) const;

    int getTotalImagesCount() const { return m_results.size(); }
    int getSuccessfulLoadsCount() const;
    int getFailedLoadsCount() const;

private:
    void printCategoryHeader(const QString &title) const;
    QString formatTime(qint64 nanoseconds) const;
    QString formatFileSize(qint64 bytes) const;
    void calculateStatistics(const QVector<ImageInfo> &results,
                             double &avgTime, double &minTime, double &maxTime,
                             qint64 &totalSize) const;

private:
    QVector<ImageInfo> m_results;
};

#endif // BENCHMARK_RESULTS_H