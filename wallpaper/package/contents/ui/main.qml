// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import org.kde.kirigami as Kirigami
import org.kde.plasma.core as PlasmaCore
import org.kde.plasma.plasmoid
import lu.waldrich.wallpaper

WallpaperItem {
    id: root

    readonly property bool slides: configuration.Slideshow
    readonly property bool still: Kirigami.Units.longDuration < 10 // reduced motion
    readonly property string picture: slides ? slideshow.current : configuration.Picture
    property Layer front: first
    readonly property Layer back: front === first ? second : first

    onPictureChanged: Qt.callLater(load)
    Component.onCompleted: {
        loading = slides || picture !== ""; // the splash screen waits for the picture
        load();
    }

    function load() {
        if (fade.running) {
            fade.stop();
            settled();
        }
        if (picture === front.path) {
            back.path = "";
            slideshow.shown();
        } else if (picture) {
            back.path = picture;
        }
    }

    function ready() {
        loading = false;
        slideshow.shown();
        back.z = 1;
        front.z = 0;
        front = back;
        if (configuration.Fade && back.path && !still) {
            front.opacity = 0;
            fade.start();
        } else {
            settled();
        }
    }

    function settled() {
        front.opacity = 1;
        back.path = ""; // one picture in memory
        accentColorChanged(); // Plasma takes its colors again
        Renderer.shown(front.path);
    }

    function failed() {
        loading = false;
        back.path = "";
        if (slides)
            slideshow.skip();
    }

    // a picture, or a video
    component Layer: Item {
        id: layer
        property string path

        function ready() {
            if (layer === root.back && path)
                root.ready();
        }
        function failed() {
            if (layer === root.back && path)
                root.failed();
        }

        anchors.fill: parent
        onPathChanged: {
            if (Renderer.isVideo(path)) {
                player.setSource("Video.qml", {
                    path,
                    fillMode: Qt.binding(() => root.configuration.FillMode),
                    still: Qt.binding(() => root.still),
                    pauseOnBattery: Qt.binding(() => root.configuration.PauseOnBattery)
                });
            } else {
                player.source = "";
            }
        }

        Image {
            anchors.fill: parent
            asynchronous: true
            cache: false
            retainWhileLoading: true
            source: layer.path && !Renderer.isVideo(layer.path) && root.width > 0 && root.height > 0 ? Renderer.screen(layer.path, root.configuration.FillMode) : ""
            sourceSize: Qt.size(root.width, root.height) // Image multiplies it by the scale of the window
            onStatusChanged: {
                if (status === Image.Ready)
                    layer.ready();
                else if (status === Image.Error)
                    layer.failed();
            }
        }
        Loader {
            id: player
            anchors.fill: parent
            onStatusChanged: if (status === Loader.Error) layer.failed()
            Connections {
                target: player.item
                function onReady() { layer.ready(); }
                function onFailed() { layer.failed(); }
            }
        }
    }

    Rectangle {
        anchors.fill: parent
        color: "black"
    }
    Layer { id: first }
    Layer { id: second }

    OpacityAnimator {
        id: fade
        target: root.front
        from: 0
        to: 1
        duration: Kirigami.Units.veryLongDuration * 2
        onFinished: root.settled()
    }

    Slideshow {
        id: slideshow
        pictures: Pictures {
            id: pictures
            folder: root.slides ? root.configuration.Folder : ""
            onListed: if (!pictures.loading && !count) root.loading = false
        }
        interval: root.configuration.Interval
        shuffle: root.configuration.Shuffle
        Component.onCompleted: resume(root.configuration.Slide, root.configuration.SlideSince)
        onCurrentChanged: {
            root.configuration.SlideSince = since;
            root.configuration.Slide = current;
        }
    }

    // where the slideshow is goes to the disk when Plasma stops, not with every picture
    Connections {
        target: Qt.application
        enabled: root.slides
        function onAboutToQuit() { root.configuration.writeConfig(); }
    }
    Component.onDestruction: if (slides) configuration.writeConfig()

    contextualActions: slides ? [nextAction] : []
    PlasmaCore.Action {
        id: nextAction
        text: i18nd("plasma_wallpaper_lu.waldrich.wallpaper", "Next Wallpaper")
        icon.name: "media-skip-forward"
        onTriggered: slideshow.next()
    }
}
