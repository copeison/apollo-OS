import QtQuick

import "../../style"

// A line of explanation on a Settings page.
Text {
    width: parent ? parent.width : 0
    wrapMode: Text.Wrap
    color: Theme.subtle
    font.family: Theme.fontRegular
    font.pixelSize: Theme.fontCaption + 1
}
