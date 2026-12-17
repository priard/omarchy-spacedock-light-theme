import QtQuick
import Quickshell
import qs.Commons as Commons
import "../plugins/io.github.sirjul1337.lock-explorer/designs"

DesignBase {
    id: horizon

    // Lock Explorer reads this literal when indexing user clip designs.
    readonly property string clipName: "spacedock-light-horizon.mp4"
    inputItem: password.input
    shakeOnFail: true

    // Keep a light fallback under the first frame, even on a different theme.
    Rectangle {
        anchors.fill: parent
        gradient: Gradient {
            GradientStop { position: 0; color: "#a7d6e5" }
            GradientStop { position: 1; color: "#fff1d2" }
        }
    }

    UnlockClip {
        id: film
        anchors.fill: parent
        lock: horizon
        clip: Quickshell.env("HOME") + "/.config/omarchy/lock-videos/" + horizon.clipName
    }

    MouseArea {
        anchors.fill: parent
        hoverEnabled: true
        onPositionChanged: horizon.wakeRequested()
        onClicked: {
            horizon.wakeRequested()
            horizon.forcePasswordFocus()
        }
    }

    Item {
        anchors.fill: parent
        opacity: horizon.unlockPlayback ? 0 : 1
        Behavior on opacity {
            NumberAnimation { duration: 250; easing.type: Easing.OutCubic }
        }

        // Ink directly on the pale sky. The clock stays legible if the
        // design remains selected when a theme with white lock text loads.
        Column {
            anchors.horizontalCenter: parent.horizontalCenter
            y: Math.max(Math.round(horizon.height * 0.075),
                        horizon.mediaControls && horizon.lockMedia.hasMedia ? 72 : 0)
            spacing: 4
            Text {
                anchors.horizontalCenter: parent.horizontalCenter
                text: horizon.clock("HH:mm")
                color: "#061c30"
                font.family: Commons.Style.font.family
                font.pixelSize: Math.round(Math.min(horizon.height * 0.10, 5 * Commons.Style.font.baseSize))
                font.weight: Font.Light
                font.letterSpacing: 3
            }
            Text {
                anchors.horizontalCenter: parent.horizontalCenter
                text: horizon.date("dddd d MMMM").toUpperCase()
                color: "#142c41"
                font.family: Commons.Style.font.family
                font.pixelSize: Commons.Style.font.bodySmall
                font.weight: Font.Medium
                font.letterSpacing: 3
            }
        }

        PasswordField {
            id: password
            lock: horizon
            anchors.horizontalCenter: parent.horizontalCenter
            anchors.bottom: parent.bottom
            anchors.bottomMargin: Math.round(horizon.height * 0.07)
            width: Math.min(400, horizon.width - 32)
            height: 56
            radius: height / 2
            color: horizon.withAlpha(Commons.Color.lock.background, 0.94)
            placeholder: horizon.tr("Password")
            showLockGlyph: false
            shakeOnFail: false
        }

        Text {
            visible: film.failed && !horizon.snapshotMode
            anchors.horizontalCenter: parent.horizontalCenter
            anchors.bottom: password.top
            anchors.bottomMargin: 12
            text: "Cannot play " + horizon.clipName
            color: "#142c41"
            font.family: Commons.Style.font.family
            font.pixelSize: Commons.Style.font.bodySmall
        }
    }
}
