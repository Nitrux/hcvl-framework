import QtQuick
import ".."

PolicyDialog {
    id: window
    readonly property bool setup: !!apkWorker
    property string installStatus
    property bool ready: false

    title: setup ? qsTr("Set up Waydroid") : qsTr("Waydroid Unavailable")
    summary: !setup ? subject : cancelling ? qsTr("Cancelling…") : installStatus || qsTr("Waydroid needs to download Android system and vendor images before you can run Android applications.")
    confirmExecution: setup && !accepted
    acceptText: busy ? qsTr("Setting up") : confirmExecution ? qsTr("Download and Install") : qsTranslate("PolicyDialog", "OK")
    onAcceptedChanged: {
        if (setup && accepted) {
            busy = true
            apkWorker.start()
        }
    }
    onCancelRequested: {
        cancelling = true
        apkWorker.cancel()
    }
    onClosing: function(event) { if (busy) event.accepted = false }
    property Connections workerEvents: Connections {
        target: apkWorker
        function onInstallationVerified() {
            window.ready = true
        }
        function onFinished() {
            window.busy = false
            window.cancelling = false
            if (window.ready)
                window.close()
        }
    }

    cards: [
        RequestCard {
            heading: setup ? qsTr("Android for Waydroid") : qsTr("Install Nitrux on a physical computer to use Waydroid.")
            description: setup && !accepted ? qsTr("This one-time download may take several minutes. Administrator authorization may be required.") : ""
            iconName: "waydroid"
        }
    ]
}
