#ifndef IMAGE_LOADER_H
#define IMAGE_LOADER_H

#include <QString>
#include <QDir>
#include <QImage>
#include <QElapsedTimer>
#include <QDebug>

#include "benchmark_results.h"

class ImageLoader
{
public:
    explicit ImageLoader();


    ImageInfo loadImage(const QString& filePath);
    QStringList scanDirectory(const QString& dirPath) const;
    void loadImagesInDirectory(const QString& dirPath, BenchmarkResults& results);
    void loadAllTestImages(const QString& baseTestDir, BenchmarkResults& results);

    void setDebugOutput(bool enabled) { m_debugOutput = enabled; }

private:
    void extractCategoryInfo(const QString& filePath, QString& compressionType, QString& sizeCategory) const;

    // Debug output
    void debugPrint(const QString& message, bool force = false) const;
    void printLoadingProgress(int current, int total) const;

private:
    bool m_debugOutput;
};

#endif // IMAGE_LOADER_H