#ifndef CACHE_H
#define CACHE_H

#include <QImage>
#include <QSize>
#include <QString>
#include <QMutex>
#include <QCache>
#include <QDateTime>
#include <QScopedPointer>
#include <QDebug>

/**
 * @brief Thread-safe cache component for JPEG XL image plugin
 *
 * Provides RAM and disk-based caching of decoded images with LRU eviction.
 * Cache is controlled by environment variables:
 * - QT_IMAGEFORMAT_JXL_CACHE_ENABLE=1 - enables cache (default: disabled)
 * - QT_IMAGEFORMAT_JXL_DEBUG_ENABLE=1 - enables debug logging (default: disabled)
 * - QT_IMAGEFORMAT_JXL_CACHE_RAM_LIMIT_MB - max RAM usage (default: 128MB)
 * - QT_IMAGEFORMAT_JXL_CACHE_DISK_THRESHOLD_KB - min size for disk caching (default: 512KB)
 * - QT_IMAGEFORMAT_JXL_CACHE_PATH - custom cache directory
 */
class Cache
{
public:
    /**
     * @brief Get singleton instance
     * @return Reference to the Cache instance
     */
    static Cache& instance();

    // Destructor must be public for QScopedPointer
    ~Cache();

    /**
     * @brief Load image from cache
     * @param filePath Path to the original image file
     * @param requestedSize Requested image size (for scaled versions)
     * @return Cached image or empty QImage if not found
     */
    QImage load(const QString &filePath, const QSize &requestedSize = QSize());

    /**
     * @brief Store image in cache
     * @param filePath Path to the original image file
     * @param requestedSize Requested image size
     * @param image Image to store
     */
    void store(const QString &filePath, const QSize &requestedSize, const QImage &image);

    /**
     * @brief Clear all cache data
     */
    void clear();

    /**
     * @brief Get current RAM cache usage in bytes
     * @return Current memory usage
     */
    qint64 currentRamUsage() const;

    /**
     * @brief Check if cache is enabled via environment variables
     * @return true if cache is enabled
     */
    bool isEnabled() const;

    /**
     * @brief Check if debug logging is enabled via environment variables
     * @return true if debug logging is enabled
     */
    bool isDebugLoggingEnabled() const;

private:
    Cache();

    // Prevent copy construction and assignment
    Cache(const Cache&) = delete;
    Cache& operator=(const Cache&) = delete;

    struct CacheEntry {
        const QImage image; // Const to prevent modifications
        QDateTime lastAccessed;
        qint64 sizeInBytes;
        QString diskPath; // Empty if not stored on disk

        CacheEntry() : sizeInBytes(0) {}
        CacheEntry(const QImage &img)
            : image(img)
            , lastAccessed(QDateTime::currentDateTime())
            , sizeInBytes(img.sizeInBytes())
        {}
    };

    /**
     * @brief Generate cache key from file path and size
     * @param filePath Original file path
     * @param requestedSize Requested size
     * @return Unique cache key
     */
    QString generateCacheKey(const QString &filePath, const QSize &requestedSize) const;

    /**
     * @brief Initialize cache settings from environment variables
     */
    void initializeSettings();

    /**
     * @brief Ensure cache directory exists and is writable
     */
    void ensureCacheDirectory();

    /**
     * @brief Check if image should be stored on disk based on size threshold
     * @param sizeInBytes Image size in bytes
     * @return true if image should be disk-cached
     */
    bool shouldStoreToDisk(qint64 sizeInBytes) const;

    /**
     * @brief Store image to disk cache
     * @param key Cache key
     * @param image Image to store
     * @return true if successful, false on failure
     */
    bool storeToDisk(const QString &key, const QImage &image);

    /**
     * @brief Load image from disk cache
     * @param diskPath Path to cached file
     * @return Loaded image or empty QImage on failure
     */
    QImage loadFromDisk(const QString &diskPath) const;

    /**
     * @brief Get total available system RAM
     * @return Available RAM in bytes, or 0 if cannot determine
     */
    qint64 getAvailableSystemRam() const;

private:
    // Thread safety
    mutable QMutex m_mutex;

    // Cache storage - using QCache for efficient LRU
    QCache<QString, CacheEntry> m_ramCache;

    // Settings
    bool m_enabled;
    bool m_debugLogging;
    qint64 m_ramLimitBytes;
    qint64 m_diskThresholdBytes;
    QString m_cacheDirectory;

    // Statistics
    qint64 m_currentRamUsage;

    static QScopedPointer<Cache> s_instance;
    static QMutex s_instanceMutex;
};

#endif // CACHE_H