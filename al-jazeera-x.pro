TEMPLATE = app
TARGET = al-jazeera-x
CONFIG += sailfishapp c++11
QT += network
SAILFISHAPP_ICONS = 86x86 108x108 128x128 172x172

SOURCES += src/main.cpp src/newsmodel.cpp
HEADERS += src/newsmodel.h
RESOURCES += branding.qrc

DISTFILES += LICENSE \
             al-jazeera-x.desktop \
             rpm/al-jazeera-x.spec \
             qml/al-jazeera-x.qml \
             qml/BrandCover.qml \
             qml/components/ActionPill.qml \
             qml/components/StoryCard.qml \
             qml/pages/NewsPage.qml \
             qml/pages/StoryPage.qml
