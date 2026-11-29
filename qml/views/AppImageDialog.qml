import QtQuick
import ".."

PolicyDialog {
    id: window
    title: qsTr("Unmanaged AppImage")
    summary: qsTr("Run this AppImage in a sandbox with a temporary home directory and no network access?")
    confirmExecution: true
    acceptText: qsTr("Run in Sandbox")

    cards: [
        RequestCard {
            heading: qsTr("AppImage Compatibility")
            description: qsTr("Nitrux has not verified whether this AppImage runs on Nitrux or integrates with the desktop.")
            iconName: "application-x-executable"
            subjectText: subject
        },
        DetailsCard {
            entries: [
                { label: qsTr("Use AppBoxes"), value: qsTr("AppBoxes are bundles built specifically for Nitrux. Nitrux verifies AppBoxes built from curated NX AppHub Apps definitions for compatibility and desktop integration.") },
                { label: qsTr("Recommendation"), value: qsTr("Check AppFinder for an AppBox if you need guaranteed compatibility.") }
            ]
        }
    ]
}
