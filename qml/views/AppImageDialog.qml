import QtQuick
import ".."

PolicyDialog {
    id: window
    title: qsTr("Unmanaged AppImage")
    summary: qsTr("Do you want to execute this file?")
    confirmExecution: true
    acceptText: qsTr("Execute")

    cards: [
        RequestCard {
            heading: qsTr("Run Outside an AppBox")
            description: qsTr("Running an unmanaged binary may introduce instability or unexpected behavior.")
            iconName: "application-x-executable"
            subjectText: subject
        },
        DetailsCard {
            entries: [
                { label: qsTr("Managed applications"), value: qsTr("Nitrux guarantees stability and performance only for software running inside managed AppBoxes.") },
                { label: qsTr("Recommendation"), value: qsTr("Create a custom bundle to run this application safely.") }
            ]
        }
    ]
}
