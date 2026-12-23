import QtQuick
import ".."

PolicyDialog {
    title: qsTr("Waydroid Unavailable")
    summary: subject

    cards: [
        RequestCard {
            heading: qsTr("Install Nitrux on a physical computer to use Waydroid.")
            iconName: "waydroid"
        }
    ]
}
