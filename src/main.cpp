#include "newsmodel.h"

#include <QGuiApplication>
#include <QQmlContext>
#include <QQuickView>
#include <QScopedPointer>
#include <sailfishapp.h>

int main(int argc, char *argv[])
{
    QScopedPointer<QGuiApplication> app(SailfishApp::application(argc, argv));
    QCoreApplication::setOrganizationName(QStringLiteral("local.aljazeerax"));
    QCoreApplication::setApplicationName(QStringLiteral("AlJazeeraX"));

    NewsModel news;
    QScopedPointer<QQuickView> view(SailfishApp::createView());
    view->rootContext()->setContextProperty(QStringLiteral("news"), &news);
    view->setColor(QColor(QStringLiteral("#f4f7fc")));
    view->setSource(SailfishApp::pathTo(QStringLiteral("qml/al-jazeera-x.qml")));
    if (view->status() == QQuickView::Error)
        return 1;

    view->show();
    return app->exec();
}
