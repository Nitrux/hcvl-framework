import QtQuick
import QtQuick.Layouts
import org.mauikit.controls as Maui
import ".."

PolicyDialog {
    id: window
    title: qsTr("System Specifications")
    summary: qsTr("This system falls below the recommended hardware specifications.")

    cards: [
        RequestCard {
            heading: qsTr("Hardware Requirements")
            description: qsTr("Components below the minimum are highlighted. Performance may be degraded on this system.")
            iconName: "computer"

            GridLayout {
                Layout.fillWidth: true
                visible: hardwareRows.length > 0
                columns: window.isWide ? 2 : 1
                uniformCellWidths: true
                columnSpacing: Maui.Style.space.medium
                rowSpacing: Maui.Style.space.small
                Repeater {
                    model: hardwareRows
                    delegate: Maui.FlexSectionItem {
                        required property var modelData
                        Layout.fillWidth: true
                        flat: true
                        label1.text: modelData.label
                        label2.text: qsTr("Detected: %1 · Minimum: %2").arg(modelData.detected).arg(modelData.minimum)
                        label2.textFormat: Text.PlainText
                        label2.wrapMode: Text.Wrap
                        label2.color: modelData.low ? Maui.Theme.negativeTextColor : Maui.Theme.textColor
                    }
                }
            }
        },
        DetailsCard {
            documentation: "https://nxos.org/documentation/getting-started/system-requirements/minimum/"
            entries: [
                { label: qsTr("Processor support"), value: qsTr("Nitrux uses software compiled for x86-64-v3. Some older high-end processors may meet the requirements.") },
                { label: qsTr("Performance"), value: qsTr("Caching and memory tuning cannot compensate for insufficient cores or RAM. Nitrux does not target low-spec hardware.") }
            ]
        }
    ]
}
