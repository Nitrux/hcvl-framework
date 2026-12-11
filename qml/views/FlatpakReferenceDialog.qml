import QtQuick
import ".."

PolicyDialog {
    title: qsTr("Flatpak Application Reference")
    summary: qsTr("This file identifies an application and its Flatpak repository.")
    acceptText: qsTr("Open AppFinder")
    showCloseButton: true
    positiveAction: true

    cards: [
        RequestCard {
            heading: qsTr("Review the Application")
            description: qsTr("AppFinder can review this reference and install the application for the current user.")
            iconName: "application-x-flatpak"
            subjectText: subject
        },
        DetailsCard {
            entries: [
                { label: qsTr("Repository"), value: qsTr("Review the source before confirming installation.") }
            ]
        }
    ]
}
