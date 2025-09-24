QT += core gui
CONFIG += c++17 console
CONFIG -= app_bundle

TARGET = qjpegxl_example
TEMPLATE = app

SOURCES += \
    src/main.cpp \
    src/image_loader.cpp \
    src/benchmark_results.cpp

HEADERS += \
    src/image_loader.h \
    src/benchmark_results.h

# Qt-Version Kompatibilität
lessThan(QT_MAJOR_VERSION, 5): error("Qt 5.14 or higher required")
equals(QT_MAJOR_VERSION, 5): lessThan(QT_MINOR_VERSION, 14): error("Qt 5.14 or higher required")