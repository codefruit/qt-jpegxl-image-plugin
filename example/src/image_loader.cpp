#include "image_loader.h"

#include <QImageReader>
#include <QFileInfo>
#include <QDirIterator>
#include <QTextStream>
#include <QCoreApplication>

static QString formatTime(qint64 nanoseconds)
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

ImageLoader::ImageLoader()
    : m_debugOutput(false)
{
}

ImageInfo ImageLoader::loadImage(const QString& filePath)
{
    ImageInfo info;
    info.filePath = filePath;

    QFileInfo fileInfo(filePath);
    info.fileName = fileInfo.fileName();
    info.fileSize = fileInfo.size();

    // Extract category information from path
    extractCategoryInfo(filePath, info.compressionType, info.sizeCategory);

    debugPrint(QString("Loading image: %1").arg(info.fileName));

    QElapsedTimer timer;
    timer.start();

    // Try to load the image
    QImageReader reader(filePath);
    QImage image = reader.read();

    info.loadTimeNs = timer.nsecsElapsed();
    info.loadSuccess = !image.isNull();

    if (info.loadSuccess) {
        info.imageSize = image.size();
        debugPrint(QString("  ✓ Successfully loaded: %1x%2, %3")
                   .arg(info.imageSize.width())
                   .arg(info.imageSize.height())
                   .arg(formatTime(info.loadTimeNs)));
    } else {
        debugPrint(QString("  ✗ Loading failed: %1").arg(reader.errorString()));
    }

    return info;
}

QStringList ImageLoader::scanDirectory(const QString& dirPath) const
{
    QStringList imageFiles;
    QDir dir(dirPath);

    if (!dir.exists()) {
        debugPrint(QString("Directory does not exist: %1").arg(dirPath));
        return imageFiles;
    }

    QDirIterator iterator(dirPath, QStringList() << "*.jxl", QDir::Files, QDirIterator::Subdirectories);
    while (iterator.hasNext()) {
        imageFiles.append(iterator.next());
    }

    debugPrint(QString("Found .jxl files in %1: %2").arg(dirPath).arg(imageFiles.size()));
    return imageFiles;
}

void ImageLoader::loadImagesInDirectory(const QString& dirPath, BenchmarkResults& results)
{
    QStringList imageFiles = scanDirectory(dirPath);

    if (imageFiles.isEmpty()) {
        debugPrint(QString("No .jxl files found in %1").arg(dirPath));
        return;
    }

    debugPrint(QString("Starting to load %1 images...").arg(imageFiles.size()));

    for (int i = 0; i < imageFiles.size(); ++i) {
        ImageInfo info = loadImage(imageFiles[i]);
        results.addResult(info);
    }

    debugPrint("Loading completed.");
}

void ImageLoader::extractCategoryInfo(const QString& filePath, QString& compressionType, QString& sizeCategory) const
{
    QFileInfo fileInfo(filePath);
    QString path = fileInfo.absolutePath();

    QDir pathDir(path);
    sizeCategory = pathDir.dirName();

    pathDir.cdUp();
    compressionType = pathDir.dirName();

    //debugPrint(QString("    Categorized as: %1/%2").arg(compressionType).arg(sizeCategory));
}

void ImageLoader::debugPrint(const QString& message, bool force) const
{
    if (m_debugOutput || force) {
        QTextStream out(stdout);
        out << message << "\n";
        out.flush();
    }
}