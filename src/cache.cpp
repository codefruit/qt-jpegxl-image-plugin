#include "cache.h"

#include <QStandardPaths>
#include <QDir>
#include <QFileInfo>
#include <QBuffer>
#include <QImageWriter>
#include <QImageReader>
#include <QMutexLocker>
#include <QLoggingCategory>
#include <QFile>
#include <QSaveFile>
#include <QCryptographicHash>

Q_LOGGING_CATEGORY(cacheLog, "qt.imageformat.jxl.cache")

// Static members
QScopedPointer<Cache> Cache::s_instance;
QMutex Cache::s_instanceMutex;

Cache::Cache()
    : m_enabled(false)
    , m_debugLogging(false)
    , m_ramLimitBytes(128 * 1024 * 1024) // 128 MB default
    , m_diskThresholdBytes(512 * 1024) // 512 KB default
    , m_currentRamUsage(0)
{
    initializeSettings();
    if (m_enabled) {
        // Initialize QCache with cost limit in KB for efficiency
        const qint64 costLimitKB = m_ramLimitBytes / 1024;
        m_ramCache.setMaxCost(costLimitKB);

        // Enable Qt logging category if debug is enabled
        if (m_debugLogging) {
            QLoggingCategory::setFilterRules("qt.imageformat.jxl.cache.debug=true");
        }

        ensureCacheDirectory();
        if (m_debugLogging) {
            qCDebug(cacheLog) << "JPEG XL Cache initialized";
        }
    }
}

Cache::~Cache()
{
    clear();
}

Cache& Cache::instance()
{
    QMutexLocker instanceLocker(&s_instanceMutex);
    if (!s_instance) {
        s_instance.reset(new Cache);
    }
    return *s_instance;
}

void Cache::initializeSettings()
{
    // Check if cache is enabled
    const QString enableEnv = qEnvironmentVariable("QT_IMAGEFORMAT_JXL_CACHE_ENABLE");
    m_enabled = (enableEnv == "1" || enableEnv.toLower() == "true");

    // Check if debug logging is enabled
    const QString debugEnv = qEnvironmentVariable("QT_IMAGEFORMAT_JXL_DEBUG_ENABLE");
    m_debugLogging = (debugEnv == "1" || debugEnv.toLower() == "true");

    if (!m_enabled) {
        return;
    }

    // Configure RAM limit
    const QString ramLimitEnv = qEnvironmentVariable("QT_IMAGEFORMAT_JXL_CACHE_RAM_LIMIT_MB");
    bool ok = false;
    if (!ramLimitEnv.isEmpty()) {
        qint64 ramLimitMB = ramLimitEnv.toLongLong(&ok);
        if (ok && ramLimitMB > 0) {
            m_ramLimitBytes = ramLimitMB * 1024 * 1024;
        }
    }

    // Configure disk threshold
    const QString diskThresholdEnv = qEnvironmentVariable("QT_IMAGEFORMAT_JXL_CACHE_DISK_THRESHOLD_KB");
    if (!diskThresholdEnv.isEmpty()) {
        qint64 diskThresholdKB = diskThresholdEnv.toLongLong(&ok);
        if (ok && diskThresholdKB >= 0) {
            m_diskThresholdBytes = diskThresholdKB * 1024;
        }
    }

    // Configure cache directory
    const QString cachePathEnv = qEnvironmentVariable("QT_IMAGEFORMAT_JXL_CACHE_PATH");
    if (!cachePathEnv.isEmpty()) {
        m_cacheDirectory = QDir::cleanPath(cachePathEnv);
    } else {
        m_cacheDirectory = QStandardPaths::writableLocation(QStandardPaths::CacheLocation);
        m_cacheDirectory += "/qt-jpegxl-plugin";
    }
}

void Cache::ensureCacheDirectory()
{
    if (m_diskThresholdBytes <= 0) {
        return; // Disk cache disabled
    }

    QDir dir(m_cacheDirectory);
    if (!dir.exists()) {
        if (!dir.mkpath(".")) {
            if (m_debugLogging) {
                qCWarning(cacheLog) << "Failed to create cache directory:" << m_cacheDirectory;
            }
            m_diskThresholdBytes = 0; // Disable disk cache
            return;
        }
    }

    // Verify directory is writable with explicit cleanup
    const QString testFile = m_cacheDirectory + "/.cache_write_test";
    {
        QFile test(testFile);
        if (!test.open(QIODevice::WriteOnly)) {
            if (m_debugLogging) {
                qCWarning(cacheLog) << "Cache directory is not writable:" << m_cacheDirectory;
            }
            m_diskThresholdBytes = 0; // Disable disk cache
            return;
        }
        test.write("test");
        test.close();
    }

    // Explicitly remove test file
    QFile::remove(testFile);
}

QString Cache::generateCacheKey(const QString &filePath, const QSize &requestedSize) const
{
    // Create unique key from clean file path, file size, and requested image size
    QFileInfo info(filePath);
    QString normPath = QDir::cleanPath(info.absoluteFilePath());
    QString base = QString("%1|%2|%3x%4")
                       .arg(normPath)
                       .arg(info.size())
                       .arg(requestedSize.width())
                       .arg(requestedSize.height());

    // Generate SHA256 hash for safe filename
    QByteArray hash = QCryptographicHash::hash(base.toUtf8(), QCryptographicHash::Sha256);
    return QString::fromLatin1(hash.toHex());
}

QImage Cache::load(const QString &filePath, const QSize &requestedSize)
{
    if (!m_enabled) {
        return QImage();
    }

    const QString key = generateCacheKey(filePath, requestedSize);

    // Phase 1: Check RAM cache with mutex locked
    {
        QMutexLocker locker(&m_mutex);
        CacheEntry* entry = m_ramCache.object(key);
        if (entry) {
            // Update access time - QCache handles LRU automatically
            entry->lastAccessed = QDateTime::currentDateTime();

            if (m_debugLogging) {
                qCDebug(cacheLog) << "Cache hit (RAM):" << filePath << requestedSize;
            }
            return entry->image;
        }
    }
    // Mutex unlocked here

    // Phase 2: Check disk cache without mutex (I/O outside lock)
    if (m_diskThresholdBytes > 0) {
        const QImage diskImage = loadFromDisk(m_cacheDirectory + "/" + key + ".png");
        if (!diskImage.isNull()) {
            if (m_debugLogging) {
                qCDebug(cacheLog) << "Cache hit (Disk):" << filePath << requestedSize;
            }
            return diskImage;
        }
    }

    if (m_debugLogging) {
        qCDebug(cacheLog) << "Cache miss:" << filePath << requestedSize;
    }
    return QImage();
}

void Cache::store(const QString &filePath, const QSize &requestedSize, const QImage &image)
{
    if (!m_enabled || image.isNull()) {
        return;
    }

    const QString key = generateCacheKey(filePath, requestedSize);
    const qint64 imageSize = image.sizeInBytes();

    {
        QMutexLocker locker(&m_mutex);

        // Check if already cached
        if (m_ramCache.contains(key)) {
            return;
        }
    }

    // Store to disk if above threshold (I/O with mutex held for simplicity in store)
    if (shouldStoreToDisk(imageSize)) {
        bool success = storeToDisk(key, image);
        if (m_debugLogging) {
            if (success) {
                qCDebug(cacheLog) << "Stored image to disk cache:" << filePath << requestedSize
                                    << "Size:" << (imageSize / 1024) << "KB";
            } else {
                qCWarning(cacheLog) << "Failed to store image to disk cache:" << filePath << requestedSize;
            }
        }
        return;
    }

    QMutexLocker locker(&m_mutex);

    // Insert into QCache with cost in KB
    CacheEntry* entry = new CacheEntry(image);
    const int costKB = static_cast<int>(imageSize / 1024);
    const bool inserted = m_ramCache.insert(key, entry, costKB);

    if (inserted) {
        if (m_debugLogging) {
            qCDebug(cacheLog) << "Cache store:" << filePath << requestedSize
                             << "Size:" << (imageSize / 1024) << "KB";
        }
    } else {
        // QCache rejected the entry (too large), clean up
        delete entry;

        if (m_debugLogging) {
            qCDebug(cacheLog) << "Cache store rejected (too large):" << filePath << requestedSize;
        }
    }
}

void Cache::clear()
{
    QMutexLocker locker(&m_mutex);

    /*
    // Clear disk cache files
    if (m_diskThresholdBytes > 0 && !m_cacheDirectory.isEmpty()) {
        QDir cacheDir(m_cacheDirectory);
        const QStringList filters = QStringList() << "*.png";
        const QFileInfoList files = cacheDir.entryInfoList(filters, QDir::Files);
        for (const QFileInfo &file : files) {
            QFile::remove(file.absoluteFilePath());
        }
    }
    */

    // Clear RAM cache - QCache handles cleanup automatically
    m_ramCache.clear();

    if (m_debugLogging) {
        qCDebug(cacheLog) << "Cache cleared";
    }
}

qint64 Cache::currentRamUsage() const
{
    QMutexLocker locker(&m_mutex);

    // Return approximate usage based on QCache cost (in KB converted to bytes)
    return static_cast<qint64>(m_ramCache.totalCost()) * 1024;
}

bool Cache::isEnabled() const
{
    return m_enabled;
}

bool Cache::isDebugLoggingEnabled() const
{
    return m_debugLogging;
}

bool Cache::shouldStoreToDisk(qint64 sizeInBytes) const
{
    return m_diskThresholdBytes > 0 && sizeInBytes >= m_diskThresholdBytes;
}

bool Cache::storeToDisk(const QString &key, const QImage &image)
{
    if (m_diskThresholdBytes <= 0 || m_cacheDirectory.isEmpty()) {
        return false;
    }

    const QString finalPath = m_cacheDirectory + "/" + key + ".png";

    // Use QSaveFile for atomic write operation
    QSaveFile saveFile(finalPath);
    if (!saveFile.open(QIODevice::WriteOnly)) {
        if (m_debugLogging) {
            qCWarning(cacheLog) << "Failed to open save file for disk cache:" << finalPath
                               << "Error:" << saveFile.errorString();
        }
        return false;
    }

    // Save image to the save file
    if (!image.save(&saveFile, "PNG")) {
        if (m_debugLogging) {
            qCWarning(cacheLog) << "Failed to save image to disk cache:" << finalPath;
        }
        saveFile.cancelWriting(); // Discard changes, no partial file
        return false;
    }

    // Atomically commit the file
    if (!saveFile.commit()) {
        if (m_debugLogging) {
            qCWarning(cacheLog) << "Failed to commit disk cache file:" << finalPath
                               << "Error:" << saveFile.errorString();
        }
        return false;
    }

    return true;
}

QImage Cache::loadFromDisk(const QString &diskPath) const
{
    if (diskPath.isEmpty() || !QFile::exists(diskPath)) {
        return QImage();
    }

    QImageReader reader(diskPath);
    const QImage image = reader.read();
    if (image.isNull()) {
        if (m_debugLogging) {
            qCWarning(cacheLog) << "Failed to read disk cache file:" << diskPath
                               << "Error:" << reader.errorString();
        }
        // Remove corrupted cache file
        QFile::remove(diskPath);
    }

    return image;
}