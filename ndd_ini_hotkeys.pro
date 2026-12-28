!win32|!msvc|!equals(QT_ARCH, x86_64): error(Use a Windows x64 MSVC kit)
ndd_smoke {
    TEMPLATE = app
    TARGET = ndd_smoke
    CONFIG += console
    SOURCES += tests/ndd_smoke.cpp
} else {
    TEMPLATE = lib
    TARGET = ndd_ini_hotkeys
    HEADERS += section_move.hpp
    SOURCES += ndd_ini_hotkeys.cpp
}
CONFIG += qt warn_on release c++17
CONFIG -= debug debug_and_release debug_and_release_target build_all
QT += core gui widgets
DESTDIR = "$$PWD/build/qt$$QT_MAJOR_VERSION"
OBJECTS_DIR = "$$OUT_PWD/build/obj/qt$$QT_MAJOR_VERSION/$$TARGET"
QMAKE_CXXFLAGS += /utf-8 /wd4828

isEmpty(NDD_SDK_ROOT) {
    NDD_SDK_ROOT = $$getenv(NDD_SDK_ROOT)
}
isEmpty(NDD_SDK_ROOT): NDD_SDK_ROOT = "$$PWD/third_party/ndd108"
INCLUDEPATH += "$$NDD_SDK_ROOT/include"
INCLUDEPATH += "$$NDD_SDK_ROOT/qscint/src"
INCLUDEPATH += "$$NDD_SDK_ROOT/qscint/src/Qsci"

equals(QT_MAJOR_VERSION, 5) {
    !exists("$$NDD_SDK_ROOT/x64/Release/qmyedit_qt5.lib"): error(Missing qmyedit_qt5.lib under $$NDD_SDK_ROOT)
    LIBS += -L"$$NDD_SDK_ROOT/x64/Release" -lqmyedit_qt5
} else:equals(QT_MAJOR_VERSION, 6) {
    # The SDK ships only a Qt 5 import library. Link the exact MSVC exports
    # used by this plugin and its test against the host's qmyedit_qt6.dll.
    qmyedit.target = qmyedit_qt6.lib
    qmyedit.depends = "$$PWD/qmyedit_qt6.def"
    qmyedit.commands = lib.exe /nologo /machine:x64 /def:$$shell_quote($$shell_path($$qmyedit.depends)) /out:$$qmyedit.target
    QMAKE_EXTRA_TARGETS += qmyedit
    PRE_TARGETDEPS += $$qmyedit.target
    LIBS += $$qmyedit.target
    QMAKE_CLEAN += qmyedit_qt6.lib qmyedit_qt6.exp
} else {
    error(Use Qt 5 or Qt 6)
}
