import QtQuick

Loader {
    source: "views/" + dialogComponent + ".qml"
    readonly property bool dialogReady: status === Loader.Ready
    readonly property bool accepted: dialogReady && item.accepted
}
