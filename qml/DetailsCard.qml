import QtQuick
import QtQuick.Window
import QtQuick.Controls
import QtQuick.Layouts
import org.mauikit.controls as Maui

PolicyCard {
    id: details
    property var entries
    property string documentation
    property bool expanded: false

    Maui.SectionHeader {
        Layout.fillWidth: true
        text1: qsTr("Policy Details")
        text2: qsTr("Review the policy behind this message.")
        label2.wrapMode: Text.Wrap
    }
    Maui.FlexSectionItem {
        Layout.fillWidth: true
        flat: true
        label1.text: qsTr("Show details")
        template.content: Switch {
            id: disclosure
            Accessible.name: qsTr("Show details")
            onToggled: details.expanded = !details.expanded
            checked: details.expanded
            enabled: !details.expanded
        }
    }
    Repeater {
        model: details.expanded ? details.entries : []
        delegate: Maui.FlexSectionItem {
            required property var modelData
            Layout.fillWidth: true
            flat: true
            label1.text: modelData.label
            label2.text: modelData.value
            label2.wrapMode: Text.Wrap
        }
    }
    Maui.FlexSectionItem {
        visible: details.expanded && !!details.documentation
        Layout.fillWidth: true
        flat: true
        label1.text: qsTr("Documentation")
        label2.text: details.documentation || ""
        label2.wrapMode: Text.Wrap
        label2.color: Maui.Theme.linkColor
        label2.font.underline: true
        onClicked: Qt.openUrlExternally(details.documentation)
    }
}
