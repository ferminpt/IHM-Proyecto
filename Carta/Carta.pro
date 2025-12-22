QT       += widgets sql
QT       += core gui svgwidgets

greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

CONFIG += c++17
CONFIG -= c++1z
QMAKE_CXXFLAGS -= -std=gnu++1z
QMAKE_CXXFLAGS += -std=c++17

# You can make your code fail to compile if it uses deprecated APIs.
# In order to do so, uncomment the following line.
#DEFINES += QT_DISABLE_DEPRECATED_BEFORE=0x060000    # disables all the APIs deprecated before Qt 6.0.0

SOURCES += \
    compasstool.cpp \
    historial.cpp \
    login.cpp \
    main.cpp \
    mainwindow.cpp \
    perfilwindow.cpp \
    problemas.cpp \
    registrowindow.cpp \
    resolverproblema.cpp \
    tool.cpp

HEADERS += \
    compasstool.h \
    historial.h \
    login.h \
    mainwindow.h \
    perfilwindow.h \
    problemas.h \
    registrowindow.h \
    resolverproblema.h \
    tool.h

FORMS += \
    historial.ui \
    login.ui \
    mainwindow.ui \
    perfilwindow.ui \
    problemas.ui \
    registrowindow.ui \
    resolverproblema.ui

# Default rules for deployment.
qnx: target.path = /tmp/$${TARGET}/bin
else: unix:!android: target.path = /opt/$${TARGET}/bin
!isEmpty(target.path): INSTALLS += target

RESOURCES += \
    resources.qrc

# Incluir las cabeceras de la librería
INCLUDEPATH += $$PWD/lib/include

# Incluir la librería compilada (libnavlib.a)
LIBS += -L$$PWD/lib -lnavlib

# Incluir las cabeceras de la librería
# Incluir las cabeceras de la librería
