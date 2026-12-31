// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import org.kde.kirigami as Kirigami
import org.kde.plasma.core as PlasmaCore
import org.kde.plasma.plasmoid
import lu.waldrich.wallpaper

WallpaperItem {
    id: root

    readonly property bool slides: configuration.Slideshow
    readonly property string picture: slides ? slideshow.current : configuration.Picture
    readonly property string wanted: width > 0 && height > 0 && picture ? Renderer.screen(picture, configuration.FillMode) : ""
    property Image front: first
    readonly property Image back: front === first ? second : first

    onWantedChanged: Qt.callLater(load)
    Component.onCompleted: loading = slides || picture !== "" // the splash screen waits for the picture

    function load() {
        if (fade.running) {
            fade.stop();
            settled();
        }
        if (wanted === front.source.toString()) {
            back.source = "";
            slideshow.shown();
        } else {
            back.source = wanted;
        }
    }

    function ready() {
        loading = false;
        slideshow.shown();
        back.z = 1;
        front.z = 0;
        front = back;
        if (configuration.Fade && back.status === Image.Ready && fade.duration > 10) {
            front.opacity = 0;
            fade.start();
        } else {
            settled();
        }
    }

    function settled() {
        front.opacity = 1;
        back.source = ""; // one picture in memory
        accentColorChanged(); // Plasma takes its colors again
        Renderer.shown(picture);
    }

    component Layer: Image {
        id: layer
        anchors.fill: parent
        asynchronous: true
        cache: false
        retainWhileLoading: true
        sourceSize: Qt.size(root.width, root.height) // Image multiplies it by the scale of the window
        onStatusChanged: {
            if (layer !== root.back)
                return;
            if (status === Image.Ready) {
                root.ready();
            } else if (status === Image.Error) {
                root.loading = false;
                if (root.slides)
                    slideshow.skip();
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
        duration: Kirigami.Units.veryLongDuration * 2 // a few milliseconds with reduced motion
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
