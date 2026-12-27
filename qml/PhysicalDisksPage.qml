pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Layouts
import Freesbee.UI
import Freesbee.Disks

Flickable {
    id: root

    required property DisksController controller

    readonly property color cyanColor: Theme.dark ? "#38BDF8" : "#0284C7"
    readonly property color indigoColor: Theme.dark ? "#818CF8" : "#6366F1"
    readonly property color amberColor: Theme.dark ? "#F5C400" : "#D97706"
    readonly property color greenPillBg: Theme.dark ? Qt.rgba(52 / 255, 211 / 255, 153 / 255, 0.16) : Theme.successSubtle
    readonly property color greenPillFg: Theme.dark ? "#6EE7B7" : "#047857"
    readonly property color cyanPillBg: Theme.dark ? Qt.rgba(56 / 255, 189 / 255, 248 / 255, 0.16) : Theme.infoSubtle
    readonly property color cyanPillFg: Theme.dark ? "#7DD3FC" : "#0369A1"

    function colorForPartitionType(ptype: string): color {
        const t = ptype.toLowerCase()
        if (t.indexOf("zfs") >= 0) return cyanColor
        if (t === "efi" || t.indexOf("boot") >= 0) return indigoColor
        if (t.indexOf("swap") >= 0) return amberColor
        return Theme.textSecondary
    }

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

        // Header
        RowLayout {
            Layout.fillWidth: true
            spacing: 10

            Text {
                text: qsTr("Disks")
                font.family: Theme.fontFamily
                font.pixelSize: 18
                font.weight: Font.DemiBold
                color: Theme.textPrimary
            }

            Badge {
                visible: root.controller.demoMode
                pill: true
                text: qsTr("Demo")
                colorScheme: Badge.Color.Primary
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

        // Physical drive selector grid
        GridLayout {
            Layout.fillWidth: true
            columns: 2
            columnSpacing: 14
            rowSpacing: 12

            Repeater {
                model: root.controller.disks

                delegate: Rectangle {
                    id: diskCard
                    required property var modelData
                    required property int index
                    readonly property bool selected: index === root.controller.selectedDiskIndex

                    Layout.fillWidth: true
                    Layout.preferredHeight: 96
                    radius: Theme.radiusLg
                    color: selected ? Theme.primarySubtle : Theme.surface
                    border.color: selected ? Theme.primary : Theme.border
                    border.width: selected ? 2 : 1

                    ColumnLayout {
                        anchors.fill: parent
                        anchors.margins: 14
                        spacing: 6

                        RowLayout {
                            Layout.fillWidth: true
                            spacing: 8

                            Text {
                                text: String(diskCard.modelData.name)
                                textFormat: Text.PlainText
                                font.family: Theme.fontFamilyMono
                                font.pixelSize: 14
                                font.weight: Font.Bold
                                color: diskCard.selected ? Theme.primary : Theme.textPrimary
                            }

                            Rectangle {
                                Layout.preferredWidth: busLbl.implicitWidth + 12
                                Layout.preferredHeight: 20
                                radius: 5
                                color: Boolean(diskCard.modelData.removable) ? Theme.primarySubtle : root.cyanPillBg

                                Text {
                                    id: busLbl
                                    anchors.centerIn: parent
                                    text: String(diskCard.modelData.bus)
                                    textFormat: Text.PlainText
                                    font.family: Theme.fontFamilyMono
                                    font.pixelSize: 10
                                    font.weight: Font.DemiBold
                                    color: Boolean(diskCard.modelData.removable) ? Theme.primary : root.cyanPillFg
                                }
                            }

                            Item { Layout.fillWidth: true }

                            Rectangle {
                                visible: String(diskCard.modelData.smartBadge) !== ""
                                Layout.preferredWidth: smartLbl.implicitWidth + 12
                                Layout.preferredHeight: 20
                                radius: 5
                                color: Boolean(diskCard.modelData.smartHealthy) ? root.greenPillBg : Theme.errorSubtle

                                Text {
                                    id: smartLbl
                                    anchors.centerIn: parent
                                    text: String(diskCard.modelData.smartBadge)
                                    textFormat: Text.PlainText
                                    font.family: Theme.fontFamily
                                    font.pixelSize: 10
                                    font.weight: Font.DemiBold
                                    color: Boolean(diskCard.modelData.smartHealthy) ? root.greenPillFg : Theme.error
                                }
                            }
                        }

                        Text {
                            Layout.fillWidth: true
                            text: String(diskCard.modelData.model)
                            textFormat: Text.PlainText
                            elide: Text.ElideRight
                            font.family: Theme.fontFamily
                            font.pixelSize: Theme.textSm
                            font.weight: Font.DemiBold
                            color: Theme.textPrimary
                        }

                        Text {
                            Layout.fillWidth: true
                            text: {
                                const note = String(diskCard.modelData.summaryNote)
                                const base = String(diskCard.modelData.sizeText) + "  ·  " + String(diskCard.modelData.scheme)
                                return note !== "" ? (base + "  ·  " + note) : base
                            }
                            textFormat: Text.PlainText
                            elide: Text.ElideRight
                            font.family: Theme.fontFamily
                            font.pixelSize: 11
                            color: Theme.textSecondary
                        }
                    }

                    MouseArea {
                        anchors.fill: parent
                        cursorShape: Qt.PointingHandCursor
                        onClicked: root.controller.selectedDiskIndex = diskCard.index
                    }
                }
            }
        }

        // Selected Disk Details Card
        Rectangle {
            id: diskDetailCard
            visible: root.controller.selectedDiskIndex >= 0
            Layout.fillWidth: true
            Layout.preferredHeight: detailCol.implicitHeight + 32
            radius: Theme.radiusLg
            color: Theme.surface
            border.color: Theme.border
            border.width: 1

            readonly property var disk: root.controller.selectedDisk
            readonly property var parts: disk.partitions ? disk.partitions : []

            ColumnLayout {
                id: detailCol
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.top: parent.top
                anchors.margins: 18
                spacing: 14

                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 4

                    Text {
                        Layout.fillWidth: true
                        text: String(diskDetailCard.disk.name ?? "") + " — " + String(diskDetailCard.disk.model ?? "")
                        textFormat: Text.PlainText
                        elide: Text.ElideRight
                        font.family: Theme.fontFamily
                        font.pixelSize: 15
                        font.weight: Font.DemiBold
                        color: Theme.textPrimary
                    }

                    Text {
                        Layout.fillWidth: true
                        text: qsTr("Serial %1  ·  %2 sectors  ·  %3 scheme  ·  %4")
                            .arg(String(diskDetailCard.disk.serial ?? "—"))
                            .arg(String(diskDetailCard.disk.sectorText ?? "512 B"))
                            .arg(String(diskDetailCard.disk.scheme ?? "GPT"))
                            .arg(String(diskDetailCard.disk.sizeText ?? ""))
                        textFormat: Text.PlainText
                        elide: Text.ElideRight
                        font.family: Theme.fontFamilyMono
                        font.pixelSize: 11
                        color: Theme.textDisabled
                    }
                }

                // Proportional Partition Bar
                Rectangle {
                    id: partTrack
                    visible: diskDetailCard.parts.length > 0
                    Layout.fillWidth: true
                    Layout.preferredHeight: 26
                    radius: 6
                    color: Theme.surfaceVariant

                    RowLayout {
                        anchors.fill: parent
                        anchors.margins: 2
                        spacing: 2

                        Repeater {
                            model: diskDetailCard.parts

                            delegate: Rectangle {
                                id: seg
                                required property var modelData
                                readonly property real frac: Math.max(0.06, Number(modelData.fraction))

                                Layout.fillHeight: true
                                Layout.fillWidth: true
                                Layout.preferredWidth: Math.max(36, Math.round(frac * 1000))
                                radius: 4
                                color: root.colorForPartitionType(String(modelData.type))

                                Text {
                                    anchors.centerIn: parent
                                    width: parent.width - 12
                                    horizontalAlignment: Text.AlignHCenter
                                    elide: Text.ElideRight
                                    visible: parent.width >= 110
                                    text: String(seg.modelData.device) + " · " + String(seg.modelData.sizeText)
                                    textFormat: Text.PlainText
                                    font.family: Theme.fontFamilyMono
                                    font.pixelSize: 10
                                    font.weight: Font.DemiBold
                                    color: Theme.dark ? "#0E1A27" : "#FFFFFF"
                                }
                            }
                        }
                    }
                }

                // Partition table header
                ColumnLayout {
                    visible: diskDetailCard.parts.length > 0
                    Layout.fillWidth: true
                    spacing: 0

                    RowLayout {
                        Layout.fillWidth: true
                        Layout.bottomMargin: 6
                        spacing: 12

                        Text {
                            Layout.minimumWidth: 120
                            Layout.preferredWidth: 120
                            Layout.maximumWidth: 120
                            text: qsTr("Partition")
                            font.family: Theme.fontFamily
                            font.pixelSize: 11
                            font.weight: Font.DemiBold
                            color: Theme.textDisabled
                        }
                        Text {
                            Layout.minimumWidth: 148
                            Layout.preferredWidth: 148
                            Layout.maximumWidth: 148
                            text: qsTr("Type")
                            font.family: Theme.fontFamily
                            font.pixelSize: 11
                            font.weight: Font.DemiBold
                            color: Theme.textDisabled
                        }
                        Text {
                            Layout.fillWidth: true
                            text: qsTr("Usage / Mount")
                            font.family: Theme.fontFamily
                            font.pixelSize: 11
                            font.weight: Font.DemiBold
                            color: Theme.textDisabled
                        }
                        Text {
                            Layout.minimumWidth: 90
                            Layout.preferredWidth: 90
                            Layout.maximumWidth: 90
                            horizontalAlignment: Text.AlignRight
                            text: qsTr("Size")
                            font.family: Theme.fontFamily
                            font.pixelSize: 11
                            font.weight: Font.DemiBold
                            color: Theme.textDisabled
                        }
                    }

                    Divider { Layout.fillWidth: true }

                    Repeater {
                        model: diskDetailCard.parts

                        delegate: ColumnLayout {
                            id: pRow
                            required property var modelData
                            Layout.fillWidth: true
                            spacing: 0

                            RowLayout {
                                Layout.fillWidth: true
                                Layout.preferredHeight: 38
                                spacing: 12

                                RowLayout {
                                    Layout.minimumWidth: 120
                                    Layout.preferredWidth: 120
                                    Layout.maximumWidth: 120
                                    spacing: 8

                                    Rectangle {
                                        Layout.preferredWidth: 8
                                        Layout.preferredHeight: 8
                                        radius: 4
                                        color: root.colorForPartitionType(String(pRow.modelData.type))
                                    }

                                    Text {
                                        Layout.fillWidth: true
                                        text: String(pRow.modelData.device)
                                        textFormat: Text.PlainText
                                        elide: Text.ElideRight
                                        font.family: Theme.fontFamilyMono
                                        font.pixelSize: 12
                                        font.weight: Font.DemiBold
                                        color: Theme.textPrimary
                                    }
                                }

                                Text {
                                    Layout.minimumWidth: 148
                                    Layout.preferredWidth: 148
                                    Layout.maximumWidth: 148
                                    text: String(pRow.modelData.type)
                                    textFormat: Text.PlainText
                                    elide: Text.ElideRight
                                    font.family: Theme.fontFamilyMono
                                    font.pixelSize: 12
                                    color: Theme.textSecondary
                                }

                                Text {
                                    Layout.fillWidth: true
                                    text: String(pRow.modelData.role)
                                    textFormat: Text.PlainText
                                    elide: Text.ElideRight
                                    font.family: Theme.fontFamily
                                    font.pixelSize: 12
                                    color: Theme.textPrimary
                                }

                                Text {
                                    Layout.minimumWidth: 90
                                    Layout.preferredWidth: 90
                                    Layout.maximumWidth: 90
                                    horizontalAlignment: Text.AlignRight
                                    text: String(pRow.modelData.sizeText)
                                    textFormat: Text.PlainText
                                    font.family: Theme.fontFamilyMono
                                    font.pixelSize: 12
                                    color: Theme.textPrimary
                                }
                            }

                            Divider { Layout.fillWidth: true }
                        }
                    }
                }

                // SMART Health Strip
                Rectangle {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 40
                    radius: Theme.radiusMd
                    color: Theme.panel
                    border.color: Theme.border
                    border.width: 1

                    RowLayout {
                        anchors.fill: parent
                        anchors.leftMargin: 12
                        anchors.rightMargin: 12
                        spacing: 8

                        Rectangle {
                            Layout.preferredWidth: 8
                            Layout.preferredHeight: 8
                            radius: 4
                            color: Boolean(diskDetailCard.disk.smartAvailable)
                                ? (Boolean(diskDetailCard.disk.smartHealthy) ? Theme.success : Theme.error)
                                : Theme.textDisabled
                        }

                        Text {
                            Layout.fillWidth: true
                            text: String(diskDetailCard.disk.smartDetail ?? "")
                            textFormat: Text.PlainText
                            elide: Text.ElideRight
                            font.family: Theme.fontFamily
                            font.pixelSize: Theme.textXs
                            color: Theme.textSecondary
                        }
                    }
                }
            }
        }
    }
}
