import QtQuick
import QtQuick.Window
import QtQuick.Controls
import QtQuick.Layouts
import org.mauikit.controls as Maui

Rectangle {
    default property alias rows: content.data
    Layout.fillWidth: true
    implicitHeight: content.implicitHeight + Maui.Style.contentMargins * 2
    radius: Maui.Style.radiusV
    color: Maui.Theme.alternateBackgroundColor
    border.color: Maui.Theme.backgroundColor
    border.width: 1

    ColumnLayout {
        id: content
        anchors.fill: parent
        anchors.margins: Maui.Style.contentMargins
        spacing: Maui.Style.space.small
    }
}
