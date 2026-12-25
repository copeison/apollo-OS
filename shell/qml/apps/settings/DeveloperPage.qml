import QtQuick
import Ginna.Shell

import "../../style"
import "../../components"

// For developers: options that take away safeguards meant for everyday use.
SettingsPage {
    title: "For developers"

    Note {
        text: "These options are for people who know what they're changing. They can let apps and you break the system."
    }
    Item { width: 1; height: 8 }
    WpCheckBox {
        label: "Show system files in Files"
        checked: DeveloperOptions.systemFiles
        onToggled: (checked) => DeveloperOptions.systemFiles = checked
    }
    Note {
        text: "Files normally stays in your home folder. With this ticked it can go anywhere on the phone and change whatever your account is allowed to change."
    }
}
