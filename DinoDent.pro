# This Qt project file is configured for Linux and macOS

QT += core gui widgets network printsupport xml qml \
      uitools opengl openglwidgets networkauth

CONFIG += c++20

DEFINES -= QT_DISABLE_DEPRECATED_BEFORE=0x060000

QMAKE_MACOSX_DEPLOYMENT_TARGET = 14.0

# LimeReport
CONFIG += no_zint no_svg no_formdesigner no_embedded_designer
include(../LimeReport/limereport/limereport.pri)

# Linux dependencies
unix:!macx {

    CONFIG += link_pkgconfig

    PKGCONFIG += \
        hidapi-hidraw \
        libxml-2.0 \
        libp11 \
        openssl \
        sfml-graphics \
        sfml-window \
        sfml-audio \
        sfml-system
}

# macOS dependencies
macx {

    # MacPorts provides universal binaries
    QMAKE_APPLE_DEVICE_ARCHS = x86_64 arm64
    DEPFOLDER = /opt/local

    INCLUDEPATH += \
        $$DEPFOLDER/include \
        $$DEPFOLDER/include/hidapi \
        $$DEPFOLDER/include/libxml2

    OPENSSL_LIBS = -L$$DEPFOLDER/lib -lcrypto -lssl

    LIBS += -L$$DEPFOLDER/lib \
        -lhidapi \
        -lxml2 \
        -lp11 \
        -lcrypto \
        -lssl \
        -lsfml-graphics \
        -lsfml-window \
        -lsfml-audio \
        -lsfml-system

    ICON = $$PWD/installer/macos/icon.icns
}

# Include paths
INCLUDEPATH += $$PWD/src
INCLUDEPATH += $$PWD/include

# Resources
RESOURCES += resources/Resource.qrc

# Automatically discover project files
HEADERS += $$files($$PWD/src/*.h, true)
HEADERS += $$files($$PWD/include/*.h, true)

SOURCES += $$files($$PWD/src/*.cpp, true)
SOURCES += $$files($$PWD/include/*.cpp, true)
SOURCES += $$files($$PWD/include/*.c, true)

FORMS += $$files($$PWD/src/*.ui, true)

# Remove duplicates
HEADERS = $$unique(HEADERS)
SOURCES = $$unique(SOURCES)
FORMS = $$unique(FORMS)
