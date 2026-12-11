import QtQuick
import ".."

PolicyDialog {
    title: qsTr("Snap Package")
    summary: qsTr("Snap packages require systemd and do not work on Nitrux, which uses OpenRC.")

    cards: [
        RequestCard {
            heading: qsTr("systemd Required")
            description: qsTr("The systemd dependency is a requirement of Snap packages. Installing the Snap runtime does not resolve this incompatibility.")
            iconName: "package-x-generic"
            subjectText: subject
        },
        DetailsCard {
            entries: [
                { label: qsTr("Alternative"), value: qsTr("Look for an AppBox or Flatpak version of the application.") }
            ]
        }
    ]
}
