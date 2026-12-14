QT += widgets \
               core\
               gui\
               sql\
               network
CONFIG += c++17

# You can make your code fail to compile if it uses deprecated APIs.
# In order to do so, uncomment the following line.
#DEFINES += QT_DISABLE_DEPRECATED_BEFORE=0x060000    # disables all the APIs deprecated before Qt 6.0.0

INCLUDEPATH += $$PWD/src \
               $$PWD/src/ui \
               $$PWD/src/core \
               $$PWD/src/ai \
               $$PWD/src/dao

SOURCES += main.cpp \
           src/ai/aiservice.cpp \
           src/core/queryworker.cpp \
           src/core/sqlguard.cpp \
           src/ui/mainwindow.cpp

HEADERS += src/ui/mainwindow.h \
    src/ai/aiservice.h \
    src/core/queryworker.h \
    src/core/sqlguard.h

FORMS += src/ui/mainwindow.ui


# Default rules for deployment.
qnx: target.path = /tmp/$${TARGET}/bin
else: unix:!android: target.path = /opt/$${TARGET}/bin
!isEmpty(target.path): INSTALLS += target
