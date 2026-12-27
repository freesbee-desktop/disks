pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Layouts
import Freesbee.UI
import Freesbee.Disks

Flickable {
    id: root

    required property DisksController controller

    readonly property color cyanColor: Theme.dark ? "#38BDF8" : "#0284C7"
    readonly property color greenPillBg: Theme.dark ? Qt.rgba(52 / 255, 211 / 255, 153 / 255, 0.16) : Theme.successSubtle
    readonly property color greenPillFg: Theme.dark ? "#6EE7B7" : "#047857"

    clip: true
    contentWidth: width
    contentHeight: Math.max(height, pageCol.implicitHeight + 36)
    boundsBehavior: Flickable.StopAtBounds

    ColumnLayout {
        id: pageCol
        x: 20
        y: 16
        width: root.width - 40
        spacing: 14

        RowLayout {
            Layout.fillWidth: true
            spacing: 10

            Text {
                text: qsTr("Pools")
                font.family: Theme.fontFamily
                font.pixelSize: 18
                font.weight: Font.DemiBold
                color: Theme.textPrimary
            }

            Item { Layout.fillWidth: true }

            Button {
                text: qsTr("Refresh")
                iconName: Icons.arrowClockwise
                variant: Button.Variant.Neutral
                size: Button.Size.Sm
                enabled: !root.controller.loading
                onClicked: root.controller.refresh()
            }
        }

        // Empty state when ZFS is not in use
        Rectangle {
            visible: !root.controller.hasZfs
            Layout.fillWidth: true
            Layout.preferredHeight: 190
            radius: Theme.radiusLg
            color: Theme.surface
            border.color: Theme.border
            border.width: 1

            ColumnLayout {
                anchors.centerIn: parent
                width: Math.min(parent.width - 48, 440)
                spacing: 10

                Icon {
                    Layout.alignment: Qt.AlignHCenter
                    name: Icons.stack
                    size: 36
                    color: Theme.textDisabled
                }

                Text {
                    Layout.fillWidth: true
                    horizontalAlignment: Text.AlignHCenter
                    text: qsTr("No ZFS Pools Found")
                    font.family: Theme.fontFamily
                    font.pixelSize: Theme.textLg
                    font.weight: Font.DemiBold
                    color: Theme.textPrimary
                }

                Text {
                    Layout.fillWidth: true
                    horizontalAlignment: Text.AlignHCenter
                    wrapMode: Text.WordWrap
                    text: qsTr("This system does not have any imported ZFS pools. Physical disks and partitions are still available under Disks.")
                    font.family: Theme.fontFamily
                    font.pixelSize: Theme.textSm
                    color: Theme.textSecondary
                }

                Button {
                    Layout.alignment: Qt.AlignHCenter
                    text: qsTr("FreeBSD ZFS Handbook")
                    iconName: Icons.bookOpen
                    variant: Button.Variant.Ghost
                    size: Button.Size.Sm
                    onClicked: root.controller.openExternalUrl("https://docs.freebsd.org/en/books/handbook/zfs/")
                }
            }
        }

        Repeater {
            model: root.controller.pools

            delegate: Rectangle {
                id: poolCard
                required property var modelData
                readonly property var vdevs: modelData.vdevs ? modelData.vdevs : []

                Layout.fillWidth: true
                Layout.preferredHeight: poolCol.implicitHeight + 32
                radius: Theme.radiusLg
                color: Theme.surface
                border.color: Theme.border
                border.width: 1

                ColumnLayout {
                    id: poolCol
                    anchors.left: parent.left
                    anchors.right: parent.right
                    anchors.top: parent.top
                    anchors.margins: 16
                    spacing: 10

                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 10

                        Text {
                            text: String(poolCard.modelData.name)
                            textFormat: Text.PlainText
                            font.family: Theme.fontFamilyMono
                            font.pixelSize: 16
                            font.weight: Font.Bold
                            color: Theme.textPrimary
                        }

                        Rectangle {
                            Layout.preferredWidth: stateLbl.implicitWidth + 14
                            Layout.preferredHeight: 22
                            radius: 5
                            color: Boolean(poolCard.modelData.online) ? root.greenPillBg : Theme.errorSubtle

                            Text {
                                id: stateLbl
                                anchors.centerIn: parent
                                text: String(poolCard.modelData.health)
                                textFormat: Text.PlainText
                                font.family: Theme.fontFamilyMono
                                font.pixelSize: 10
                                font.weight: Font.DemiBold
                                color: Boolean(poolCard.modelData.online) ? root.greenPillFg : Theme.error
                            }
                        }

                        Item { Layout.fillWidth: true }

                        Text {
                            text: String(poolCard.modelData.usageSummary)
                            textFormat: Text.PlainText
                            font.family: Theme.fontFamilyMono
                            font.pixelSize: 12
                            font.weight: Font.DemiBold
                            color: Theme.textPrimary
                        }
                    }

                    // Capacity bar
                    Rectangle {
                        Layout.fillWidth: true
                        Layout.preferredHeight: 10
                        radius: 5
                        color: Theme.surfaceVariant

                        Rectangle {
                            anchors.left: parent.left
                            anchors.top: parent.top
                            anchors.bottom: parent.bottom
                            width: Math.max(6, parent.width * Number(poolCard.modelData.usedFraction))
                            radius: 5
                            color: Number(poolCard.modelData.usedFraction) >= 0.85 ? Theme.error
                                 : Number(poolCard.modelData.usedFraction) >= 0.70 ? Theme.primary
                                 : root.cyanColor
                        }
                    }

                    Text {
                        Layout.fillWidth: true
                        text: String(poolCard.modelData.scrubSummary)
                        textFormat: Text.PlainText
                        elide: Text.ElideRight
                        font.family: Theme.fontFamily
                        font.pixelSize: Theme.textXs
                        color: Theme.textSecondary
                    }

                    // Vdev topology table
                    ColumnLayout {
                        visible: poolCard.vdevs.length > 0
                        Layout.fillWidth: true
                        Layout.topMargin: 4
                        spacing: 0

                        RowLayout {
                            Layout.fillWidth: true
                            Layout.bottomMargin: 6
                            spacing: 8

                            Text {
                                Layout.fillWidth: true
                                text: qsTr("Device / Vdev")
                                font.family: Theme.fontFamily
                                font.pixelSize: 10
                                font.weight: Font.DemiBold
                                color: Theme.textDisabled
                            }
                            Text {
                                Layout.preferredWidth: 90
                                text: qsTr("State")
                                font.family: Theme.fontFamily
                                font.pixelSize: 10
                                font.weight: Font.DemiBold
                                color: Theme.textDisabled
                            }
                            Text {
                                Layout.preferredWidth: 58
                                horizontalAlignment: Text.AlignRight
                                text: "READ"
                                font.family: Theme.fontFamilyMono
                                font.pixelSize: 10
                                font.weight: Font.DemiBold
                                color: Theme.textDisabled
                            }
                            Text {
                                Layout.preferredWidth: 58
                                horizontalAlignment: Text.AlignRight
                                text: "WRITE"
                                font.family: Theme.fontFamilyMono
                                font.pixelSize: 10
                                font.weight: Font.DemiBold
                                color: Theme.textDisabled
                            }
                            Text {
                                Layout.preferredWidth: 58
                                horizontalAlignment: Text.AlignRight
                                text: "CKSUM"
                                font.family: Theme.fontFamilyMono
                                font.pixelSize: 10
                                font.weight: Font.DemiBold
                                color: Theme.textDisabled
                            }
                        }

                        Divider { Layout.fillWidth: true }

                        Repeater {
                            model: poolCard.vdevs

                            delegate: RowLayout {
                                id: vRow
                                required property var modelData
                                Layout.fillWidth: true
                                Layout.preferredHeight: 30
                                spacing: 8

                                Text {
                                    Layout.fillWidth: true
                                    text: String(vRow.modelData.name)
                                    textFormat: Text.PlainText
                                    elide: Text.ElideRight
                                    font.family: Theme.fontFamilyMono
                                    font.pixelSize: 12
                                    color: Theme.textPrimary
                                }
                                Text {
                                    Layout.preferredWidth: 90
                                    text: String(vRow.modelData.state)
                                    textFormat: Text.PlainText
                                    font.family: Theme.fontFamilyMono
                                    font.pixelSize: 11
                                    font.weight: Font.DemiBold
                                    color: Boolean(vRow.modelData.online) ? root.greenPillFg : Theme.error
                                }
                                Text {
                                    Layout.preferredWidth: 58
                                    horizontalAlignment: Text.AlignRight
                                    text: String(vRow.modelData.readErrors)
                                    textFormat: Text.PlainText
                                    font.family: Theme.fontFamilyMono
                                    font.pixelSize: 11
                                    color: Theme.textSecondary
                                }
                                Text {
                                    Layout.preferredWidth: 58
                                    horizontalAlignment: Text.AlignRight
                                    text: String(vRow.modelData.writeErrors)
                                    textFormat: Text.PlainText
                                    font.family: Theme.fontFamilyMono
                                    font.pixelSize: 11
                                    color: Theme.textSecondary
                                }
                                Text {
                                    Layout.preferredWidth: 58
                                    horizontalAlignment: Text.AlignRight
                                    text: String(vRow.modelData.cksumErrors)
                                    textFormat: Text.PlainText
                                    font.family: Theme.fontFamilyMono
                                    font.pixelSize: 11
                                    color: Theme.textSecondary
                                }
                            }
                        }
                    }
                }
            }
        }
    }
}
