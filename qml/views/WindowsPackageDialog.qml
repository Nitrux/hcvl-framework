import QtQuick
import ".."

PolicyDialog {
    title: qsTr("Windows Application")
    summary: qsTr("This file targets Windows and cannot run as a native Linux application.")

    cards: [
        RequestCard {
            heading: qsTr("Windows Compatibility")
            description: qsTr("A compatible Wine environment may run this application. Compatibility depends on the application.")
            iconName: "application-x-ms-dos-executable"
            subjectText: subject
        },
        DetailsCard {
            entries: [
                { label: qsTr("Installation"), value: qsTr("Use a separately configured Windows compatibility environment or a Linux version of the application.") }
            ]
        }
    ]
}
