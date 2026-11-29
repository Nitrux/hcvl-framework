import QtQuick
import ".."

PolicyDialog {
    id: window
    title: qsTr("Restricted Package Format")
    summary: qsTr("The file was not opened.")

    cards: [
        RequestCard {
            heading: qsTr("Host Installation Is Restricted")
            description: qsTr("Nitrux does not support installing distribution packages directly on the host. Using a different package format or an installer script does not change that. If an application requires a distribution package manager, install it in a Distrobox container.")
            iconName: packageIcon || "application-vnd.debian.binary-package"
            subjectText: subject
        },
        DetailsCard {
            documentation: "https://nxos.org/documentation/software-management/appfinder/"
            entries: [
                { label: qsTr("AppBoxes"), value: qsTr("GUI applications, CLI tools, utilities, and some window managers.") },
                { label: qsTr("Flatpak"), value: qsTr("Additional GUI applications.") },
                { label: qsTr("Distrobox"), value: qsTr("Tasks requiring a package manager, such as compiling software or transitioning an existing workflow.") }
            ]
        }
    ]
}
