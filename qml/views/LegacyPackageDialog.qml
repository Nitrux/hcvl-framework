import QtQuick
import ".."

PolicyDialog {
    id: window
    title: qsTr("Restricted package format")
    summary: qsTr("The file was not opened.")

    cards: [
        RequestCard {
            heading: qsTr("Host Installation Is Restricted")
            description: qsTr("Installing legacy package formats directly undermines system integrity. Use AppBoxes, Flatpak, or Distrobox.")
            iconName: packageIcon || "application-vnd.debian.binary-package"
            subjectText: subject
        },
        DetailsCard {
            documentation: "https://nxos.org/documentation/software-management/"
            entries: [
                { label: qsTr("AppBoxes"), value: qsTr("GUI applications, CLI tools, utilities, and some window managers.") },
                { label: qsTr("Flatpak"), value: qsTr("Additional GUI applications.") },
                { label: qsTr("Distrobox"), value: qsTr("Tasks requiring a package manager, such as compiling software or transitioning an existing workflow.") }
            ]
        }
    ]
}
