import QtQuick
import ".."

PolicyDialog {
    id: window
    title: qsTr("Distribution Package Format")
    acceptText: qsTr("Open AppFinder")
    showCloseButton: true
    positiveAction: true
    summary: qsTr("Nitrux does not support installing distribution packages directly on the host.")

    cards: [
        RequestCard {
            heading: qsTr("Use a Container")
            description: qsTr("Install distribution packages in a container.")
            iconName: packageIcon || "application-vnd.debian.binary-package"
            subjectText: subject
        },
        DetailsCard {
            documentation: "https://nxos.org/documentation/software-management/appfinder/"
            entries: [
                { label: qsTr("Distrobox"), value: qsTr("Use a rootless container environment for workflows that need a package manager, such as software development.") }
            ]
        }
    ]
}
