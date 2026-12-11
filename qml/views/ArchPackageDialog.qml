import QtQuick
import ".."

PolicyDialog {
    title: qsTr("Arch Linux Package")
    summary: qsTr("This distribution package targets Arch Linux rather than the Nitrux host.")
    acceptText: qsTr("Open AppFinder")
    showCloseButton: true
    positiveAction: true

    cards: [
        RequestCard {
            heading: qsTr("Use a Compatible Container")
            description: qsTr("Install this package using the package manager in a compatible Arch Linux container.")
            iconName: "package-x-generic"
            subjectText: subject
        },
        DetailsCard {
            entries: [
                { label: qsTr("Installation"), value: qsTr("AppFinder manages Distrobox containers but does not yet install local packages into them.") }
            ]
        }
    ]
}
