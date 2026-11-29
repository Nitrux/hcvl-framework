import QtQuick
import ".."

PolicyDialog {
    id: window
    title: qsTr("Command Blocked")
    summary: qsTr("The command was not executed.")

    cards: [
        RequestCard {
            heading: qsTr("Host Package Management")
            description: qsTr("Nitrux uses rootless software management. Use AppBoxes, Flatpak, or Distrobox to install software.")
            iconName: "utilities-terminal"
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
