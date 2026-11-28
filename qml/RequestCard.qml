import QtQuick
import QtQuick.Window
import QtQuick.Controls
import QtQuick.Layouts
import org.mauikit.controls as Maui

PolicyCard {
    id: card
    property string heading
    property string description
    property string iconName
    property string subjectText

    GridLayout {
        Layout.fillWidth: true
        columns: card.Window.window && card.Window.window.isWide ? 2 : 1
        columnSpacing: Maui.Style.space.medium
        rowSpacing: Maui.Style.space.small

        Maui.IconItem {
            Layout.alignment: Qt.AlignHCenter | Qt.AlignVCenter
            iconSizeHint: 64
            iconSource: card.iconName
        }
        ColumnLayout {
            Layout.fillWidth: true
            spacing: Maui.Style.space.small

            Maui.SectionHeader {
                id: requestHeader
                Layout.fillWidth: true
                text1: card.heading
                text2: card.description
                label1.wrapMode: Text.WordWrap
                label2.wrapMode: Text.Wrap
            }
            Label {
                Layout.fillWidth: true
                Layout.leftMargin: requestHeader.leftPadding
                visible: card.subjectText.length > 0
                text: card.subjectText
                textFormat: Text.PlainText
                wrapMode: Text.WrapAnywhere
                font: Maui.Style.monospacedFont
            }
        }
    }
}
