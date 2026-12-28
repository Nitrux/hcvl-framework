import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import org.mauikit.controls as Maui
import ".."

PolicyDialog {
    id: window
    readonly property bool setup: !!apkWorker
    property string installStatus
    property bool ready: false

    title: setup ? qsTr("Set up Waydroid") : qsTr("Waydroid Unavailable")
    summary: !setup ? subject : cancelling ? qsTr("Cancelling…") : installStatus || qsTr("Waydroid needs to download Android system and vendor images before you can run Android applications.")
    summaryLabel.Layout.minimumHeight: setup ? Math.ceil(summaryMetrics.height * 2) : 0
    property FontMetrics summaryMetrics: FontMetrics { font: window.summaryLabel.font }
    confirmExecution: setup && !accepted
    acceptText: busy ? qsTr("Setting up") : confirmExecution ? qsTr("Download and Install") : qsTranslate("PolicyDialog", "OK")
    onAcceptedChanged: {
        if (setup && accepted) {
            busy = true
            apkWorker.selectedImage = preferredImage ? images.variant : ""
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
            description: setup ? qsTr("This one-time download may take several minutes. Administrator authorization may be required.") : ""
            iconName: "waydroid"
        },
        PolicyCard {
            visible: !!preferredImage

            Maui.SectionItem {
                id: imageRow
                readonly property bool narrow: Maui.Handy.isMobile || width < Maui.Style.units.gridUnit * 30
                Layout.fillWidth: true
                flat: true
                enabled: !window.accepted
                label1.text: qsTr("Available Images")
                label1.elide: Text.ElideRight
                label2.text: images.variant === "GAPPS" ? qsTr("Includes Google apps and services.")
                    : qsTr("Standard Android image without Google apps or services.")
                label2.wrapMode: Text.Wrap
                template.content: ComboBox {
                    id: images
                    readonly property var variants: ["VANILLA", "GAPPS"].filter(value => value !== installedImage)
                    readonly property string variant: variants[currentIndex] || ""
                    function imageLabel(value) {
                        if (value === "GAPPS")
                            return "Google Apps (GAPPS)"
                        return value === "VANILLA" ? "Vanilla" : value
                    }
                    model: variants.map(value => imageLabel(value))
                    currentIndex: Math.max(0, variants.indexOf(preferredImage))
                    Layout.fillWidth: imageRow.narrow
                    Layout.preferredWidth: Maui.Style.units.gridUnit * 13
                    Layout.maximumWidth: imageRow.narrow ? Number.POSITIVE_INFINITY : Layout.preferredWidth
                    Component.onCompleted: {
                        const wideParent = parent
                        parent = Qt.binding(() => imageRow.narrow ? imageRow.contentItem : wideParent)
                    }
                }
            }
        }
    ]
}
