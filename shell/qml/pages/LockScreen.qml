import QtQuick
import Ginna.Shell

import "../style"
import "../components"

// The lock screen, Windows 10 Mobile style: the time large and the date under it at the lower
// left, and the apps with notifications (icon and count) below. Swipe up to unlock: the screen
// follows the finger and goes up if flicked or lifted far enough, else drops back; a tap nudges it
// up a little to show how. The background is the photo chosen in Settings > Personalization
// (Backgrounds.lockImage), else the accent colour. With a PIN or password (SignIn) the lifted
// screen uncovers the PIN pad or password box over the photo dimmed, unless the phone was locked
// for less than SignIn.graceMinutes.
Item {
    id: lock
    property bool locked: true
    // the Music app is open (PhoneShell)
    property bool musicOpen: false
    property real lift: 0           // 0: covering the screen, 1: gone above it
    signal unlocked()
    // it is going away: as the sheet starts its last lift, or as the PIN is accepted
    signal unlocking()

    // when it was locked (ms since the epoch); 0: since the shell started, so always ask
    property real lockedAt: 0
    // the PIN pad / password box is up
    property bool asking: false
    // this swipe will ask for it: the sheet then uncovers the PIN pad's background, not Start
    property bool willAsk: false
    readonly property bool wantsKeyboard: asking && SignIn.mode === "password"
    property string wrongMessage: ""

    function lockNow() {
        liftAnimation.stop()
        nudge.stop()
        if (!locked)
            lockedAt = Date.now()
        asking = false
        wrongMessage = ""
        lift = 0
        locked = true
    }
    // as if swiped up (a tapped notification on the lock screen)
    function requestUnlock() {
        if (!locked || asking)
            return
        willAsk = needsCredential()
        if (!willAsk)
            unlocking()
        liftAnimation.to = 1
        liftAnimation.restart()
    }
    function needsCredential() {
        if (SignIn.mode === "none")
            return false
        if (lockedAt === 0 || SignIn.graceMinutes === 0)
            return true
        return Date.now() - lockedAt > SignIn.graceMinutes * 60000
    }
    function finishUnlock() {
        unlocking()
        Qt.inputMethod.hide()
        asking = false
        wrongMessage = ""
        locked = false
        unlocked()
    }
    function cancelAsking() {
        Qt.inputMethod.hide()
        asking = false
        wrongMessage = ""
        liftAnimation.to = 0
        liftAnimation.restart()
    }

    Connections {
        target: SignIn
        function onVerified(ok) {
            if (!lock.asking)
                return
            if (ok) {
                lock.finishUnlock()
                return
            }
            lock.wrongMessage = SignIn.mode === "pin" ? "That PIN isn't right. Try again."
                                                      : "That password isn't right. Try again."
            credential.clear()
            Haptics.vibrate(120)
        }
    }

    visible: locked
    clip: true

    NumberAnimation {
        id: liftAnimation
        target: lock
        property: "lift"
        duration: Theme.durationNormal
        easing.type: Theme.easing
        onFinished: {
            if (lock.lift < 1 || lock.asking)
                return
            if (lock.needsCredential()) {
                lock.asking = true
                credential.begin()
            } else {
                lock.finishUnlock()
            }
        }
    }
    SequentialAnimation {
        id: nudge
        NumberAnimation { target: lock; property: "lift"; to: 0.06; duration: 150; easing.type: Easing.OutCubic }
        NumberAnimation { target: lock; property: "lift"; to: 0; duration: 350; easing.type: Easing.OutBounce }
    }

    // under the sheet, when a PIN or password will be asked for: the PIN pad or password box,
    // uncovered as it lifts (without one the sheet uncovers Start itself)
    Rectangle {
        anchors.fill: parent
        visible: lock.asking || (lock.willAsk && lock.lift > 0)
        color: Theme.background

        Image {
            anchors.fill: parent
            source: Backgrounds.lockImage
            fillMode: Image.PreserveAspectCrop
            asynchronous: true
            visible: source != ""
            Rectangle {
                anchors.fill: parent
                color: "black"
                opacity: 0.7
            }
        }

        CredentialEntry {
            id: credential
            anchors.fill: parent
            anchors.topMargin: Theme.statusBarHeight
            // uncovered by the swipe already, so nothing behind the lock shows first
            visible: lock.asking || lock.willAsk
            mode: SignIn.mode === "password" ? "password" : "pin"
            title: mode === "pin" ? "Enter PIN" : "Enter password"
            autoLength: mode === "pin" ? SignIn.pinLength : 0
            busy: SignIn.busy
            message: SignIn.waitSeconds > 0
                     ? "Too many wrong tries. Try again in " + SignIn.waitSeconds + " seconds."
                     : lock.wrongMessage
            onSubmitted: (secret) => {
                if (SignIn.waitSeconds > 0) {
                    clear()
                    return
                }
                SignIn.verify(secret)
            }
            onCancelled: lock.cancelAsking()
        }
    }

    Item {
        id: sheet
        width: parent.width
        height: parent.height
        y: -height * lock.lift

        Rectangle {
            anchors.fill: parent
            color: Qt.darker(Theme.accent, 1.8)
            visible: background.status !== Image.Ready
        }
        Image {
            id: background
            anchors.fill: parent
            source: Backgrounds.lockImage
            fillMode: Image.PreserveAspectCrop
            asynchronous: true
        }
        // the clock stays readable on a light photo: darker towards the bottom
        Rectangle {
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.bottom: parent.bottom
            height: parent.height * 0.55
            visible: background.status === Image.Ready
            gradient: Gradient {
                GradientStop { position: 0; color: "transparent" }
                GradientStop { position: 1; color: "#99000000" }
            }
        }

        Column {
            id: clock
            x: Theme.pageMargin + 8
            anchors.bottom: status.top
            anchors.bottomMargin: 28
            Text {
                id: time
                color: Theme.foreground
                font.family: Theme.fontLight
                font.pixelSize: Theme.fontLockTime
            }
            Text {
                id: date
                x: 4
                color: Theme.foreground
                font.family: Theme.fontSemilight
                font.pixelSize: Theme.fontTitle
            }
        }

        // apps with notifications: icon and count
        Row {
            id: status
            x: Theme.pageMargin + 12
            anchors.bottom: parent.bottom
            anchors.bottomMargin: Theme.navBarHeight + 24
            spacing: 18
            Repeater {
                model: Notifications.apps
                Row {
                    required property var modelData
                    spacing: 6
                    NotificationIcon {
                        width: 24
                        height: 24
                        color: "transparent"
                        icon: modelData.icon
                        desktopEntry: modelData.desktopEntry
                        appName: modelData.appName
                    }
                    Text {
                        anchors.verticalCenter: parent.verticalCenter
                        text: modelData.count
                        color: Theme.foreground
                        font.family: Theme.fontSemibold
                        font.pixelSize: Theme.fontBody
                    }
                }
            }
        }
    }

    // what the Music app is playing, at the top; it goes up with the sheet. After the lock's
    // MouseArea, so its buttons take their taps.
    MediaControls {
        z: 1
        x: Theme.pageMargin + 8
        y: sheet.y + Theme.statusBarHeight + 20
        width: parent.width - 2 * Theme.pageMargin - 16
        height: implicitHeight
        opacity: 1 - lock.lift * 2
        visible: MusicPlayer.hasSong && (MusicPlayer.playing || lock.musicActive) && !lock.asking
    }
    // the song shows while it plays, and after a pause while the Music app is open, for at most
    // ten minutes; not for a queue left from before a restart or once the app is closed (the
    // action center still has it)
    property bool musicActive: false
    Connections {
        target: MusicPlayer
        function onPlayingChanged() {
            if (MusicPlayer.playing) {
                lock.musicActive = true
                pausedTimer.stop()
            } else {
                pausedTimer.restart()
            }
        }
    }
    onMusicOpenChanged: if (!musicOpen && !MusicPlayer.playing) musicActive = false
    Timer {
        id: pausedTimer
        interval: 10 * 60 * 1000
        onTriggered: if (!MusicPlayer.playing) lock.musicActive = false
    }

    Timer {
        interval: 1000
        running: lock.visible
        repeat: true
        triggeredOnStart: true
        onTriggered: {
            const now = new Date()
            time.text = Qt.formatTime(now, Theme.timeFormat)
            date.text = Qt.formatDate(now, "dddd, MMMM d")
        }
    }

    // on the lock item, which does not move: the finger in a fixed frame
    MouseArea {
        anchors.fill: parent
        enabled: !lock.asking
        property real startY: 0
        property real lastY: 0
        property real lastTime: 0
        property real velocity: 0
        property bool dragging: false
        onPressed: (mouse) => {
            liftAnimation.stop()
            nudge.stop()
            startY = lastY = mouse.y
            lastTime = Date.now()
            lock.willAsk = lock.needsCredential()
            velocity = 0
            dragging = false
        }
        onPositionChanged: (mouse) => {
            const now = Date.now()
            if (now > lastTime)
                velocity = (mouse.y - lastY) / (now - lastTime) * 1000
            lastY = mouse.y
            lastTime = now
            if (!dragging && startY - mouse.y > 12)
                dragging = true
            if (dragging)
                lock.lift = Math.max(0, (startY - mouse.y) / lock.height)
        }
        onReleased: {
            if (!dragging) {
                nudge.start()
                return
            }
            liftAnimation.to = velocity < -500 || lock.lift > 0.3 ? 1 : 0
            if (liftAnimation.to === 1 && !lock.willAsk)
                lock.unlocking()
            liftAnimation.restart()
        }
        onCanceled: {
            liftAnimation.to = 0
            liftAnimation.restart()
        }
    }
}
