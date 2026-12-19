import QtQuick 2.6
import Sailfish.Silica 1.0
import "pages"

ApplicationWindow {
    id: app

    readonly property QtObject brand: QtObject {
        readonly property color paper: "#f4f7fc"
        readonly property color white: "#ffffff"
        readonly property color fog: "#e8f1fd"
        readonly property color line: "#d8e4f3"
        readonly property color ink: "#122442"
        readonly property color muted: "#4d617e"
        readonly property color blue: "#1762ca"
        readonly property color red: "#b82138"
        readonly property color rose: "#fbeaf0"
        readonly property url logo: "qrc:/brand/logo-white.png"
    }

    initialPage: Component { NewsPage { brand: app.brand } }
    cover: Component { BrandCover { brand: app.brand } }
    Component.onCompleted: news.refresh()
}
