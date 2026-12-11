import QtQuick
import ".."

PolicyDialog {
    title: qsTr("Flatpak Bundle")
    summary: qsTr("This file contains a standalone Flatpak bundle.")
    acceptText: qsTr("Open AppFinder")
    showCloseButton: true
    positiveAction: true

    cards: [
        RequestCard {
            heading: qsTr("Standalone Bundle")
            description: qsTr("AppFinder does not currently install standalone Flatpak bundles.")
            iconName: "application-x-flatpak"
            subjectText: subject
        },
        DetailsCard {
            entries: [
                { label: qsTr("Alternative"), value: qsTr("Use a Flatpak application reference or find the application in AppFinder.") }
            ]
        }
    ]
}
