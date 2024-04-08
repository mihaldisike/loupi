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
        class/container.cpp \
        class/datakart.cpp \
        class/diteruser.cpp \
        class/dovecot.cpp \
        class/eventlistener.cpp \
        class/panelfunction.cpp \
        class/sslpath.cpp \
        class/useraudittrail.cpp \
        config.cpp \
        function.cpp \
        handler/ajax.cpp \
        handler/container.cpp \
        lxcfunction.cpp \
        mail/MailAccountManager.cpp \
        mail/httphandler.cpp \
        main.cpp \
        router.cpp \
        test/container.cpp \
        test/mail.cpp \
        test/test.cpp \
        test/user.cpp

# Default rules for deployment.
qnx: target.path = /tmp/$${TARGET}/bin
else: unix:!android: target.path = /opt/$${TARGET}/bin
!isEmpty(target.path): INSTALLS += target

HEADERS += \
    class/ErrorCode.h \
    class/Script.h \
    class/adminfunction.h \
    class/container.h \
    class/datakart.h \
    class/diteruser.h \
    class/dovecot.h \
    class/eventlistener.h \
    class/panelfunction.h \
    class/sslpath.h \
    class/useraudittrail.h \
    config.h \
    enums.h \
    function.h \
    handler/ajax.h \
    handler/container.h \
    lxcfunction.h \
    mail/MailAccountManager.h \
    mail/httphandler.h \
    misc/describe.h \
    router.h \
    test/container.h \
    test/mail.h \
    test/test.h \
    test/user.h

DISTFILES += \
    local.pri

RESOURCES +=
