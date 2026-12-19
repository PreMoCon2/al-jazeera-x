import QtQuick 2.6
import Sailfish.Silica 1.0

ListItem {
    id: card
    property QtObject brand
    property string headline
    property string description
    property string category
    property string dateLabel
    property url thumbnail
    property bool lead
    property bool breaking
    property bool saved
    property var story
    property int pad: Theme.paddingMedium
    signal saveFailed()

    contentHeight: body.height + 3 * pad
    Accessible.name: headline

    Rectangle {
        anchors.top: parent.top
        anchors.left: parent.left
        anchors.right: parent.right
        height: card.contentHeight - card.pad
        radius: Theme.paddingMedium
        border.color: card.lead ? "#c3d9f6" : card.brand.line
        color: card.highlighted ? card.brand.fog : card.brand.white
        gradient: card.lead && !card.highlighted ? leadGradient : null
        Gradient {
            id: leadGradient
            GradientStop { position: 0; color: card.brand.fog }
            GradientStop { position: 1; color: card.brand.white }
        }
    }

    Column {
        id: body
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: parent.top
        anchors.margins: card.pad
        spacing: Theme.paddingSmall

        Item {
            width: parent.width
            height: metadata.implicitHeight
            Label {
                id: metadata
                width: parent.width - (savedTag.visible ? savedTag.width + card.pad : 0)
                text: card.breaking ? qsTr("Breaking news") : card.category
                color: card.breaking ? card.brand.red : card.brand.blue
                font.pixelSize: Theme.fontSizeExtraSmall
                font.capitalization: Font.AllUppercase
                font.letterSpacing: 0.6
                font.weight: Font.DemiBold
                elide: Text.ElideRight
                textFormat: Text.PlainText
            }
            Label {
                id: savedTag
                anchors.right: parent.right
                visible: card.saved
                text: qsTr("Saved")
                color: card.brand.blue
                font.pixelSize: Theme.fontSizeExtraSmall
            }
        }
        Image {
            width: parent.width
            height: visible ? Math.round(width * 0.49) : 0
            visible: status === Image.Ready
            source: card.thumbnail
            sourceSize.width: width
            fillMode: Image.PreserveAspectCrop
            asynchronous: true
        }
        Label {
            width: parent.width
            text: card.headline
            color: card.brand.ink
            font.family: Theme.fontFamilyHeading
            font.pixelSize: card.lead ? Theme.fontSizeLarge : Theme.fontSizeMedium
            font.weight: Font.DemiBold
            wrapMode: Text.Wrap
            textFormat: Text.PlainText
        }
        Label {
            width: parent.width
            visible: text.length > 0
            text: card.description
            color: card.brand.muted
            font.pixelSize: Theme.fontSizeSmall
            maximumLineCount: card.lead ? 3 : 2
            wrapMode: Text.Wrap
            elide: Text.ElideRight
            textFormat: Text.PlainText
        }
        Label {
            visible: text.length > 0
            text: card.dateLabel
            color: card.brand.muted
            font.pixelSize: Theme.fontSizeExtraSmall
            textFormat: Text.PlainText
        }
    }

    menu: ContextMenu {
        MenuItem {
            text: card.saved ? qsTr("Remove bookmark") : qsTr("Bookmark")
            onDelayedClick: {
                if (!news.toggleBookmark(card.story))
                    card.saveFailed()
            }
        }
    }
}
