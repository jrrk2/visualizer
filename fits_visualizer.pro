QT       += core gui widgets

greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

CONFIG += c++17 sdk_no_version_check

# You can make your code fail to compile if it uses deprecated APIs.
DEFINES += QT_DISABLE_DEPRECATED_BEFORE=0x060000

SOURCES += \
    main.cpp \
    mainwindow.cpp \
    MemoryMappedStacker.cpp \
    WcsAstrometricStacker.cpp

HEADERS += \
    fitstile.h \
    mainwindow.h \
    MemoryMappedStacker.h \
    moc_predefs.h \
    struct.h \
    WcsAstrometricStacker.h \

# CFitsIO library configuration
# Adjust these paths based on your installation
macx {
    # For macOS (brew install cfitsio)
    INCLUDEPATH += /opt/homebrew/include /opt/homebrew/Cellar/wcslib/8.4/include/wcslib-8.4
    INCLUDEPATH += /opt/homebrew/include/opencv4
    INCLUDEPATH += /opt/homebrew/Cellar/opencv/4.11.0_1/include/opencv4
    LIBS += -L/opt/homebrew/lib -lcfitsio -lwcs -lm -lopencv_core -lopencv_imgproc -lopencv_imgcodecs -lopencv_features2d -lnova -lz -lzstd -llz4 -llcms2
}

unix:!macx {
    # For Linux
    CONFIG += link_pkgconfig
    PKGCONFIG += cfitsio wcslib
}

win32 {
    # For Windows - adjust paths as needed
    INCLUDEPATH += C:/cfitsio/include
    LIBS += -LC:/cfitsio/lib -lcfitsio -LC:/wcslib/lib -lwcs
}

# Default rules for deployment.
qnx: target.path = /tmp/$${TARGET}/bin
else: unix:!android: target.path = /opt/$${TARGET}/bin
!isEmpty(target.path): INSTALLS += target
