import QtQuick
import ".."

PolicyDialog {
    confirmExecution: vxmAvailable
    acceptText: vxmAvailable ? qsTr("Open VxM") : qsTranslate("PolicyDialog", "OK")
    title: qsTr("Windows Application")
    summary: qsTr("This file targets Windows and cannot run as a native Linux application.")

    cards: [
        RequestCard {
            heading: qsTr("Run in a Virtual Machine")
            description: qsTr("Create a Windows VM in VxM and copy this file into it. GPU passthrough requires two GPUs, IOMMU and UEFI boot support.")
            iconName: "application-x-ms-dos-executable"
            subjectText: subject
        },
        DetailsCard {
            entries: [
                { label: qsTr("Installation"), value: qsTr("Use a Windows VM in VxM or a Linux version of the application.") }
            ]
        }
    ]
}
