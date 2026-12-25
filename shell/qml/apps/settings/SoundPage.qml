import QtQuick
import Ginna.Shell

import "../../style"
import "../../components"

// Sound: the media + apps volume (the same as the volume keys), mute, where the sound goes, and
// a test sound.
SettingsPage {
    title: "Sound"

    Note {
        visible: !Volume.available
        text: "The sound service (PipeWire) is not running."
    }

    Text {
        topPadding: 6
        text: "Media + apps volume"
        color: Theme.subtle
        font.family: Theme.fontRegular
        font.pixelSize: Theme.fontBody
    }
    Item {
        width: parent.width
        height: slider.height
        enabled: Volume.available
        opacity: enabled ? 1 : 0.4
        WpSlider {
            id: slider
            width: parent.width - level.width - 12
            value: Volume.level / 100
            opacity: Volume.muted ? 0.5 : 1
            onMoved: (v) => Volume.level = Math.round(v * 100)
        }
        Text {
            id: level
            anchors.right: parent.right
            anchors.verticalCenter: parent.verticalCenter
            width: 34
            horizontalAlignment: Text.AlignRight
            text: Volume.level
            color: Theme.foreground
            font.family: Theme.fontSemilight
            font.pixelSize: Theme.fontTitle - 4
        }
    }
    ToggleSwitch {
        label: "Mute"
        enabled: Volume.available
        on: Volume.muted
        onToggled: (on) => Volume.muted = on
    }
    Column {
        width: parent.width
        topPadding: 6
        Text {
            text: "Playing through"
            color: Theme.foreground
            font.family: Theme.fontRegular
            font.pixelSize: Theme.fontBody
        }
        Text {
            text: Volume.output === "headphones" ? "headphones"
                : Volume.output === "earpiece" ? "earpiece"
                : Volume.output === "speaker" ? "speaker"
                : Volume.output === "bluetooth" ? (Volume.outputName || "Bluetooth audio") : "—"
            color: Theme.accent
            font.family: Theme.fontRegular
            font.pixelSize: Theme.fontCaption + 1
        }
    }
    Item { width: 1; height: 8 }
    WpButton {
        text: "play a test sound"
        // one at a time: the chime is under a second long
        enabled: Volume.available && !testPlaying.running
        onClicked: {
            Launcher.launch("pw-play " + Qt.resolvedUrl("../../sounds/chime.wav").toString().replace("file://", ""))
            testPlaying.start()
        }
        Timer {
            id: testPlaying
            interval: 1000
        }
    }
    Note {
        text: "The volume keys change this volume from anywhere. Plugging in headphones switches to them."
    }

    Text {
        topPadding: 12
        text: "Vibration"
        color: Theme.subtle
        font.family: Theme.fontRegular
        font.pixelSize: Theme.fontBody
    }
    ToggleSwitch {
        label: "Vibrate on keyboard presses"
        enabled: Haptics.available
        on: Haptics.keyboard
        onToggled: (on) => Haptics.keyboard = on
    }
    ToggleSwitch {
        label: "Vibrate on back, Start and search"
        enabled: Haptics.available
        on: Haptics.navKeys
        onToggled: (on) => Haptics.navKeys = on
    }
    Note {
        visible: !Haptics.available
        text: "No vibration motor found."
    }

    Text {
        topPadding: 12
        text: "Play a sound for"
        color: Theme.subtle
        font.family: Theme.fontRegular
        font.pixelSize: Theme.fontBody
    }
    ToggleSwitch {
        label: "Key presses"
        on: KeySounds.keyboard
        onToggled: (on) => KeySounds.keyboard = on
    }
    ToggleSwitch {
        label: "Back, Start and search"
        on: KeySounds.navKeys
        onToggled: (on) => KeySounds.navKeys = on
    }
}
