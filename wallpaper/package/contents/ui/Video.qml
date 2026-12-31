// SPDX-License-Identifier: GPL-3.0-or-later
import QtMultimedia
import QtQuick
import org.kde.kwindowsystem
import org.kde.taskmanager as TaskManager
import lu.waldrich.wallpaper

// A video, muted and over and over, that stops when nobody sees it. Paused, it shows a still frame and costs nothing.
// Loaded only for a video, so that the rest works without QtMultimedia.
Item {
    id: root
    required property string path
    required property int fillMode // as in Decode
    required property bool still // never plays
    required property bool pauseOnBattery
    readonly property bool playing: !still && !session.locked && !(pauseOnBattery && session.onBattery) && !covered
    property int covering: 0 // windows
    readonly property bool covered: covering > 0 && !KWindowSystem.showingDesktop
    property bool started: false
    signal ready
    signal failed

    clip: true
    onPlayingChanged: playing ? player.play() : player.pause()
    Component.onCompleted: playing ? player.play() : player.pause()

    MediaPlayer {
        id: player
        source: Renderer.file(root.path)
        videoOutput: output // and no audioOutput: muted
        loops: MediaPlayer.Infinite
        onTracksChanged: activeAudioTrack = -1 // or it is decoded for nobody
        onErrorOccurred: root.failed()
    }
    VideoOutput {
        id: output
        anchors.centerIn: parent
        width: root.fillMode === 2 ? sourceRect.width : root.width
        height: root.fillMode === 2 ? sourceRect.height : root.height
        fillMode: root.fillMode === 0 ? VideoOutput.PreserveAspectCrop : VideoOutput.PreserveAspectFit
    }
    Connections {
        target: output.videoSink
        enabled: !root.started
        function onVideoFrameChanged() {
            root.started = true;
            root.ready();
        }
    }

    Session { id: session }

    // the maximized and full-screen windows on this screen
    TaskManager.TasksModel {
        id: tasks
        groupMode: TaskManager.TasksModel.GroupDisabled
        screenGeometry: Qt.rect(root.Screen.virtualX, root.Screen.virtualY, root.Screen.width, root.Screen.height)
        filterByScreen: true
        filterByCurrentVirtualDesktop: true
        filterByActivity: true
        activity: activityInfo.currentActivity
        filterMinimized: true
    }
    TaskManager.ActivityInfo { id: activityInfo }
    Instantiator {
        model: tasks
        delegate: QtObject {
            required property var model
            readonly property bool covers: model.IsWindow && (model.IsMaximized || model.IsFullScreen) && !model.IsHidden
            onCoversChanged: root.covering += covers ? 1 : -1
            Component.onDestruction: if (covers) --root.covering
        }
    }
}
