import QtQuick
import QtQuick.Window
import QtQuick.Controls
import QtQuick.Layouts
import org.mauikit.controls as Maui

Maui.DialogWindow {
    id: window
    property bool busy: false
    property alias summaryLabel: header.label2
    property bool cancelling: false
    signal cancelRequested()
    signal acceptClicked()
    property bool accepted: false
    property string summary
    property bool confirmExecution: false
    property bool showCloseButton: false
    property bool positiveAction: false
    property string acceptText: qsTr("OK")
    property alias cards: cardColumn.data
    color: "transparent"
    background: null
    readonly property int dialogWidth: Math.min(Screen.desktopAvailableWidth, Maui.Style.units.gridUnit * 44)
    readonly property int dialogHeight: Math.min(Screen.desktopAvailableHeight, body.implicitHeight + page.footBar.implicitHeight)
    width: dialogWidth
    minimumWidth: dialogWidth
    maximumWidth: dialogWidth
    property int frameHeight
    height: frameHeight
    minimumHeight: frameHeight
    maximumHeight: frameHeight

    Component.onCompleted: frameHeight = dialogHeight

    // Stage layout changes until the GUI-thread phase preceding scene graph sync.
    onAfterAnimating: {
        const target = dialogHeight
        if (frameHeight !== target || contentItem.height !== target) {
            contentItem.height = target
            frameHeight = target
        }
    }

    onDialogHeightChanged: {
        if (visible && frameHeight !== dialogHeight)
            update()
    }

    Maui.WindowBlur {
        view: window
        geometry: Qt.rect(0, 0, window.width, window.height)
        windowRadius: Maui.Style.radiusV
        enabled: true
    }

    page.background: Rectangle {
        anchors.fill: parent
        color: Maui.Theme.backgroundColor
        radius: Maui.Style.radiusV
        opacity: 0.76
    }

    page.flickable: body.flickable
    page.headBar.visible: false
    page.footBar.visible: true
    page.footBar.background: null
    page.footBar.preferredHeight: Maui.Style.rowHeightAlt
    page.footBar.topPadding: Maui.Style.defaultPadding
    page.footBar.bottomPadding: Maui.Style.defaultPadding
    page.footBar.forceCenterMiddleContent: true
    page.footBar.middleContent: RowLayout {
        uniformCellSizes: true
        spacing: Maui.Style.space.small
        Button {
            Layout.fillWidth: true
            visible: confirmExecution || window.busy
            enabled: !window.cancelling
            text: qsTr("Cancel")
            onClicked: {
                if (window.busy)
                    window.cancelRequested()
                else
                    window.close()
            }
        }
        Button {
            Layout.fillWidth: true
            visible: window.showCloseButton
            text: qsTr("Close")
            onClicked: window.close()
        }
        Button {
            Layout.fillWidth: true
            visible: window.busy
            enabled: false
            text: window.acceptText
            display: Button.TextOnly
            contentItem: ActionOperationLabel {
                text: parent.text
                textFont: parent.font
                textColor: Maui.Theme.disabledTextColor
                busy: window.busy
            }
        }
        Button {
            Layout.fillWidth: true
            visible: !window.busy
            enabled: !window.busy
            text: window.acceptText
            Maui.Controls.status: confirmExecution || positiveAction ? Maui.Controls.Positive : Maui.Controls.Normal
            onClicked: {
                window.acceptClicked()
                window.accepted = true
                if (!window.busy)
                    window.close()
            }
        }
    }

    Maui.ScrollColumn {
        id: body
        anchors.fill: parent
        background: null
        clip: true
        spacing: Maui.Style.space.small

        Maui.SectionHeader {
            id: header
            Layout.fillWidth: true
            text1: window.title
            text2: window.summary
            label1.font.pointSize: Maui.Style.defaultFont.pointSize + 2
            label1.font.bold: true
            label1.horizontalAlignment: Text.AlignHCenter
            label2.font: Maui.Style.defaultFont
            label2.horizontalAlignment: Text.AlignHCenter
            label2.wrapMode: Text.WordWrap
        }

        ColumnLayout {
            id: cardColumn
            Layout.fillWidth: true
            spacing: Maui.Style.space.small
        }
    }
}
