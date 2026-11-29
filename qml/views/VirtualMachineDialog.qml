import QtQuick
import ".."

PolicyDialog {
    id: window
    title: qsTr("Virtualizing Nitrux")
    summary: qsTr("Nitrux is running in a virtual machine.")

    cards: [
        RequestCard {
            heading: qsTr("The System Will Reboot")
            description: qsTr("Nitrux is tuned for physical systems. Performance and support are limited in a guest environment.")
            iconName: "computer"
        },
        DetailsCard {
            documentation: "https://nxos.org/documentation/getting-started/system-requirements/minimum/"
            entries: [
                { label: qsTr("Guest integration"), value: qsTr("SPICE integration, the QXL X.Org driver, and Hyper-V modules, daemons, and OpenRC services are no longer included.") },
                { label: qsTr("Performance"), value: qsTr("Nitrux may run in most hypervisors. Guest configurations and hypervisor quirks can further limit performance.") },
                { label: qsTr("Support"), value: qsTr("Bug reports about running Nitrux as a guest VM will be closed.") }
            ]
        }
    ]
}
