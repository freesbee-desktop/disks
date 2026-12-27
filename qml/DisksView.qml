pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Layouts
import Freesbee.UI
import Freesbee.Disks

Item {
    id: root

    required property DisksController controller

    signal closeWindowRequested()

    property string activeSection: controller.initialPage

    readonly property var menus: [
        {
            label: qsTr("File"),
            items: [
                {
                    label: qsTr("Refresh"),
                    shortcut: "Ctrl+R",
                    action: function () { root.controller.refresh() }
                },
                { separator: true },
                {
                    label: qsTr("Quit"),
                    shortcut: "Ctrl+Q",
                    action: function () { root.closeWindowRequested() }
                }
            ]
        },
        {
            label: qsTr("View"),
            items: [
                {
                    label: qsTr("Disks"),
                    shortcut: "Ctrl+1",
                    action: function () { root.activeSection = "disks" }
                },
                {
                    label: qsTr("Pools"),
                    shortcut: "Ctrl+2",
                    action: function () { root.activeSection = "pools" }
                },
                {
                    label: qsTr("Datasets & Snapshots"),
                    shortcut: "Ctrl+3",
                    action: function () { root.activeSection = "datasets" }
                },
                {
                    label: qsTr("Boot Environments"),
                    shortcut: "Ctrl+4",
                    action: function () { root.activeSection = "be" }
                },
                { separator: true },
                {
                    label: Theme.dark ? qsTr("Light Mode") : qsTr("Dark Mode"),
                    action: function () { FreesbeeTheme.setDark(!Theme.dark) }
                }
            ]
        },
        {
            label: qsTr("Help"),
            items: [
                {
                    label: qsTr("About Disks"),
                    action: function () { aboutDialog.open() }
                }
            ]
        }
    ]

    Shortcut { sequence: "Ctrl+1"; onActivated: root.activeSection = "disks" }
    Shortcut { sequence: "Ctrl+2"; onActivated: root.activeSection = "pools" }
    Shortcut { sequence: "Ctrl+3"; onActivated: root.activeSection = "datasets" }
    Shortcut { sequence: "Ctrl+4"; onActivated: root.activeSection = "be" }
    Shortcut { sequence: "Ctrl+R"; onActivated: root.controller.refresh() }
    Shortcut { sequence: "F5"; onActivated: root.controller.refresh() }
    Shortcut { sequence: "Ctrl+Q"; onActivated: root.closeWindowRequested() }

    RowLayout {
        anchors.fill: parent
        spacing: 0

        // ── Left Sidebar ──────────────────────────────────────────────────────
        Rectangle {
            Layout.preferredWidth: 228
            Layout.fillHeight: true
            color: Theme.panel

            Rectangle {
                anchors.top: parent.top
                anchors.bottom: parent.bottom
                anchors.right: parent.right
                width: 1
                color: Theme.border
            }

            ColumnLayout {
                anchors.fill: parent
                anchors.leftMargin: 12
                anchors.rightMargin: 13
                anchors.topMargin: 14
                anchors.bottomMargin: 14
                spacing: 4

                Repeater {
                    model: [
                        { key: "disks",    label: qsTr("Disks"),                icon: Icons.hardDrive,  count: root.controller.disks.length },
                        { key: "pools",    label: qsTr("Pools"),                icon: Icons.stack,      count: root.controller.pools.length },
                        { key: "datasets", label: qsTr("Datasets & Snapshots"), icon: Icons.database,   count: root.controller.datasets.length },
                        { key: "be",       label: qsTr("Boot Environments"),    icon: Icons.clockCounterClockwise, count: root.controller.bootEnvironments.length }
                    ]

                    delegate: Rectangle {
                        id: navItem
                        required property var modelData
                        readonly property bool active: root.activeSection === modelData.key

                        Layout.fillWidth: true
                        Layout.preferredHeight: 38
                        radius: Theme.radiusMd
                        color: active ? Theme.surfaceVariant
                             : navHover.hovered ? Theme.hover : "transparent"

                        Behavior on color { ColorAnimation { duration: Theme.durationFast } }

                        Rectangle {
                            visible: navItem.active
                            anchors.left: parent.left
                            anchors.verticalCenter: parent.verticalCenter
                            width: 3
                            height: 20
                            radius: 2
                            color: Theme.primary
                        }

                        RowLayout {
                            anchors.fill: parent
                            anchors.leftMargin: 12
                            anchors.rightMargin: 10
                            spacing: 9

                            Icon {
                                name: String(navItem.modelData.icon)
                                size: 15
                                color: navItem.active ? Theme.primary : Theme.textSecondary
                            }

                            Text {
                                Layout.fillWidth: true
                                text: String(navItem.modelData.label)
                                elide: Text.ElideRight
                                font.family: Theme.fontFamily
                                font.pixelSize: Theme.textSm
                                font.weight: navItem.active ? Font.DemiBold : Font.Medium
                                color: navItem.active ? Theme.primary : Theme.textSecondary
                            }

                            Text {
                                text: String(navItem.modelData.count)
                                textFormat: Text.PlainText
                                font.family: Theme.fontFamilyMono
                                font.pixelSize: 11
                                color: Theme.textDisabled
                            }
                        }

                        HoverHandler {
                            id: navHover
                            cursorShape: Qt.PointingHandCursor
                        }

                        MouseArea {
                            anchors.fill: parent
                            cursorShape: Qt.PointingHandCursor
                            onClicked: root.activeSection = String(navItem.modelData.key)
                        }
                    }
                }

                Item { Layout.fillHeight: true }

                Divider { Layout.fillWidth: true }

                // Footer metadata
                ColumnLayout {
                    Layout.fillWidth: true
                    Layout.topMargin: 8
                    Layout.leftMargin: 4
                    Layout.rightMargin: 4
                    spacing: 4

                    Text {
                        Layout.fillWidth: true
                        text: root.controller.osRelease
                        textFormat: Text.PlainText
                        elide: Text.ElideRight
                        font.family: Theme.fontFamily
                        font.pixelSize: Theme.textXs
                        font.weight: Font.DemiBold
                        color: Theme.textPrimary
                    }

                    Text {
                        Layout.fillWidth: true
                        text: root.controller.zfsSummary
                        textFormat: Text.PlainText
                        elide: Text.ElideRight
                        font.family: Theme.fontFamily
                        font.pixelSize: 11
                        color: Theme.textSecondary
                    }

                    RowLayout {
                        visible: root.controller.hasZfs
                        Layout.fillWidth: true
                        Layout.topMargin: 4
                        spacing: 6

                        Rectangle {
                            Layout.preferredWidth: 7
                            Layout.preferredHeight: 7
                            radius: 4
                            color: root.controller.allPoolsOnline ? Theme.success : Theme.warning
                        }

                        Text {
                            Layout.fillWidth: true
                            text: root.controller.allPoolsOnline
                                ? qsTr("All pools ONLINE")
                                : qsTr("Attention needed")
                            elide: Text.ElideRight
                            font.family: Theme.fontFamily
                            font.pixelSize: 11
                            font.weight: Font.Medium
                            color: root.controller.allPoolsOnline ? Theme.success : Theme.warning
                        }
                    }
                }
            }
        }

        // ── Main Content Area ─────────────────────────────────────────────────
        Rectangle {
            Layout.fillWidth: true
            Layout.fillHeight: true
            color: Theme.background

            ColumnLayout {
                anchors.fill: parent
                spacing: 0

                // Optional feedback banner (e.g. Browse Snapshot in demo)
                Rectangle {
                    visible: root.controller.statusMessage !== ""
                    Layout.fillWidth: true
                    Layout.preferredHeight: 36
                    color: Theme.surfaceVariant

                    Rectangle {
                        anchors.left: parent.left
                        anchors.right: parent.right
                        anchors.bottom: parent.bottom
                        height: 1
                        color: Theme.border
                    }

                    RowLayout {
                        anchors.fill: parent
                        anchors.leftMargin: 16
                        anchors.rightMargin: 8
                        spacing: 8

                        Icon {
                            name: Icons.info
                            size: 15
                            color: Theme.primary
                        }

                        Text {
                            Layout.fillWidth: true
                            text: root.controller.statusMessage
                            textFormat: Text.PlainText
                            elide: Text.ElideRight
                            font.family: Theme.fontFamily
                            font.pixelSize: Theme.textXs
                            color: Theme.textPrimary
                        }

                        Button {
                            iconName: Icons.x
                            iconOnly: true
                            variant: Button.Variant.Ghost
                            size: Button.Size.Sm
                            onClicked: root.controller.clearStatusMessage()
                        }
                    }
                }

                StackLayout {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    currentIndex: root.activeSection === "pools" ? 1
                                : root.activeSection === "datasets" ? 2
                                : root.activeSection === "be" ? 3
                                : 0

                    PhysicalDisksPage { controller: root.controller }
                    PoolsPage { controller: root.controller }
                    DatasetsPage { controller: root.controller }
                    BootEnvsPage { controller: root.controller }
                }
            }
        }
    }

    // Until the first reading arrives, rather than empty pages that would
    // claim there are no pools or boot environments.
    Rectangle {
        x: 228
        width: parent.width - x
        height: parent.height
        visible: !root.controller.loaded
        color: Theme.background

        Text {
            anchors.centerIn: parent
            text: qsTr("Reading disks…")
            textFormat: Text.PlainText
            font.family: Theme.fontFamily
            font.pixelSize: Theme.textSm
            color: Theme.textSecondary
        }
    }

    AboutDialog {
        id: aboutDialog
        appVersion: root.controller.appVersion
        onOpenUrlRequested: function (url) { root.controller.openExternalUrl(url) }
    }
}
