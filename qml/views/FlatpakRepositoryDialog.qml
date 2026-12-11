import QtQuick
import ".."

PolicyDialog {
    title: qsTr("Flatpak Repository")
    summary: qsTr("This file adds a software source rather than installing an application.")
    acceptText: qsTr("Open AppFinder")
    showCloseButton: true
    positiveAction: true

    cards: [
        RequestCard {
            heading: qsTr("Review the Repository")
            description: qsTr("AppFinder can review and add this Flatpak repository for the current user.")
            iconName: "folder-remote"
            subjectText: subject
        },
        DetailsCard {
            entries: [
                { label: qsTr("Software Source"), value: qsTr("Adding a repository makes its applications available for later installation.") }
            ]
        }
    ]
}
