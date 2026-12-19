#include "newsmodel.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLocale>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QSaveFile>
#include <QSettings>
#include <QStandardPaths>
#include <QTextDocumentFragment>
#include <QXmlStreamReader>
#include <algorithm>

namespace {
const QUrl feedUrl(QStringLiteral("https://www.aljazeera.com/xml/rss/all.xml"));
const int maximumFeedBytes = 2 * 1024 * 1024;

QUrl publisherUrl(const QString &text)
{
    const QUrl url = feedUrl.resolved(QUrl(text.trimmed()));
    const QString host = url.host();
    if (text.trimmed().isEmpty() || !url.isValid() || url.scheme() != QLatin1String("https")
            || !url.userInfo().isEmpty() || (url.port() != -1 && url.port() != 443)
            || (host != QLatin1String("aljazeera.com")
                && !host.endsWith(QLatin1String(".aljazeera.com"))))
        return QUrl();
    return url.adjusted(QUrl::RemoveFragment);
}

QString plainText(const QString &text)
{
    if (!text.contains(QLatin1Char('<')) && !text.contains(QLatin1Char('&')))
        return text.simplified();
    return QTextDocumentFragment::fromHtml(text).toPlainText().simplified();
}

bool isBreakingLabel(const QString &label)
{
    return label.compare(QLatin1String("Breaking"), Qt::CaseInsensitive) == 0
            || label.compare(QLatin1String("Breaking News"), Qt::CaseInsensitive) == 0;
}
}

NewsModel::NewsModel(QObject *parent) : QAbstractListModel(parent)
{
    const QDir cache(QStandardPaths::writableLocation(QStandardPaths::CacheLocation));
    const QDir data(QStandardPaths::writableLocation(QStandardPaths::AppDataLocation));
    m_cachePath = cache.filePath(QStringLiteral("latest.xml"));
    m_bookmarkPath = data.filePath(QStringLiteral("bookmarks.json"));
    m_readingSize = qBound(0, QSettings().value(QStringLiteral("readingSize"), 1).toInt(), 2);
    m_timeout.setSingleShot(true);
    connect(&m_timeout, &QTimer::timeout, this, [this] {
        if (m_reply) {
            m_requestError = tr("The feed took too long to respond.");
            m_reply->abort();
        }
    });
    loadLocalData();
    rebuild();
}

NewsModel::~NewsModel()
{
    if (m_reply)
        disconnect(m_reply, nullptr, this, nullptr);
}

int NewsModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : m_visible.size();
}

QVariant NewsModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() >= m_visible.size())
        return QVariant();
    const Article &story = m_visible.at(index.row());
    switch (role) {
    case StoryTitleRole: return story.title;
    case StoryDescriptionRole: return story.description;
    case StoryCategoryRole: return story.categories.value(0);
    case StoryDateRole: return story.published;
    case StoryImageRole: return story.image;
    case StoryBreakingRole: return story.breaking;
    case StorySavedRole: return isBookmarked(story.url.toString());
    default: return QVariant();
    }
}

QHash<int, QByteArray> NewsModel::roleNames() const
{
    return {{StoryTitleRole, "storyTitle"}, {StoryDescriptionRole, "storyDescription"},
            {StoryCategoryRole, "storyCategory"}, {StoryDateRole, "storyDate"},
            {StoryImageRole, "storyImage"}, {StoryBreakingRole, "storyBreaking"},
            {StorySavedRole, "storySaved"}};
}

int NewsModel::count() const { return rowCount(); }
QStringList NewsModel::categories() const { return m_categories; }
QString NewsModel::category() const { return m_category; }
QString NewsModel::query() const { return m_query; }
NewsModel::ViewMode NewsModel::viewMode() const { return m_viewMode; }
bool NewsModel::loading() const { return m_loading; }
QString NewsModel::error() const { return m_error; }
QDateTime NewsModel::lastUpdated() const { return m_lastUpdated; }
int NewsModel::readingSize() const { return m_readingSize; }
int NewsModel::bookmarkRevision() const { return m_bookmarkRevision; }

void NewsModel::setCategory(const QString &category)
{
    if (category == m_category)
        return;
    m_category = category;
    emit filtersChanged();
    rebuild();
}

void NewsModel::setQuery(const QString &query)
{
    if (query == m_query)
        return;
    m_query = query;
    emit filtersChanged();
    rebuild();
}

void NewsModel::setViewMode(ViewMode mode)
{
    if (mode == m_viewMode || mode < Latest || mode > Saved)
        return;
    m_viewMode = mode;
    m_category.clear();
    emit filtersChanged();
    rebuild();
}

void NewsModel::setReadingSize(int size)
{
    size = qBound(0, size, 2);
    if (size == m_readingSize)
        return;
    QSettings().setValue(QStringLiteral("readingSize"), size);
    m_readingSize = size;
    emit readingSizeChanged();
}

void NewsModel::rebuild()
{
    const auto &source = m_viewMode == Saved ? m_bookmarks : m_feed;
    const QString search = m_query.simplified();
    QVector<Article> visible;
    QStringList categories;
    for (const Article &article : source) {
        if (m_viewMode == Breaking && !article.breaking)
            continue;
        for (const QString &category : article.categories) {
            if (!categories.contains(category, Qt::CaseInsensitive))
                categories.append(category);
        }
        if (!m_category.isEmpty() && !article.categories.contains(m_category, Qt::CaseInsensitive))
            continue;
        if (!search.isEmpty() && !article.title.contains(search, Qt::CaseInsensitive)
                && !article.description.contains(search, Qt::CaseInsensitive)
                && !article.categories.join(QLatin1Char(' ')).contains(search, Qt::CaseInsensitive))
            continue;
        visible.append(article);
    }
    categories.sort(Qt::CaseInsensitive);
    if (!m_category.isEmpty() && !categories.contains(m_category, Qt::CaseInsensitive)) {
        m_category.clear();
        emit filtersChanged();
        rebuild();
        return;
    }
    beginResetModel();
    m_visible.swap(visible);
    m_categories.swap(categories);
    endResetModel();
    emit viewChanged();
}

void NewsModel::refresh()
{
    if (m_loading)
        return;
    setNetworkState(true);
    request(feedUrl, 0);
}

void NewsModel::request(const QUrl &url, int redirectCount)
{
    m_response.clear();
    m_requestError.clear();
    QNetworkRequest request(url);
    request.setRawHeader("User-Agent", "AlJazeeraX/0.1 (Sailfish OS RSS reader)");
    request.setRawHeader("Accept", "application/rss+xml, application/xml, text/xml");
    QNetworkReply *reply = m_network.get(request);
    m_reply = reply;
    connect(reply, &QNetworkReply::readyRead, this, [this, reply] {
        m_response += reply->read(maximumFeedBytes + 1 - m_response.size());
        if (m_response.size() > maximumFeedBytes || reply->bytesAvailable() > 0) {
            m_requestError = tr("The feed was larger than expected.");
            reply->abort();
        }
    });
    connect(reply, &QNetworkReply::finished, this, [this, reply, redirectCount] {
        finish(reply, redirectCount);
    });
    m_timeout.start(20000);
}

void NewsModel::finish(QNetworkReply *reply, int redirectCount)
{
    m_timeout.stop();
    m_reply = nullptr;
    reply->deleteLater();
    if (!m_requestError.isEmpty()) {
        setNetworkState(false, m_requestError);
        return;
    }
    const auto redirect = reply->attribute(QNetworkRequest::RedirectionTargetAttribute);
    if (redirect.isValid()) {
        const auto target = publisherUrl(reply->url().resolved(redirect.toUrl()).toString());
        if (!target.isEmpty() && redirectCount < 4)
            request(target, redirectCount + 1);
        else
            setNetworkState(false, tr("The publisher returned an unexpected redirect."));
        return;
    }
    if (reply->error() != QNetworkReply::NoError
            || reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt() != 200) {
        setNetworkState(false, tr("Couldn’t reach Al Jazeera. Check your connection and try again."));
        return;
    }
    m_response += reply->read(maximumFeedBytes + 1 - m_response.size());
    if (m_response.size() > maximumFeedBytes) {
        setNetworkState(false, tr("The feed was larger than expected."));
        return;
    }
    auto articles = parseFeed(m_response);
    if (articles.isEmpty()) {
        setNetworkState(false, tr("Al Jazeera returned a feed without readable stories."));
        return;
    }
    m_feed.swap(articles);
    m_lastUpdated = QDateTime::currentDateTime();
    writeFile(m_cachePath, m_response);
    rebuild();
    setNetworkState(false);
}

void NewsModel::setNetworkState(bool loading, const QString &error)
{
    m_loading = loading;
    m_error = error;
    emit networkStateChanged();
}

QVector<NewsModel::Article> NewsModel::parseFeed(const QByteArray &data)
{
    QVector<Article> result;
    if (data.contains("<!DOCTYPE"))
        return result;
    QXmlStreamReader xml(data);
    if (!xml.readNextStartElement() || xml.name() != QLatin1String("rss"))
        return result;
    while (xml.readNextStartElement()) {
        if (xml.name() != QLatin1String("channel")) {
            xml.skipCurrentElement();
            continue;
        }
        while (xml.readNextStartElement()) {
            if (xml.name() != QLatin1String("item")) {
                xml.skipCurrentElement();
                continue;
            }
            Article article;
            while (xml.readNextStartElement()) {
                const QString name = xml.name().toString();
                if (name == QLatin1String("title"))
                    article.title = plainText(xml.readElementText());
                else if (name == QLatin1String("description"))
                    article.description = plainText(xml.readElementText(QXmlStreamReader::IncludeChildElements));
                else if (name == QLatin1String("category")) {
                    const QString label = plainText(xml.readElementText());
                    if (!label.isEmpty() && !article.categories.contains(label, Qt::CaseInsensitive))
                        article.categories.append(label);
                    article.breaking = article.breaking || isBreakingLabel(label);
                } else if (name == QLatin1String("link"))
                    article.url = publisherUrl(xml.readElementText());
                else if (name == QLatin1String("pubDate"))
                    article.published = QDateTime::fromString(xml.readElementText().trimmed(), Qt::RFC2822Date);
                else {
                    const auto attributes = xml.attributes();
                    if (article.image.isEmpty()
                            && ((name == QLatin1String("thumbnail")
                                 && xml.namespaceUri() == QLatin1String("http://search.yahoo.com/mrss/"))
                                || ((name == QLatin1String("enclosure")
                                     || name == QLatin1String("content"))
                                    && attributes.value(QLatin1String("type")).toString().startsWith(QLatin1String("image/")))))
                        article.image = publisherUrl(attributes.value(QLatin1String("url")).toString());
                    xml.skipCurrentElement();
                }
            }
            article.breaking = article.breaking
                    || article.title.startsWith(QLatin1String("Breaking:"), Qt::CaseInsensitive);
            if (!article.title.isEmpty() && !article.url.isEmpty()
                    && std::none_of(result.cbegin(), result.cend(), [&article](const Article &existing) {
                        return existing.url == article.url;
                    }))
                result.append(article);
        }
    }
    if (xml.hasError())
        return {};
    std::stable_sort(result.begin(), result.end(), [](const Article &first, const Article &second) {
        if (first.published.isValid() != second.published.isValid())
            return first.published.isValid();
        return first.published > second.published;
    });
    return result;
}

QVariantMap NewsModel::toMap(const Article &article)
{
    return {{QStringLiteral("title"), article.title}, {QStringLiteral("description"), article.description},
            {QStringLiteral("categories"), article.categories},
            {QStringLiteral("published"), article.published.toString(Qt::ISODate)},
            {QStringLiteral("url"), article.url.toString()}, {QStringLiteral("image"), article.image.toString()},
            {QStringLiteral("breaking"), article.breaking}};
}

NewsModel::Article NewsModel::fromMap(const QVariantMap &map)
{
    Article article;
    article.title = map.value(QStringLiteral("title")).toString().trimmed();
    article.description = map.value(QStringLiteral("description")).toString();
    article.categories = map.value(QStringLiteral("categories")).toStringList();
    article.published = QDateTime::fromString(map.value(QStringLiteral("published")).toString(), Qt::ISODate);
    article.url = publisherUrl(map.value(QStringLiteral("url")).toString());
    article.image = publisherUrl(map.value(QStringLiteral("image")).toString());
    article.breaking = map.value(QStringLiteral("breaking")).toBool();
    return article;
}

QVariantMap NewsModel::articleAt(int row) const
{
    return row >= 0 && row < m_visible.size() ? toMap(m_visible.at(row)) : QVariantMap();
}

bool NewsModel::isBookmarked(const QString &url) const
{
    const QUrl target = publisherUrl(url);
    return std::any_of(m_bookmarks.cbegin(), m_bookmarks.cend(), [&target](const Article &article) {
        return article.url == target;
    });
}

bool NewsModel::toggleBookmark(const QVariantMap &map)
{
    const Article article = fromMap(map);
    if (article.title.isEmpty() || article.url.isEmpty())
        return false;
    QVector<Article> bookmarks = m_bookmarks;
    auto existing = std::find_if(bookmarks.begin(), bookmarks.end(), [&article](const Article &saved) {
        return saved.url == article.url;
    });
    if (existing == bookmarks.end())
        bookmarks.prepend(article);
    else
        bookmarks.erase(existing);
    QJsonArray json;
    for (const Article &saved : bookmarks)
        json.append(QJsonObject::fromVariantMap(toMap(saved)));
    if (!writeFile(m_bookmarkPath, QJsonDocument(json).toJson(QJsonDocument::Compact)))
        return false;
    m_bookmarks.swap(bookmarks);
    ++m_bookmarkRevision;
    emit bookmarksChanged();
    if (m_viewMode == Saved)
        rebuild();
    else if (!m_visible.isEmpty())
        emit dataChanged(index(0), index(m_visible.size() - 1), {StorySavedRole});
    return true;
}

void NewsModel::loadLocalData()
{
    QFile cache(m_cachePath);
    if (cache.open(QIODevice::ReadOnly) && cache.size() <= maximumFeedBytes) {
        m_feed = parseFeed(cache.readAll());
        if (!m_feed.isEmpty())
            m_lastUpdated = QFileInfo(cache).lastModified();
    }
    QFile bookmarks(m_bookmarkPath);
    if (bookmarks.open(QIODevice::ReadOnly)) {
        const auto array = QJsonDocument::fromJson(bookmarks.readAll()).array();
        for (const auto &value : array) {
            const Article article = fromMap(value.toObject().toVariantMap());
            if (!article.title.isEmpty() && !article.url.isEmpty())
                m_bookmarks.append(article);
        }
    }
}

bool NewsModel::writeFile(const QString &path, const QByteArray &data)
{
    if (!QDir().mkpath(QFileInfo(path).absolutePath()))
        return false;
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly) || file.write(data) != data.size())
        return false;
    return file.commit();
}
