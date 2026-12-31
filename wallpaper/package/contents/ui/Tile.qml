// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import org.kde.kirigami as Kirigami

// A picture in the grid. Only what is in view exists, and with it its thumbnail.
Item {
    id: tile
    required property int index
    required property string path
    required property string name
    required property url thumbnail
    required property bool video
    property bool selectable
    property bool selected
    signal chosen

    function choose() {
        if (selectable && image.status !== Image.Error)
            chosen();
    }

    Accessible.role: Accessible.Button
    Accessible.name: name
    Accessible.checked: selected
    Accessible.onPressAction: choose()

    Rectangle {
        anchors { fill: parent; margins: Kirigami.Units.smallSpacing }
        radius: Kirigami.Units.cornerRadius
        color: Qt.alpha(Kirigami.Theme.textColor, 0.06)

        Kirigami.Icon {
            anchors.centerIn: parent
            width: Kirigami.Units.iconSizes.medium
            height: width
            visible: image.status === Image.Error
            source: "image-missing"
        }
        Image {
            id: image
            anchors { fill: parent; margins: tile.selected ? 4 : 0 }
            source: tile.thumbnail
            sourceSize: Qt.size(parent.width, parent.height)
            asynchronous: true
            cache: false // the thumbnail cache on the disk is enough
        }
        Kirigami.Icon {
            anchors { right: parent.right; bottom: parent.bottom; margins: Kirigami.Units.largeSpacing }
            width: Kirigami.Units.iconSizes.small
            height: width
            visible: tile.video
            source: "media-playback-start-symbolic"
            color: "white"
            isMask: true
        }
        Rectangle {
            anchors.fill: parent
            color: "transparent"
            radius: parent.radius
            border.width: tile.selected || tile.GridView.isCurrentItem && tile.GridView.view.activeFocus ? 2 : area.containsMouse && tile.selectable ? 1 : 0
            border.color: Kirigami.Theme.highlightColor
        }
    }
    MouseArea {
        id: area
        anchors.fill: parent
        hoverEnabled: true
        onClicked: tile.choose()
    }
}
