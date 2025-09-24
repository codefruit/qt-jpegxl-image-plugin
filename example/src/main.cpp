#include <QCoreApplication>
#include <QDebug>
#include <QDir>
#include <QImageReader>
#include <QTextStream>
#include <QCommandLineParser>
#include <QCommandLineOption>
#include <QElapsedTimer>
#include <QStandardPaths>
#include <QDirIterator>
#include <QFileInfo>

#include "image_loader.h"
#include "benchmark_results.h"

void clearDiskCache()
{
    // Clear the disk cache directory
    QString cacheDir = QStandardPaths::writableLocation(QStandardPaths::CacheLocation);
    cacheDir += "/qt-jpegxl-image-plugin";

    QDir cacheDirObj(cacheDir);
    if (cacheDirObj.exists()) {
        qDebug() << "Clearing disk cache at:" << cacheDir;
        cacheDirObj.removeRecursively();
    }
}

void debugCacheSize()
{
    QString cacheDir = QStandardPaths::writableLocation(QStandardPaths::CacheLocation);
    cacheDir += "/qt-jpegxl-image-plugin";

    QDir cacheDirObj(cacheDir);
    if (!cacheDirObj.exists()) {
        return;
    }

    QDirIterator it(cacheDir, QDirIterator::Subdirectories);
    int fileCount = 0;
    qint64 totalSize = 0;

    while (it.hasNext()) {
        it.next();
        QFileInfo info(it.filePath());
        if (info.isFile()) {
            fileCount++;
            totalSize += info.size();
        }
    }

    QTextStream out(stdout);
    out << "\n=== CACHE STATISTICS ===\n";
    out << QString("Cache Directory: %1\n").arg(cacheDir);
    out << QString("Total cached files: %1\n").arg(fileCount);
    out << QString("Total cache size: %1 MB\n").arg(totalSize / 1024.0 / 1024.0);
    out << "\n";
}

int main(int argc, char *argv[])
{
    QCoreApplication app(argc, argv);
    app.setApplicationName("Qt JPEG XL Plugin Cache Test");

    // Command line options
    QCommandLineParser parser;
    parser.setApplicationDescription("Cache Test for Qt JPEG XL Plugin");
    parser.addHelpOption();

    QCommandLineOption testDirOption(QStringList() << "t" << "test-dir",
                                     "Path to test directory with JXL images",
                                     "directory",
                                     "./test/max_compression/");
    parser.addOption(testDirOption);

    QCommandLineOption debugOption(QStringList() << "d" << "debug",
                                     "Enable debug output");
    parser.addOption(debugOption);

    QCommandLineOption clearCacheOption(QStringList() << "c" << "clear-cache",
                                         "Clear the disk cache");
    parser.addOption(clearCacheOption);

    parser.process(app);

    // Parse options
    QString testDir = parser.value(testDirOption);
    bool debugOutput = parser.isSet(debugOption);
    bool clearCache = parser.isSet(clearCacheOption);

    // Check if test directory exists
    QDir testDirectory(testDir);
    if (!testDirectory.exists()) {
        qCritical() << "Test directory does not exist:" << testDir;
        return 1;
    }

    QTextStream out(stdout);
    out << "Qt JPEG XL Plugin Cache Test\n";
    out << QString("Test directory: %1\n").arg(testDirectory.absolutePath());

    if (clearCache) {
        out << "Clearing disk cache as requested...\n";
        clearDiskCache();
    }

    out.flush();

    // Initialize image loader
    ImageLoader loader;
    loader.setDebugOutput(debugOutput);

    // Collect benchmark results
    BenchmarkResults results;

    QElapsedTimer testTimer;
    testTimer.start();

    // Load images in this compression directory
    QStringList sizeDirs = testDirectory.entryList(QDir::Dirs | QDir::NoDotAndDotDot);

    for (const QString& sizeDir : sizeDirs) {
        QString sizePath = testDirectory.absoluteFilePath(sizeDir);
        //out << QString("Processing size category: %1\n").arg(sizeDir);

        loader.loadImagesInDirectory(sizePath, results);
    }

    qint64 testTime = testTimer.elapsed();

    out << QString("Test completed in %1 ms\n").arg(testTime);
    out.flush();

    // Print results
    results.printSummary();
    results.printCategoryStatistics();

    // Final cache debug
    debugCacheSize();

    return 0;
}