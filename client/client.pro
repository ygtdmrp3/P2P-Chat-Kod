QT       += core gui widgets
CONFIG   += c++17
TEMPLATE  = app
TARGET    = p2pchat

DEFINES  += WIN32_LEAN_AND_MEAN
DEFINES  += _WIN32_WINNT=0x0601
DEFINES  += NOMINMAX

SOURCES += \
    main.cpp \
    loginwindow.cpp \
    peerlobbywindow.cpp \
    chatwindow.cpp \
    socketclient.cpp

HEADERS += \
    protocol.h \
    loginwindow.h \
    peerlobbywindow.h \
    chatwindow.h \
    socketclient.h

win32: LIBS += -lws2_32

# Output to build folder
DESTDIR = $$OUT_PWD
