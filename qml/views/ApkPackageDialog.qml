import QtQuick
import ".."

PolicyDialog {
    id: window
    readonly property bool androidApk: !!apkWorker
    property string installStatus
    property bool installed: false
    positiveAction: installed
    onAcceptClicked: {
        if (installed)
            apkWorker.openWaydroid()
    }
    confirmExecution: androidApk && !accepted
    onCancelRequested: {
        cancelling = true
        apkWorker.cancel()
    }
    onAcceptedChanged: {
        if (androidApk && accepted) {
            busy = true
            apkWorker.start()
        }
    }
    property Connections workerEvents: Connections {
        target: apkWorker
        function onInstallationVerified() {
            window.installed = true
        }
        function onFinished() {
            window.busy = false
            window.cancelling = false
        }
    }
    onClosing: function(event) { if (busy) event.accepted = false }
    acceptText: busy ? qsTr("Installing") : confirmExecution ? qsTr("Install in Waydroid") : installed ? qsTr("Open Waydroid") : qsTranslate("PolicyDialog", "OK")
    title: androidApk ? qsTr("Unmanaged Android APK") : qsTr("APK Package")
    summary: cancelling ? qsTr("Cancelling…") : installStatus || (androidApk ? qsTr("Install this application in Waydroid?") : qsTr("Android and Alpine Linux both use the APK extension for different package formats."))

    cards: [
        RequestCard {
            heading: androidApk ? qsTr("Android Application") : qsTr("Identify the Package")
            description: accepted && androidApk ? "" : androidApk ? qsTr("Only install APKs from sources you trust. The application stays installed in Waydroid and can access the network.") : qsTr("Android packages need an Android environment; Alpine packages need a compatible Alpine container.")
            iconName: androidApk ? "application-vnd.android.package-archive" : "package-x-generic"
            subjectText: subject
        },
        DetailsCard {
            entries: [
                { label: qsTr("Installation"), value: androidApk ? qsTr("On first use, Waydroid downloads the Android images. HCVL then starts the Waydroid session and installs the APK.") : qsTr("Use the installation tools of the corresponding Android or Alpine environment. Split Android packages require an installer that supports those bundles.") }
            ]
        }
    ]
}
