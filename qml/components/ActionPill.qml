import QtQuick 2.6
import Sailfish.Silica 1.0

BackgroundItem {
    id: button
    property string text
    property string accessibleName: text
    property QtObject brand
    property bool selected: false
    property bool solid: false

    implicitWidth: caption.implicitWidth + 2 * Theme.paddingMedium
    implicitHeight: Theme.itemSizeSmall
    opacity: enabled ? 1 : 0.45
    Accessible.name: accessibleName
    Accessible.role: Accessible.Button

    Rectangle {
        anchors.fill: parent
        radius: Theme.paddingMedium
        color: button.solid ? button.brand.blue
                            : button.highlighted || button.selected ? button.brand.fog : button.brand.white
        border.color: button.solid ? color : button.selected ? button.brand.blue : button.brand.line
    }
    Label {
        id: caption
        anchors.centerIn: parent
        text: button.text
        textFormat: Text.PlainText
        color: button.solid ? button.brand.white : button.selected ? button.brand.blue : button.brand.ink
        font.pixelSize: Theme.fontSizeExtraSmall
        font.weight: Font.DemiBold
    }
}
