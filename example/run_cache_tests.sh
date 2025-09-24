#!/bin/bash

# Script to run JPEG XL cache tests for all compression types
EXECUTABLE=${1:-"./build/qjpegxl_example"}

# Set cache environment variables
export QT_IMAGEFORMAT_JXL_CACHE_ENABLE=0
export QT_IMAGEFORMAT_JXL_CACHE_RAM_LIMIT_MB=128
export QT_IMAGEFORMAT_JXL_CACHE_DISK_THRESHOLD_KB=512
export QT_IMAGEFORMAT_JXL_DEBUG_ENABLE=0

echo ""
echo "########################################"
echo "Starting cache tests - NO CACHE"
echo ""

for compression in ./test/*/; do
    echo "Starting test for: $compression"
    echo "----------------------------------------"
    $EXECUTABLE -t "$compression" -c
    echo ""
done

echo ""
echo "########################################"
echo "Starting cache tests - WITH CACHE (WARMUP)"
echo ""

export QT_IMAGEFORMAT_JXL_CACHE_ENABLE=1

for compression in ./test/*/; do
    echo "Starting test for: $compression"
    echo "----------------------------------------"
    $EXECUTABLE -t "$compression"
    echo ""
done

echo ""
echo "########################################"
echo "Starting cache tests - WITH CACHE (SECOND RUN)"
echo ""

for compression in ./test/*/; do
    echo "Starting test for: $compression"
    echo "----------------------------------------"
    $EXECUTABLE -t "$compression"
    echo ""
done

echo "All cache tests completed!"