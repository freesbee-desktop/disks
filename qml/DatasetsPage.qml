pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Layouts
import Freesbee.UI
import Freesbee.Disks

Item {
    id: root

    required property DisksController controller

    readonly property color cyanPillBg: Theme.dark ? Qt.rgba(56 / 255, 189 / 255, 248 / 255, 0.16) : Theme.infoSubtle
    readonly property color cyanPillFg: Theme.dark ? "#7DD3FC" : "#0369A1"

    ColumnLayout {
        anchors.fill: parent
        anchors.leftMargin: 20
        anchors.rightMargin: 20
        anchors.topMargin: 16
        anchors.bottomMargin: 16
        spacing: 14

        RowLayout {
            Layout.fillWidth: true
            spacing: 10

            Text {
                text: qsTr("Datasets & Snapshots")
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

        // Empty state when no ZFS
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
                    name: Icons.database
                    size: 36
                    color: Theme.textDisabled
                }

                Text {
                    Layout.fillWidth: true
                    horizontalAlignment: Text.AlignHCenter
                    text: qsTr("No ZFS Datasets Available")
                    font.family: Theme.fontFamily
                    font.pixelSize: Theme.textLg
                    font.weight: Font.DemiBold
                    color: Theme.textPrimary
                }

                Text {
                    Layout.fillWidth: true
                    horizontalAlignment: Text.AlignHCenter
                    wrapMode: Text.WordWrap
                    text: qsTr("ZFS datasets and snapshots appear here when at least one ZFS pool is imported.")
                    font.family: Theme.fontFamily
                    font.pixelSize: Theme.textSm
                    color: Theme.textSecondary
                }
            }
        }

        // Upper card: Datasets list
        Rectangle {
            visible: root.controller.hasZfs
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.preferredHeight: 240
            radius: Theme.radiusLg
            color: Theme.surface
            border.color: Theme.border
            border.width: 1
            clip: true

            ColumnLayout {
                anchors.fill: parent
                spacing: 0

                Rectangle {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 34
                    color: Theme.surface

                    RowLayout {
                        anchors.fill: parent
                        anchors.leftMargin: 14
                        anchors.rightMargin: 14
                        spacing: 8

                        Text {
                            Layout.fillWidth: true
                            Layout.preferredWidth: 180
                            text: qsTr("Dataset")
                            font.family: Theme.fontFamily
                            font.pixelSize: 11
                            font.weight: Font.DemiBold
                            color: Theme.textDisabled
                        }
                        Text {
                            Layout.preferredWidth: 140
                            text: qsTr("Mountpoint")
                            font.family: Theme.fontFamily
                            font.pixelSize: 11
                            font.weight: Font.DemiBold
                            color: Theme.textDisabled
                        }
                        Text {
                            Layout.preferredWidth: 78
                            horizontalAlignment: Text.AlignRight
                            text: qsTr("Used")
                            font.family: Theme.fontFamily
                            font.pixelSize: 11
                            font.weight: Font.DemiBold
                            color: Theme.textDisabled
                        }
                        Text {
                            Layout.preferredWidth: 82
                            horizontalAlignment: Text.AlignRight
                            text: qsTr("Snapshots")
                            font.family: Theme.fontFamily
                            font.pixelSize: 11
                            font.weight: Font.DemiBold
                            color: Theme.textDisabled
                        }
                        Text {
                            Layout.preferredWidth: 82
                            horizontalAlignment: Text.AlignRight
                            text: qsTr("Available")
                            font.family: Theme.fontFamily
                            font.pixelSize: 11
                            font.weight: Font.DemiBold
                            color: Theme.textDisabled
                        }
                    }

                    Rectangle {
                        anchors.left: parent.left
                        anchors.right: parent.right
                        anchors.bottom: parent.bottom
                        height: 1
                        color: Theme.border
                    }
                }

                ListView {
                    id: dsList
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    clip: true
                    topMargin: 4
                    bottomMargin: 4
                    model: root.controller.datasets
                    boundsBehavior: Flickable.StopAtBounds

                    delegate: Item {
                        id: dsRow
                        required property var modelData
                        required property int index
                        readonly property bool selected: index === root.controller.selectedDatasetIndex

                        width: dsList.width
                        height: 38

                        Rectangle {
                            anchors.fill: parent
                            anchors.leftMargin: 6
                            anchors.rightMargin: 6
                            anchors.topMargin: 1
                            anchors.bottomMargin: 1
                            radius: Theme.radiusSm
                            color: dsRow.selected ? Theme.primarySubtle
                                 : dsHover.hovered ? Theme.hover : "transparent"
                            border.color: dsRow.selected ? Theme.primary : "transparent"
                            border.width: dsRow.selected ? 1 : 0
                        }

                        RowLayout {
                            anchors.fill: parent
                            anchors.leftMargin: 14
                            anchors.rightMargin: 14
                            spacing: 8

                            Text {
                                Layout.fillWidth: true
                                Layout.preferredWidth: 180
                                text: String(dsRow.modelData.name)
                                textFormat: Text.PlainText
                                elide: Text.ElideMiddle
                                font.family: Theme.fontFamilyMono
                                font.pixelSize: 12
                                font.weight: dsRow.selected ? Font.DemiBold : Font.Normal
                                color: dsRow.selected ? Theme.primary : Theme.textPrimary
                            }
                            Text {
                                Layout.preferredWidth: 140
                                text: String(dsRow.modelData.mountPoint)
                                textFormat: Text.PlainText
                                elide: Text.ElideMiddle
                                font.family: Theme.fontFamilyMono
                                font.pixelSize: 11
                                color: Theme.textSecondary
                            }
                            Text {
                                Layout.preferredWidth: 78
                                horizontalAlignment: Text.AlignRight
                                text: String(dsRow.modelData.usedText)
                                textFormat: Text.PlainText
                                font.family: Theme.fontFamilyMono
                                font.pixelSize: 11
                                color: Theme.textPrimary
                            }
                            Text {
                                Layout.preferredWidth: 82
                                horizontalAlignment: Text.AlignRight
                                text: String(dsRow.modelData.snapshotsText)
                                textFormat: Text.PlainText
                                font.family: Theme.fontFamilyMono
                                font.pixelSize: 11
                                color: root.cyanPillFg
                            }
                            Text {
                                Layout.preferredWidth: 82
                                horizontalAlignment: Text.AlignRight
                                text: String(dsRow.modelData.availableText)
                                textFormat: Text.PlainText
                                font.family: Theme.fontFamilyMono
                                font.pixelSize: 11
                                color: Theme.textSecondary
                            }
                        }

                        HoverHandler {
                            id: dsHover
                            cursorShape: Qt.PointingHandCursor
                        }

                        MouseArea {
                            anchors.fill: parent
                            cursorShape: Qt.PointingHandCursor
                            onClicked: root.controller.selectedDatasetIndex = dsRow.index
                        }
                    }
                }
            }
        }

        // Lower card: Snapshots of selected dataset
        Rectangle {
            id: snapCard
            visible: root.controller.hasZfs && root.controller.selectedDatasetIndex >= 0
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.preferredHeight: 220
            radius: Theme.radiusLg
            color: Theme.surface
            border.color: Theme.border
            border.width: 1
            clip: true

            readonly property var curDs: root.controller.selectedDataset
            readonly property var snaps: curDs.snapshots ? curDs.snapshots : []

            ColumnLayout {
                anchors.fill: parent
                anchors.margins: 14
                spacing: 10

                RowLayout {
                    Layout.fillWidth: true
                    spacing: 10

                    Text {
                        text: qsTr("Snapshots of %1").arg(String(snapCard.curDs.name ?? ""))
                        textFormat: Text.PlainText
                        elide: Text.ElideMiddle
                        font.family: Theme.fontFamily
                        font.pixelSize: 14
                        font.weight: Font.DemiBold
                        color: Theme.textPrimary
                    }

                    Rectangle {
                        Layout.preferredWidth: snapBadgeLbl.implicitWidth + 14
                        Layout.preferredHeight: 20
                        radius: 5
                        color: root.cyanPillBg

                        Text {
                            id: snapBadgeLbl
                            anchors.centerIn: parent
                            text: snapCard.snaps.length === 1
                                ? qsTr("1 snapshot · %1").arg(String(snapCard.curDs.snapshotsText ?? "0 B"))
                                : qsTr("%1 snapshots · %2").arg(snapCard.snaps.length).arg(String(snapCard.curDs.snapshotsText ?? "0 B"))
                            textFormat: Text.PlainText
                            font.family: Theme.fontFamily
                            font.pixelSize: 10
                            font.weight: Font.DemiBold
                            color: root.cyanPillFg
                        }
                    }

                    Item { Layout.fillWidth: true }
                }

                Text {
                    visible: snapCard.snaps.length === 0
                    Layout.fillWidth: true
                    Layout.topMargin: 20
                    horizontalAlignment: Text.AlignHCenter
                    text: qsTr("No snapshots on this dataset.")
                    font.family: Theme.fontFamily
                    font.pixelSize: Theme.textSm
                    color: Theme.textDisabled
                }

                ListView {
                    id: snapList
                    visible: snapCard.snaps.length > 0
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    clip: true
                    spacing: 8
                    model: snapCard.snaps
                    boundsBehavior: Flickable.StopAtBounds

                    delegate: Rectangle {
                        id: sRow
                        required property var modelData

                        width: snapList.width
                        height: 46
                        radius: Theme.radiusMd
                        color: Theme.panel
                        border.color: Theme.border
                        border.width: 1

                        RowLayout {
                            anchors.fill: parent
                            anchors.leftMargin: 12
                            anchors.rightMargin: 8
                            spacing: 10

                            Text {
                                Layout.fillWidth: true
                                text: String(sRow.modelData.shortName)
                                textFormat: Text.PlainText
                                elide: Text.ElideRight
                                font.family: Theme.fontFamilyMono
                                font.pixelSize: 12
                                font.weight: Font.DemiBold
                                color: Theme.textPrimary
                            }

                            Text {
                                Layout.preferredWidth: 130
                                text: String(sRow.modelData.createdText)
                                textFormat: Text.PlainText
                                font.family: Theme.fontFamilyMono
                                font.pixelSize: 11
                                color: Theme.textSecondary
                            }

                            Text {
                                Layout.preferredWidth: 74
                                horizontalAlignment: Text.AlignRight
                                text: String(sRow.modelData.usedText)
                                textFormat: Text.PlainText
                                font.family: Theme.fontFamilyMono
                                font.pixelSize: 11
                                color: Theme.textSecondary
                            }

                            Button {
                                text: qsTr("Browse in Files")
                                iconName: Icons.folderOpen
                                variant: Button.Variant.Neutral
                                size: Button.Size.Sm
                                enabled: Boolean(sRow.modelData.canBrowse)
                                onClicked: root.controller.browseSnapshot(String(sRow.modelData.browsePath))
                            }
                        }
                    }
                }
            }
        }

        Item {
            visible: !root.controller.hasZfs
            Layout.fillHeight: true
        }
    }
}
