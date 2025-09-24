#include <QCoreApplication>
#include <QDebug>
#include <QDir>
#include <QImageReader>
#include <QTextStream>
#include <QCommandLineParser>
#include <QCommandLineOption>
#include <QElapsedTimer>

#include "image_loader.h"
#include "benchmark_results.h"

void printSystemInfo()
{
    QTextStream out(stdout);
    out << "SYSTEM INFORMATION:\n";
    out << QString("Qt Version: %1\n").arg(QT_VERSION_STR);
    out << QString("Working Directory: %1\n").arg(QDir::currentPath());

    // Check available image formats
    QStringList supportedFormats;
    auto formats = QImageReader::supportedImageFormats();
    for (const auto& format : formats) {
        supportedFormats << QString::fromLatin1(format);
    }
    out << QString("Supported Image Formats: %1\n").arg(supportedFormats.join(", "));

    bool jxlSupported = supportedFormats.contains("jxl", Qt::CaseInsensitive);
    out << QString("JPEG XL Support: %1\n").arg(jxlSupported ? "✓ YES" : "✗ NO");

    if (!jxlSupported) {
        out << "\nWARNING: JPEG XL format is not supported!\n";
        out << "Make sure the plugin is correctly installed.\n";
    }
    out << "\n";
}

int main(int argc, char *argv[])
{
    QCoreApplication app(argc, argv);
    app.setApplicationName("Qt JPEG XL Plugin Example");

    // Command line options
    QCommandLineParser parser;
    parser.setApplicationDescription("Example for Qt JPEG XL Plugin");
    parser.addHelpOption();

    QCommandLineOption testDirOption(QStringList() << "t" << "test-dir",
                                     "Path to test directory with JXL images",
                                     "directory",
                                     "./test");
    parser.addOption(testDirOption);

    QCommandLineOption debugOption(QStringList() << "d" << "debug",
                                   "Enable detailed debug output");
    parser.addOption(debugOption);

    QCommandLineOption quietOption(QStringList() << "q" << "quiet",
                                   "Minimal output (summary only)");
    parser.addOption(quietOption);

    parser.process(app);

    // Parse options
    QString testDir = parser.value(testDirOption);
    bool debugOutput = parser.isSet(debugOption);
    bool quietMode = parser.isSet(quietOption);

    if (!quietMode) {
        printSystemInfo();
    }

    // Check if test directory exists
    QDir testDirectory(testDir);
    if (!testDirectory.exists()) {
        qCritical() << "Test directory does not exist:" << testDir;
        return 1;
    }

    if (!quietMode) {
        QTextStream out(stdout);
        out << QString("Starting performance test...\n");
        out << QString("Test directory: %1\n").arg(testDirectory.absolutePath());
        out << QString("Debug mode: %1\n").arg(debugOutput ? "ON" : "OFF");
        out << "\n";
    }

    // Initialize image loader
    ImageLoader loader;
    loader.setDebugOutput(debugOutput && !quietMode);

    // Collect benchmark results
    BenchmarkResults results;

    QElapsedTimer totalTimer;
    totalTimer.start();

    // Load all test images
    loader.loadAllTestImages(testDirectory.absolutePath(), results);

    qint64 totalTestTime = totalTimer.elapsed();

    if (!quietMode) {
        QTextStream out(stdout);
        out << QString("\n\nTest completed in %1 ms\n").arg(totalTestTime);
    }

    // Print results
    results.printSummary();

    if (!quietMode) {
        results.printCategoryStatistics();
        results.printDetailedResults();
    }

    return 0;
}