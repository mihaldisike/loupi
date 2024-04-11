QT = core network

CONFIG += c++2b cmdline

WITH_BOOST_BEAST = true
DEFINES += WITH_REPROC
WITH_REPROC = true

include(rbk/rbk.pri)
exists(local.pri){
    include(local.pri)
}

QT += websockets

#zypper in sodium-devel
LIBS += -lsodium
LIBS += -lcrypt

QMAKE_LFLAGS += -B/usr/bin/mold.d/

QMAKE_CXX = g++-13
QMAKE_CC = gcc-13

#QMAKE_CXXFLAGS += -march=native
QMAKE_CXXFLAGS += -O0

QMAKE_CXXFLAGS += -Werror #-Wno-error=unused-variable


# You can make your code fail to compile if it uses deprecated APIs.
# In order to do so, uncomment the following line.
#DEFINES += QT_DISABLE_DEPRECATED_BEFORE=0x060000    # disables all the APIs deprecated before Qt 6.0.0

SOURCES += \
        class/adminfunction.cpp \
        class/datakart.cpp \
        class/panelfunction.cpp \
        class/totp.cpp \
        class/tuser.cpp \
        class/useraudittrail.cpp \
        config.cpp \
        function.cpp \
        handler/ajax.cpp \
        mail/httphandler.cpp \
        main.cpp \
        router.cpp \
        test/test.cpp \
        test/user.cpp

# Default rules for deployment.
qnx: target.path = /tmp/$${TARGET}/bin
else: unix:!android: target.path = /opt/$${TARGET}/bin
!isEmpty(target.path): INSTALLS += target

HEADERS += \
    class/ErrorCode.h \
    class/adminfunction.h \
    class/datakart.h \
    class/panelfunction.h \
    class/totp.h \
    class/tuser.h \
    class/useraudittrail.h \
    config.h \
    enums.h \
    function.h \
    handler/ajax.h \
    mail/httphandler.h \
    misc/describe.h \
    router.h \
    test/test.h \
    test/user.h

DISTFILES += \
    local.pri

RESOURCES += \
    db.qrc

INCLUDEPATH += $$PWD/cotp/src/
