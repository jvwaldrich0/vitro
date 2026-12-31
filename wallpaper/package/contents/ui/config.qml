// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Dialogs
import QtQuick.Layouts
import org.kde.kirigami as Kirigami
import lu.waldrich.wallpaper

ColumnLayout {
    id: root

    // given by Plasma's dialog, which saves every cfg_ property
    property var configDialog
    property var wallpaperConfiguration
    property string cfg_Picture
    property string cfg_PictureDefault
    property bool cfg_Slideshow
    property bool cfg_SlideshowDefault
    property string cfg_Folder
    property string cfg_FolderDefault
    property int cfg_Interval
    property int cfg_IntervalDefault
    property alias cfg_Shuffle: shuffle.checked
    property bool cfg_ShuffleDefault
    property int cfg_FillMode
    property int cfg_FillModeDefault
    property alias cfg_Fade: fade.checked
    property bool cfg_FadeDefault
    property alias cfg_PauseOnBattery: pauseOnBattery.checked
    property bool cfg_PauseOnBatteryDefault

    readonly property string domain: "plasma_wallpaper_lu.waldrich.wallpaper"

    function browse(row: int, chosen: bool): void {
        list.currentIndex = row;
        pictures.folder = collections.folder(row);
        if (chosen && cfg_Slideshow)
            cfg_Folder = pictures.folder;
    }

    // the collection in use, or the one with the picture in use
    Component.onCompleted: {
        let row = cfg_Slideshow ? collections.indexOf(cfg_Folder) : -1;
        for (let i = 0; row < 0 && i < collections.count; ++i) {
            if (cfg_Picture.startsWith(collections.folder(i) + "/"))
                row = i;
        }
        browse(Math.min(Math.max(row, 0), collections.count - 1), false);
    }

    spacing: Kirigami.Units.largeSpacing

    Collections { id: collections }
    Pictures { id: pictures }

    Kirigami.FormLayout {
        id: formLayout
        Component.onCompleted: {
            if (typeof appearanceRoot !== "undefined")
                twinFormLayouts.push(appearanceRoot.parentLayout);
        }

        QQC2.ComboBox {
            Kirigami.FormData.label: i18nd(root.domain, "Show:")
            model: [i18nd(root.domain, "One picture or video"), i18nd(root.domain, "Slideshow of a collection")]
            currentIndex: root.cfg_Slideshow ? 1 : 0
            onActivated: index => {
                root.cfg_Slideshow = index === 1;
                if (root.cfg_Slideshow)
                    root.cfg_Folder = pictures.folder;
            }
        }
        RowLayout {
            Kirigami.FormData.label: i18nd(root.domain, "Change every:")
            visible: root.cfg_Slideshow
            spacing: Kirigami.Units.largeSpacing
            QQC2.ComboBox {
                id: interval
                readonly property var times: [30, 60, 300, 600, 1800, 3600, 10800, 86400]
                // a time set from elsewhere is kept, and shown
                model: times.concat(times.includes(root.cfg_Interval) ? [] : [root.cfg_Interval]).map(seconds => ({
                    seconds, text: seconds % 3600 === 0 ? i18ndp(root.domain, "%1 hour", "%1 hours", seconds / 3600)
                        : seconds % 60 === 0 ? i18ndp(root.domain, "%1 minute", "%1 minutes", seconds / 60)
                        : i18ndp(root.domain, "%1 second", "%1 seconds", seconds)
                }))
                textRole: "text"
                valueRole: "seconds"
                currentIndex: model.findIndex(time => time.seconds === root.cfg_Interval)
                onActivated: root.cfg_Interval = currentValue
            }
            QQC2.CheckBox {
                id: shuffle
                text: i18nd(root.domain, "Shuffle")
            }
        }
        QQC2.ComboBox {
            Kirigami.FormData.label: i18nd(root.domain, "Positioning:")
            model: [i18nd(root.domain, "Fill the screen"), i18nd(root.domain, "Fit the whole picture"), i18nd(root.domain, "Centre at its own size")]
            currentIndex: root.cfg_FillMode
            onActivated: index => root.cfg_FillMode = index
        }
        QQC2.CheckBox {
            id: fade
            text: i18nd(root.domain, "Fade between pictures")
        }
        QQC2.CheckBox {
            id: pauseOnBattery
            visible: pictures.videos || !root.cfg_Slideshow && Renderer.isVideo(root.cfg_Picture)
            text: i18nd(root.domain, "Pause videos on battery")
        }
    }

    Kirigami.Separator { Layout.fillWidth: true }

    RowLayout {
        Layout.fillWidth: true
        Layout.fillHeight: true
        Layout.preferredHeight: Kirigami.Units.gridUnit * 14 // not that of all the pictures
        spacing: 0

        ColumnLayout {
            Layout.fillWidth: false
            Layout.preferredWidth: Kirigami.Units.gridUnit * 11
            Layout.fillHeight: true
            spacing: 0

            QQC2.ScrollView {
                Layout.fillWidth: true
                Layout.fillHeight: true
                ListView {
                    id: list
                    clip: true
                    model: collections
                    keyNavigationEnabled: false
                    Keys.onUpPressed: if (currentIndex > 0) root.browse(currentIndex - 1, true)
                    Keys.onDownPressed: if (currentIndex < count - 1) root.browse(currentIndex + 1, true)
                    delegate: QQC2.ItemDelegate {
                        required property int index
                        required property string name
                        required property string folder
                        width: ListView.view.width
                        text: name
                        icon.name: "folder-pictures"
                        highlighted: ListView.isCurrentItem
                        onClicked: root.browse(index, true)
                        QQC2.ToolTip.text: folder
                        QQC2.ToolTip.visible: hovered
                        QQC2.ToolTip.delay: Kirigami.Units.toolTipDelay
                    }
                }
            }
            RowLayout {
                Layout.margins: Kirigami.Units.smallSpacing
                spacing: Kirigami.Units.smallSpacing
                QQC2.Button {
                    Layout.fillWidth: true
                    text: i18nd(root.domain, "Add Folder…")
                    icon.name: "folder-new"
                    onClicked: folderDialog.open()
                }
                QQC2.ToolButton {
                    enabled: list.currentIndex >= 0
                    display: QQC2.AbstractButton.IconOnly
                    text: i18nd(root.domain, "Rename collection")
                    icon.name: "edit-rename"
                    onClicked: renameDialog.open()
                    QQC2.ToolTip.text: text
                    QQC2.ToolTip.visible: hovered
                }
                QQC2.ToolButton {
                    enabled: list.currentIndex >= 0
                    display: QQC2.AbstractButton.IconOnly
                    text: i18nd(root.domain, "Remove from this list (the folder stays)")
                    icon.name: "list-remove"
                    onClicked: {
                        const row = list.currentIndex;
                        collections.remove(row);
                        root.browse(Math.min(row, collections.count - 1), false);
                    }
                    QQC2.ToolTip.text: text
                    QQC2.ToolTip.visible: hovered
                }
            }
        }

        Kirigami.Separator { Layout.fillHeight: true }

        ColumnLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 0

            QQC2.ScrollView {
                id: scroll
                Layout.fillWidth: true
                Layout.fillHeight: true

                GridView {
                    id: grid
                    // the same with and without the scroll bar, or each size could ask for the other one
                    readonly property real room: scroll.width - scroll.QQC2.ScrollBar.vertical.implicitWidth
                    readonly property int columns: Math.max(1, Math.floor(room / (Kirigami.Units.gridUnit * 10)))
                    clip: true
                    focus: true
                    activeFocusOnTab: true
                    cellWidth: Math.max(1, Math.floor(room / columns))
                    cellHeight: Math.round(cellWidth * 0.625)
                    reuseItems: true
                    cacheBuffer: cellHeight // the rows just outside the view; the rest is not loaded
                    model: pictures
                    currentIndex: -1
                    Keys.onReturnPressed: if (currentItem) currentItem.choose()
                    Keys.onSpacePressed: if (currentItem) currentItem.choose()
                    delegate: Tile {
                        width: grid.cellWidth
                        height: grid.cellHeight
                        selectable: !root.cfg_Slideshow
                        selected: selectable && path === root.cfg_Picture
                        onChosen: {
                            grid.currentIndex = index;
                            grid.forceActiveFocus();
                            root.cfg_Picture = path;
                        }
                    }

                    Kirigami.PlaceholderMessage {
                        anchors.centerIn: parent
                        width: parent.width - Kirigami.Units.gridUnit * 2
                        visible: !grid.count && !pictures.loading
                        icon.name: "folder-pictures"
                        text: collections.count ? i18nd(root.domain, "No pictures here") : i18nd(root.domain, "No collections yet")
                        explanation: collections.count ? pictures.folder : i18nd(root.domain, "Add a folder and its pictures show up here. Nothing is copied or moved.")
                    }
                    QQC2.BusyIndicator {
                        anchors.centerIn: parent
                        running: pictures.loading
                    }
                }
            }
            QQC2.Label {
                Layout.margins: Kirigami.Units.smallSpacing
                Layout.leftMargin: Kirigami.Units.largeSpacing
                visible: grid.count > 0
                text: i18ndp(root.domain, "%1 file", "%1 files", grid.count)
                opacity: 0.7
            }
        }
    }

    FolderDialog {
        id: folderDialog
        title: i18nd(root.domain, "Add a Folder of Pictures")
        onAccepted: root.browse(collections.add(selectedFolder), true)
    }

    Kirigami.PromptDialog {
        id: renameDialog
        title: i18nd(root.domain, "Rename Collection")
        standardButtons: Kirigami.Dialog.Ok | Kirigami.Dialog.Cancel
        onOpened: {
            nameField.text = collections.name(list.currentIndex);
            nameField.selectAll();
            nameField.forceActiveFocus();
        }
        onAccepted: {
            collections.rename(list.currentIndex, nameField.text);
            list.currentIndex = collections.indexOf(pictures.folder);
        }
        QQC2.TextField {
            id: nameField
            onAccepted: renameDialog.accept()
        }
    }
}
