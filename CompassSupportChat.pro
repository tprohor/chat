QT += core gui widgets network websockets

CONFIG += c++17

TARGET = CompassSupportChat
TEMPLATE = app

SOURCES += \
    main.cpp \
    src/compass/CompassApiClient.cpp \
    src/compass/CompassWebSocket.cpp \
    src/compass/CompassSession.cpp \
    src/compass/CompassFileManager.cpp \
    src/compass/CompassAuthWidget.cpp \
    src/compass/CompassChatWidget.cpp

HEADERS += \
    src/compass/CompassTypes.h \
    src/compass/CompassApiClient.h \
    src/compass/CompassWebSocket.h \
    src/compass/CompassSession.h \
    src/compass/CompassFileManager.h \
    src/compass/CompassAuthWidget.h \
    src/compass/CompassChatWidget.h
