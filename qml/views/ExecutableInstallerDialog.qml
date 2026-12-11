import QtQuick
import ".."

PolicyDialog {
    title: qsTr("Executable Installer")
    summary: qsTr("The filename may identify an installer, but does not establish its contents or requirements.")

    cards: [
        RequestCard {
            heading: qsTr("Review Installer Requirements")
            description: qsTr("Check the publisher instructions and the required distribution before choosing an environment.")
            iconName: "application-x-executable"
            subjectText: subject
        },
        DetailsCard {
            entries: [
                { label: qsTr("Execution"), value: qsTr("HCVL does not execute this file. Follow the publisher instructions only in a compatible environment; the filename does not establish compatibility with Nitrux.") }
            ]
        }
    ]
}
