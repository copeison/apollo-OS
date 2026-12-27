import QtQuick
import Ginna.Shell

import "../../style"
import "../../components"

// Region & language: the system language and formats (LANG) for apps.
SettingsPage {
    id: page
    title: "Region & language"
    property bool failed: false

    Note {
        text: "Apps started from now on use the chosen language and formats; the shell itself is in English for now."
    }
    Item { width: 1; height: 4 }
    RadioList {
        width: parent.width
        value: LocaleSettings.locale
        options: LocaleSettings.available.map(l => ({ label: l.label + "  ·  " + l.english, value: l.name }))
        onChosen: (name) => page.failed = !LocaleSettings.setLocale(name)
    }
    Note {
        visible: LocaleSettings.available.length === 0
        text: "No languages are installed yet: ginna-firstboot generates the ones in rootfs/locales.txt."
    }
    Note {
        visible: page.failed
        text: "That was not allowed: the phone user needs the polkit rule 50-apollo-settings.rules."
    }
}
