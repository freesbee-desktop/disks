pragma ComponentBehavior: Bound
import QtQuick
import Freesbee.UI
import Freesbee.Disks

FreesbeeWindow {
    id: window

    required property DisksController controller

    width: 960
    height: 634
    minimumWidth: 740
    minimumHeight: 480
    visible: true
    title: qsTr("Disks")
    appName: qsTr("Disks")
    helpPage: "disks"
    menus: view.menus

    Component.onCompleted: {
        if (window.controller.startDark)
            Theme.dark = true
    }

    DisksView {
        id: view
        anchors.fill: parent
        controller: window.controller
        onCloseWindowRequested: window.close()
    }
}
