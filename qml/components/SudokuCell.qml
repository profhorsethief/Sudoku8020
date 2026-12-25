// SPDX-License-Identifier: GPL-3.0-or-later

import QtQuick 2.6

Rectangle {
    id: cellRoot

    property var cellData
    property bool selected: false
    property bool related: false
    property bool showConflict: true

    signal tapped()

    color: selected ? "#efbf65"
         : related ? "#807bb9d5"
         : "transparent"

    border.width: 0.5
    border.color: "#596970"

    Text {
        anchors.centerIn: parent

        visible: cellRoot.cellData.value !== 0

        text: cellRoot.cellData.value

        color: cellRoot.showConflict
               && cellRoot.cellData.conflict
               ? "#b71c1c"
               : cellRoot.cellData.fixed
                 ? "#203039"
                 : "#145b9b"

        font.pixelSize: parent.height * 0.65

        font.bold: cellRoot.cellData.fixed
    }

    Item {
        anchors.fill: parent
        anchors.margins: 2

        visible: cellRoot.cellData.value === 0

        Repeater {
            model: 9

            Text {
                width: parent.width / 3
                height: parent.height / 3

                x: (index % 3) * width
                y: Math.floor(index / 3) * height

                horizontalAlignment: Text.AlignHCenter
                verticalAlignment: Text.AlignVCenter

                text: index + 1

                visible: cellRoot.cellData.notes
                    .indexOf(index + 1) !== -1

                color: "#36515f"

                font.pixelSize: height * 0.85
            }
        }
    }

    MouseArea {
        anchors.fill: parent

        onClicked: cellRoot.tapped()
    }
}
