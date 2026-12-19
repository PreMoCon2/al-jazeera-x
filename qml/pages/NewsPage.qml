import QtQuick 2.6
import Sailfish.Silica 1.0
import "../components"

Page {
    id: page
    property QtObject brand
    property string saveError
    readonly property int gutter: Theme.horizontalPageMargin
    readonly property int contentWidth: Math.min(width - 2 * gutter, 10 * Theme.itemSizeSmall)
    allowedOrientations: Orientation.All
    backgroundColor: brand.paper

    function selectMode(mode) {
        if (feed.headerItem) feed.headerItem.dismissSearch(true)
        news.viewMode = mode
    }

    function dateLabel(date) {
        if (isNaN(date.getTime())) return ""
        return Qt.formatDateTime(date, "d MMM yyyy · hh:mm")
    }

    function emptyMessage() {
        if (news.query.trim().length > 0)
            return qsTr("No stories match your search.")
        if (news.viewMode === 2)
            return qsTr("Bookmark a story to find it here.")
        if (news.viewMode === 1)
            return qsTr("No stories in the feed are marked as breaking.")
        return qsTr("Pull down to refresh the feed.")
    }

    SilicaListView {
        id: feed
        anchors.fill: parent
        clip: true
        model: news
        spacing: 0
        cacheBuffer: 2 * Theme.itemSizeLarge
        VerticalScrollDecorator {}

        PullDownMenu {
            quickSelect: true
            busy: news.loading
            highlightColor: page.brand.blue
            backgroundColor: page.brand.fog
            MenuItem {
                text: qsTr("Refresh news")
                color: page.brand.ink
                onClicked: news.refresh()
            }
        }

        header: Item {
            function dismissSearch(resetTopics) {
                search.focus = false
                if (resetTopics) categoryRail.contentX = 0
            }

            width: feed.width
            height: heading.height + Theme.paddingMedium
            Column {
                id: heading
                width: page.contentWidth
                anchors.horizontalCenter: parent.horizontalCenter
                spacing: Theme.paddingMedium

                Item { width: 1; height: Theme.paddingLarge }
                Rectangle {
                    width: parent.width
                    height: Math.max(brandTitle.implicitHeight + 2 * Theme.paddingLarge, 1.33 * Theme.itemSizeSmall)
                    radius: Theme.paddingMedium
                    color: page.brand.white
                    border.color: page.brand.line
                    Image {
                        id: logo
                        anchors.left: parent.left
                        anchors.leftMargin: Theme.paddingSmall
                        anchors.verticalCenter: parent.verticalCenter
                        width: Math.min(0.30 * parent.width, 1.32 * Theme.itemSizeSmall)
                        height: width
                        source: page.brand.logo
                        sourceSize.width: Math.round(2 * width)
                        fillMode: Image.PreserveAspectFit
                    }
                    Label {
                        id: brandTitle
                        anchors.left: logo.right
                        anchors.leftMargin: Theme.paddingSmall
                        anchors.right: parent.right
                        anchors.rightMargin: Theme.paddingMedium
                        anchors.verticalCenter: parent.verticalCenter
                        text: "Al Jazeera X"
                        color: page.brand.ink
                        font.family: Theme.fontFamilyHeading
                        font.pixelSize: Theme.fontSizeLarge
                        font.weight: Font.Bold
                        elide: Text.ElideRight
                    }
                }

                Row {
                    id: tabs
                    width: parent.width
                    spacing: Theme.paddingSmall
                    Repeater {
                        model: [qsTr("Latest"), qsTr("Breaking"), qsTr("Saved")]
                        ActionPill {
                            width: (tabs.width - 2 * tabs.spacing) / 3
                            height: implicitHeight
                            brand: page.brand
                            text: modelData
                            selected: news.viewMode === index
                            onClicked: page.selectMode(index)
                        }
                    }
                }

                Rectangle {
                    width: parent.width
                    height: search.height
                    radius: Theme.paddingMedium
                    color: page.brand.white
                    border.color: search.activeFocus ? page.brand.blue : page.brand.line
                    SearchField {
                        id: search
                        width: parent.width
                        labelVisible: false
                        placeholderText: qsTr("Search stories")
                        placeholderColor: page.brand.muted
                        color: page.brand.ink
                        background: Component { Item {} }
                        onTextChanged: news.query = text
                    }
                }

                SilicaFlickable {
                    id: categoryRail
                    width: parent.width
                    height: visible ? Theme.itemSizeSmall : 0
                    visible: news.categories.length > 0
                    contentWidth: categoryRow.width
                    contentHeight: height
                    flickableDirection: Flickable.HorizontalFlick
                    clip: true
                    Row {
                        id: categoryRow
                        height: categoryRail.height
                        spacing: Theme.paddingSmall
                        Repeater {
                            model: [""].concat(news.categories)
                            ActionPill {
                                width: implicitWidth
                                height: categoryRail.height
                                brand: page.brand
                                text: modelData || qsTr("All topics")
                                selected: news.category === modelData
                                onClicked: news.category = modelData
                            }
                        }
                    }
                }

                Rectangle {
                    width: parent.width
                    height: visible ? statusContent.height + 2 * Theme.paddingMedium : 0
                    visible: (news.viewMode !== 2 && news.error.length > 0) || page.saveError.length > 0
                    color: page.brand.rose
                    radius: Theme.paddingMedium
                    Column {
                        id: statusContent
                        x: Theme.paddingMedium
                        y: Theme.paddingMedium
                        width: parent.width - 2 * x
                        spacing: Theme.paddingSmall
                        Label {
                            width: parent.width
                            text: page.saveError || news.error
                            wrapMode: Text.Wrap
                            color: page.brand.ink
                            font.pixelSize: Theme.fontSizeSmall
                        }
                        ActionPill {
                            brand: page.brand
                            text: page.saveError ? qsTr("Dismiss") : qsTr("Try again")
                            width: implicitWidth
                            height: implicitHeight
                            onClicked: {
                                if (page.saveError) page.saveError = ""
                                else news.refresh()
                            }
                        }
                    }
                }

                Item {
                    width: parent.width
                    height: listTitle.implicitHeight
                    Label {
                        id: listTitle
                        text: news.viewMode === 2 ? qsTr("Bookmarks")
                              : news.viewMode === 1 ? qsTr("Breaking news") : qsTr("Latest stories")
                        color: page.brand.ink
                        font.family: Theme.fontFamilyHeading
                        font.pixelSize: Theme.fontSizeMedium
                        font.weight: Font.DemiBold
                    }
                    Label {
                        anchors.right: parent.right
                        anchors.verticalCenter: listTitle.verticalCenter
                        visible: news.count > 0
                        text: news.count === 1 ? qsTr("1 story") : qsTr("%1 stories").arg(news.count)
                        color: page.brand.muted
                        font.pixelSize: Theme.fontSizeExtraSmall
                    }
                }
            }
        }

        delegate: Item {
            id: storyEntry
            width: feed.width
            height: storyCard.height
            StoryCard {
                id: storyCard
                width: page.contentWidth
                anchors.horizontalCenter: parent.horizontalCenter
                brand: page.brand
                headline: storyTitle
                description: storyDescription
                category: storyCategory
                dateLabel: page.dateLabel(new Date(storyDate))
                thumbnail: storyImage
                lead: index === 0 && news.viewMode !== 2
                breaking: storyBreaking
                saved: storySaved
                story: news.articleAt(index)
                onSaveFailed: page.saveError = qsTr("Couldn’t update bookmarks on this device.")
                onClicked: {
                    if (feed.headerItem) feed.headerItem.dismissSearch(false)
                    pageStack.push(Qt.resolvedUrl("StoryPage.qml"), { brand: page.brand, story: news.articleAt(index) })
                }
            }
        }

        footer: Item {
            width: feed.width
            height: news.count === 0 ? Math.max(Theme.itemSizeLarge, emptyBox.height + Theme.paddingLarge) : Theme.paddingMedium
            Column {
                id: emptyBox
                width: page.contentWidth
                anchors.horizontalCenter: parent.horizontalCenter
                visible: news.count === 0
                spacing: Theme.paddingSmall
                BusyIndicator {
                    anchors.horizontalCenter: parent.horizontalCenter
                    size: BusyIndicatorSize.Small
                    visible: running
                    running: news.loading && news.viewMode !== 2 && news.query.length === 0
                }
                Label {
                    width: parent.width
                    text: busyText()
                    color: page.brand.muted
                    horizontalAlignment: Text.AlignHCenter
                    wrapMode: Text.Wrap
                    font.pixelSize: Theme.fontSizeSmall
                    function busyText() {
                        if (news.loading && news.viewMode !== 2 && news.query.length === 0)
                            return qsTr("Loading stories…")
                        if (news.error && news.viewMode !== 2) return ""
                        return page.emptyMessage()
                    }
                }
            }
        }
    }
}
