#pragma once

#include <QAbstractListModel>
#include <QByteArray>
#include <QDateTime>
#include <QNetworkAccessManager>
#include <QStringList>
#include <QTimer>
#include <QUrl>
#include <QVariantMap>
#include <QVector>

class QNetworkReply;

class NewsModel : public QAbstractListModel
{
    Q_OBJECT
    Q_PROPERTY(int count READ count NOTIFY viewChanged)
    Q_PROPERTY(QStringList categories READ categories NOTIFY viewChanged)
    Q_PROPERTY(QString category READ category WRITE setCategory NOTIFY filtersChanged)
    Q_PROPERTY(QString query READ query WRITE setQuery NOTIFY filtersChanged)
    Q_PROPERTY(ViewMode viewMode READ viewMode WRITE setViewMode NOTIFY filtersChanged)
    Q_PROPERTY(bool loading READ loading NOTIFY networkStateChanged)
    Q_PROPERTY(QString error READ error NOTIFY networkStateChanged)
    Q_PROPERTY(QDateTime lastUpdated READ lastUpdated NOTIFY networkStateChanged)
    Q_PROPERTY(int readingSize READ readingSize WRITE setReadingSize NOTIFY readingSizeChanged)
    Q_PROPERTY(int bookmarkRevision READ bookmarkRevision NOTIFY bookmarksChanged)

public:
    enum ViewMode { Latest, Breaking, Saved };
    Q_ENUM(ViewMode)

    explicit NewsModel(QObject *parent = nullptr);
    ~NewsModel() override;
    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    int count() const;
    QStringList categories() const;
    QString category() const;
    QString query() const;
    ViewMode viewMode() const;
    bool loading() const;
    QString error() const;
    QDateTime lastUpdated() const;
    int readingSize() const;
    int bookmarkRevision() const;

    void setCategory(const QString &category);
    void setQuery(const QString &query);
    void setViewMode(ViewMode mode);
    void setReadingSize(int size);

    Q_INVOKABLE void refresh();
    Q_INVOKABLE QVariantMap articleAt(int row) const;
    Q_INVOKABLE bool isBookmarked(const QString &url) const;
    Q_INVOKABLE bool toggleBookmark(const QVariantMap &article);

signals:
    void viewChanged();
    void filtersChanged();
    void networkStateChanged();
    void readingSizeChanged();
    void bookmarksChanged();

private:
    struct Article {
        QString title;
        QString description;
        QStringList categories;
        QDateTime published;
        QUrl url;
        QUrl image;
        bool breaking = false;
    };

    enum Role {
        StoryTitleRole = Qt::UserRole + 1, StoryDescriptionRole, StoryCategoryRole,
        StoryDateRole, StoryImageRole, StoryBreakingRole, StorySavedRole
    };

    static QVector<Article> parseFeed(const QByteArray &xml);
    static QVariantMap toMap(const Article &article);
    static Article fromMap(const QVariantMap &map);
    static bool writeFile(const QString &path, const QByteArray &data);
    void rebuild();
    void request(const QUrl &url, int redirectCount);
    void finish(QNetworkReply *reply, int redirectCount);
    void loadLocalData();
    void setNetworkState(bool loading, const QString &error = QString());

    QNetworkAccessManager m_network;
    QTimer m_timeout;
    QNetworkReply *m_reply = nullptr;
    QByteArray m_response;
    QString m_requestError;
    QVector<Article> m_feed;
    QVector<Article> m_bookmarks;
    QVector<Article> m_visible;
    QStringList m_categories;
    QString m_category;
    QString m_query;
    QString m_error;
    QString m_cachePath;
    QString m_bookmarkPath;
    QDateTime m_lastUpdated;
    ViewMode m_viewMode = Latest;
    bool m_loading = false;
    int m_readingSize = 1;
    int m_bookmarkRevision = 0;
};
