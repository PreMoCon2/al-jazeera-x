import QtQuick 2.6
import Sailfish.Silica 1.0
import "../components"

Page {
    id: page
    property QtObject brand
    property var story
    property string actionError
    readonly property bool saved: news.bookmarkRevision >= 0 && news.isBookmarked(story.url)
    readonly property real readingScale: [0.88, 1, 1.25][news.readingSize]
    readonly property int gutter: Theme.horizontalPageMargin
    readonly property int contentWidth: Math.min(width - 2 * gutter, 10 * Theme.itemSizeSmall)
    allowedOrientations: Orientation.All
    backgroundColor: brand.paper

    SilicaFlickable {
        anchors.fill: parent
        clip: true
        contentHeight: content.height + 2 * Theme.paddingLarge
        VerticalScrollDecorator {}
        Column {
            id: content
            y: Theme.paddingLarge
            width: page.contentWidth
            anchors.horizontalCenter: parent.horizontalCenter
            spacing: Theme.paddingLarge

            Row {
                spacing: Theme.paddingSmall
                ActionPill {
                    brand: page.brand
                    text: qsTr("Back")
                    width: implicitWidth
                    height: implicitHeight
                    onClicked: pageStack.pop()
                }
                ActionPill {
                    brand: page.brand
                    text: "A−"
                    accessibleName: qsTr("Smaller reading text")
                    width: implicitWidth
                    height: implicitHeight
                    enabled: news.readingSize > 0
                    onClicked: --news.readingSize
                }
                ActionPill {
                    brand: page.brand
                    text: "A+"
                    accessibleName: qsTr("Larger reading text")
                    width: implicitWidth
                    height: implicitHeight
                    enabled: news.readingSize < 2
                    onClicked: ++news.readingSize
                }
            }

            Column {
                width: parent.width
                spacing: Theme.paddingSmall
                Label {
                    width: parent.width
                    text: page.story.breaking ? qsTr("Breaking news") : (page.story.categories[0] || qsTr("News"))
                    color: page.story.breaking ? page.brand.red : page.brand.blue
                    font.pixelSize: Theme.fontSizeExtraSmall
                    font.weight: Font.DemiBold
                    font.capitalization: Font.AllUppercase
                    font.letterSpacing: 0.6
                    textFormat: Text.PlainText
                }
                Label {
                    width: parent.width
                    text: page.story.title
                    color: page.brand.ink
                    font.family: Theme.fontFamilyHeading
                    font.pixelSize: Math.round(Theme.fontSizeLarge * page.readingScale)
                    font.weight: Font.DemiBold
                    wrapMode: Text.Wrap
                    textFormat: Text.PlainText
                }
                Label {
                    width: parent.width
                    text: page.story.published
                          ? qsTr("Al Jazeera · %1").arg(Qt.formatDateTime(new Date(page.story.published), "d MMM yyyy · hh:mm"))
                          : "Al Jazeera"
                    color: page.brand.muted
                    font.pixelSize: Theme.fontSizeExtraSmall
                    wrapMode: Text.Wrap
                    textFormat: Text.PlainText
                }
            }

            Rectangle { width: parent.width; height: 1; color: page.brand.line }
            Image {
                width: parent.width
                height: visible ? Math.round(width * 0.56) : 0
                visible: status === Image.Ready
                source: page.story.image
                asynchronous: true
                sourceSize.width: width
                fillMode: Image.PreserveAspectCrop
            }
            Label {
                width: parent.width
                visible: text.length > 0
                text: page.story.description
                color: page.brand.ink
                font.pixelSize: Math.round(Theme.fontSizeMedium * page.readingScale)
                wrapMode: Text.Wrap
                textFormat: Text.PlainText
                lineHeight: 1.25
            }
            ActionPill {
                width: parent.width
                height: implicitHeight
                brand: page.brand
                solid: true
                text: qsTr("Read on Al Jazeera")
                onClicked: {
                    if (!Qt.openUrlExternally(page.story.url))
                        page.actionError = qsTr("Couldn’t open the browser.")
                    else
                        page.actionError = ""
                }
            }
            ActionPill {
                width: parent.width
                height: implicitHeight
                brand: page.brand
                selected: page.saved
                text: page.saved ? qsTr("Remove bookmark") : qsTr("Bookmark story")
                onClicked: {
                    page.actionError = news.toggleBookmark(page.story) ? ""
                        : qsTr("Couldn’t update bookmarks on this device.")
                }
            }
            Label {
                width: parent.width
                visible: page.actionError.length > 0
                text: page.actionError
                color: page.brand.red
                wrapMode: Text.Wrap
            }
        }
    }
}
