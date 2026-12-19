import QtQuick 2.6
import Sailfish.Silica 1.0

CoverBackground {
    id: brandCover
    property QtObject brand

    Rectangle {
        anchors.fill: parent
        color: brandCover.brand.white
    }
    Image {
        anchors.fill: parent
        anchors.margins: Theme.paddingSmall
        source: brandCover.brand.logo
        sourceSize.width: width
        fillMode: Image.PreserveAspectFit
    }
}
