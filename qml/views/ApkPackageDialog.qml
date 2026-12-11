import QtQuick
import ".."

PolicyDialog {
    title: qsTr("APK Package")
    summary: qsTr("Android and Alpine Linux both use the APK extension for different package formats.")

    cards: [
        RequestCard {
            heading: qsTr("Identify the Package")
            description: qsTr("Android packages need an Android environment; Alpine packages need a compatible Alpine container.")
            iconName: "package-x-generic"
            subjectText: subject
        },
        DetailsCard {
            entries: [
                { label: qsTr("Installation"), value: qsTr("Use the installation tools of the corresponding Android or Alpine environment. Split Android packages require an installer that supports those bundles.") }
            ]
        }
    ]
}
