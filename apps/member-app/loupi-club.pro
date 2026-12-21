QT = core

CONFIG += c++2b cmdline

WITH_BOOST_BEAST = true
WITH_SODIUM = true
WITH_SSL = true
WITH_Jemalloc = true
withMinCurl = true
withQrCode = true
withAPCU = true

include(rbk/rbk.pri)
exists(local.pri){
    include(local.pri)
}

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
        class/countrylock.cpp \
        class/countryrequest.cpp \
        class/datakart.cpp \
        class/eliteseat.cpp \
        class/geocountry.cpp \
        class/memberaccount.cpp \
        class/geoname.cpp \
        class/pageview.cpp \
        class/paddle.cpp \
        class/panelfunction.cpp \
        class/points.cpp \
        class/membership.cpp \
        class/totp.cpp \
        class/tuser.cpp \
        class/useraudittrail.cpp \
        config.cpp \
        function.cpp \
        handler/ajax.cpp \
        mail/httphandler.cpp \
        main.cpp \
        router.cpp

HEADERS += \
    class/ErrorCode.h \
    class/adminfunction.h \
    class/countrylock.h \
    class/countryrequest.h \
    class/datakart.h \
    class/eliteseat.h \
    class/geocountry.h \
    class/memberaccount.h \
    class/geoname.h \
    class/pageview.h \
    class/paddle.h \
    class/panelfunction.h \
    class/points.h \
    class/membership.h \
    class/totp.h \
    class/tuser.h \
    class/useraudittrail.h \
    config.h \
    enums.h \
    function.h \
    handler/ajax.h \
    mail/httphandler.h \
    misc/describe.h \
    router.h

DISTFILES += \
    local.pri

RESOURCES += \
    db.qrc

# Country/network lookups (class/geocountry), DB-IP Lite databases.
LIBS += -lmaxminddb

# Boost 1.93: rbk/BoostJson needs charconv (libboost_charconv1_93_0-devel).
LIBS += -lboost_charconv

INCLUDEPATH += $$PWD/cotp/src/

exists(local.pri){
    include(local.pri)
}
