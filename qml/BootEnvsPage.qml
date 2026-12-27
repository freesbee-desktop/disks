pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Layouts
import Freesbee.UI
import Freesbee.Disks

Item {
    id: root

    required property DisksController controller

    readonly property color greenPillBg: Theme.dark ? Qt.rgba(52 / 255, 211 / 255, 153 / 255, 0.16) : Theme.successSubtle
    readonly property color greenPillFg: Theme.dark ? "#6EE7B7" : "#047857"
    readonly property color amberPillBg: Theme.dark ? Qt.rgba(245 / 255, 196 / 255, 0, 0.22) : Qt.rgba(217 / 255, 119 / 255, 6 / 255, 0.14)
    readonly property color amberPillFg: Theme.dark ? "#FACC15" : "#B45309"

    ColumnLayout {
        anchors.fill: parent
        anchors.leftMargin: 20
        anchors.rightMargin: 20
        anchors.topMargin: 16
        anchors.bottomMargin: 16
        spacing: 12

        RowLayout {
            Layout.fillWidth: true
            spacing: 10

            Text {
                text: qsTr("Boot Environments")
                font.family: Theme.fontFamily
                font.pixelSize: 18
                font.weight: Font.DemiBold
                color: Theme.textPrimary
            }

            Badge {
                visible: root.controller.hasBootEnvironments
                pill: true
                text: String(root.controller.bootEnvironments.length)
                colorScheme: Badge.Color.Default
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

        // Empty / explanatory state when BE layout is unavailable
        Rectangle {
            visible: !root.controller.hasBootEnvironments
            Layout.fillWidth: true
            Layout.preferredHeight: 200
            radius: Theme.radiusLg
            color: Theme.surface
            border.color: Theme.border
            border.width: 1

            ColumnLayout {
                anchors.centerIn: parent
                width: Math.min(parent.width - 48, 460)
                spacing: 10

                Icon {
                    Layout.alignment: Qt.AlignHCenter
                    name: Icons.clockCounterClockwise
                    size: 36
                    color: Theme.textDisabled
                }

                Text {
                    Layout.fillWidth: true
                    horizontalAlignment: Text.AlignHCenter
                    text: qsTr("Boot Environments Not Available")
                    font.family: Theme.fontFamily
                    font.pixelSize: Theme.textLg
                    font.weight: Font.DemiBold
                    color: Theme.textPrimary
                }

                Text {
                    Layout.fillWidth: true
                    horizontalAlignment: Text.AlignHCenter
                    wrapMode: Text.WordWrap
                    text: root.controller.beUnavailableReason
                    textFormat: Text.PlainText
                    font.family: Theme.fontFamily
                    font.pixelSize: Theme.textSm
                    color: Theme.textSecondary
                }

                Button {
                    Layout.alignment: Qt.AlignHCenter
                    text: qsTr("FreeBSD Handbook: Boot Environments")
                    iconName: Icons.bookOpen
                    variant: Button.Variant.Ghost
                    size: Button.Size.Sm
                    onClicked: root.controller.openExternalUrl("https://docs.freebsd.org/en/books/handbook/zfs/")
                }
            }
        }

        // Info note
        Rectangle {
            visible: root.controller.hasBootEnvironments
            Layout.fillWidth: true
            Layout.preferredHeight: Math.max(40, noteText.implicitHeight + 20)
            radius: Theme.radiusMd
            color: Theme.surface
            border.color: Theme.border
            border.width: 1

            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 14
                anchors.rightMargin: 14
                spacing: 8

                Icon {
                    name: Icons.info
                    size: 15
                    color: Theme.primary
                }

                Text {
                    id: noteText
                    Layout.fillWidth: true
                    wrapMode: Text.WordWrap
                    text: qsTr("Automatic boot environments from Updates are marked apart from manual ones. Creating and switching them comes in a later version.")
                    textFormat: Text.PlainText
                    font.family: Theme.fontFamily
                    font.pixelSize: Theme.textXs
                    color: Theme.textSecondary
                }
            }
        }

        // Boot Environments Table
        Rectangle {
            visible: root.controller.hasBootEnvironments
            Layout.fillWidth: true
            Layout.fillHeight: true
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
                            Layout.preferredWidth: 200
                            text: qsTr("Name")
                            font.family: Theme.fontFamily
                            font.pixelSize: 11
                            font.weight: Font.DemiBold
                            color: Theme.textDisabled
                        }
                        Text {
                            Layout.preferredWidth: 170
                            text: qsTr("Status")
                            font.family: Theme.fontFamily
                            font.pixelSize: 11
                            font.weight: Font.DemiBold
                            color: Theme.textDisabled
                        }
                        Text {
                            Layout.preferredWidth: 80
                            text: qsTr("Origin")
                            font.family: Theme.fontFamily
                            font.pixelSize: 11
                            font.weight: Font.DemiBold
                            color: Theme.textDisabled
                        }
                        Text {
                            Layout.preferredWidth: 74
                            horizontalAlignment: Text.AlignRight
                            text: qsTr("Space")
                            font.family: Theme.fontFamily
                            font.pixelSize: 11
                            font.weight: Font.DemiBold
                            color: Theme.textDisabled
                        }
                        Text {
                            Layout.preferredWidth: 126
                            horizontalAlignment: Text.AlignRight
                            text: qsTr("Created")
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
                    id: beList
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    clip: true
                    topMargin: 4
                    bottomMargin: 4
                    model: root.controller.bootEnvironments
                    boundsBehavior: Flickable.StopAtBounds

                    delegate: Item {
                        id: beRow
                        required property var modelData
                        required property int index
                        readonly property bool selected: index === root.controller.selectedBeIndex

                        width: beList.width
                        height: 44

                        Rectangle {
                            anchors.fill: parent
                            anchors.leftMargin: 6
                            anchors.rightMargin: 6
                            anchors.topMargin: 1
                            anchors.bottomMargin: 1
                            radius: Theme.radiusSm
                            color: beRow.selected ? Theme.primarySubtle
                                 : beHover.hovered ? Theme.hover : "transparent"
                            border.color: beRow.selected ? Theme.primary : "transparent"
                            border.width: beRow.selected ? 1 : 0
                        }

                        RowLayout {
                            anchors.fill: parent
                            anchors.leftMargin: 14
                            anchors.rightMargin: 14
                            spacing: 8

                            Text {
                                Layout.fillWidth: true
                                Layout.preferredWidth: 200
                                text: String(beRow.modelData.name)
                                textFormat: Text.PlainText
                                elide: Text.ElideRight
                                font.family: Theme.fontFamilyMono
                                font.pixelSize: 12
                                font.weight: beRow.selected ? Font.DemiBold : Font.Normal
                                color: beRow.selected ? Theme.primary : Theme.textPrimary
                            }

                            RowLayout {
                                Layout.preferredWidth: 170
                                spacing: 6

                                Rectangle {
                                    visible: Boolean(beRow.modelData.activeNow)
                                    Layout.preferredWidth: runLbl.implicitWidth + 12
                                    Layout.preferredHeight: 20
                                    radius: 5
                                    color: root.greenPillBg

                                    Text {
                                        id: runLbl
                                        anchors.centerIn: parent
                                        text: qsTr("Running")
                                        font.family: Theme.fontFamily
                                        font.pixelSize: 10
                                        font.weight: Font.DemiBold
                                        color: root.greenPillFg
                                    }
                                }

                                Rectangle {
                                    visible: Boolean(beRow.modelData.activeNext)
                                    Layout.preferredWidth: nextLbl.implicitWidth + 12
                                    Layout.preferredHeight: 20
                                    radius: 5
                                    color: root.amberPillBg

                                    Text {
                                        id: nextLbl
                                        anchors.centerIn: parent
                                        text: qsTr("Boots next")
                                        font.family: Theme.fontFamily
                                        font.pixelSize: 10
                                        font.weight: Font.DemiBold
                                        color: root.amberPillFg
                                    }
                                }

                                Rectangle {
                                    visible: Boolean(beRow.modelData.activeOnce)
                                    Layout.preferredWidth: onceLbl.implicitWidth + 12
                                    Layout.preferredHeight: 20
                                    radius: 5
                                    color: Theme.warningSubtle

                                    Text {
                                        id: onceLbl
                                        anchors.centerIn: parent
                                        text: qsTr("Next once")
                                        font.family: Theme.fontFamily
                                        font.pixelSize: 10
                                        font.weight: Font.DemiBold
                                        color: Theme.warning
                                    }
                                }

                                Text {
                                    visible: !Boolean(beRow.modelData.activeNow)
                                        && !Boolean(beRow.modelData.activeNext)
                                        && !Boolean(beRow.modelData.activeOnce)
                                    text: "—"
                                    font.family: Theme.fontFamilyMono
                                    font.pixelSize: 12
                                    color: Theme.textDisabled
                                }

                                Item { Layout.fillWidth: true }
                            }

                            Text {
                                Layout.preferredWidth: 80
                                text: String(beRow.modelData.originText)
                                textFormat: Text.PlainText
                                font.family: Theme.fontFamily
                                font.pixelSize: 12
                                color: Theme.textSecondary
                            }

                            Text {
                                Layout.preferredWidth: 74
                                horizontalAlignment: Text.AlignRight
                                text: String(beRow.modelData.spaceText)
                                textFormat: Text.PlainText
                                font.family: Theme.fontFamilyMono
                                font.pixelSize: 12
                                color: Theme.textPrimary
                            }

                            Text {
                                Layout.preferredWidth: 126
                                horizontalAlignment: Text.AlignRight
                                text: String(beRow.modelData.createdText)
                                textFormat: Text.PlainText
                                font.family: Theme.fontFamilyMono
                                font.pixelSize: 11
                                color: Theme.textDisabled
                            }
                        }

                        HoverHandler {
                            id: beHover
                            cursorShape: Qt.PointingHandCursor
                        }

                        MouseArea {
                            anchors.fill: parent
                            cursorShape: Qt.PointingHandCursor
                            onClicked: root.controller.selectedBeIndex = beRow.index
                        }
                    }
                }
            }
        }

        Item {
            visible: !root.controller.hasBootEnvironments
            Layout.fillHeight: true
        }
    }
}
