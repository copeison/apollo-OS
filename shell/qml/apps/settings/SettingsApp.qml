import QtQuick
import QtQuick.Controls

import "../../style"

// The Settings app (built in: exec "apollo:settings"). Pages are pushed on a stack; back() goes
// one page back and returns false on the home page (the shell then closes the app).
Rectangle {
    id: app
    color: Theme.background

    function back() {
        // a page with steps of its own (sign-in setup) goes back through them first
        if (stack.currentItem && stack.currentItem.back && stack.currentItem.back())
            return true
        if (stack.depth <= 1)
            return false
        stack.pop()
        return true
    }
    // the shell opens the app again: start from the home page
    function reset() {
        stack.pop(null, StackView.Immediate)
    }

    StackView {
        id: stack
        anchors.fill: parent
        initialItem: HomePage {
            onOpen: (page) => stack.push(Qt.resolvedUrl(page + ".qml"))
        }

        // Windows 10 Mobile page motion: in from a little below while fading in; back the reverse
        pushEnter: Transition {
            NumberAnimation { property: "y"; from: 60; to: 0; duration: 250; easing.type: Easing.OutCubic }
            NumberAnimation { property: "opacity"; from: 0; to: 1; duration: 200 }
        }
        pushExit: Transition {
            NumberAnimation { property: "opacity"; from: 1; to: 0; duration: 150 }
        }
        popEnter: Transition {
            NumberAnimation { property: "opacity"; from: 0; to: 1; duration: 200 }
        }
        popExit: Transition {
            NumberAnimation { property: "y"; from: 0; to: 60; duration: 200; easing.type: Easing.InCubic }
            NumberAnimation { property: "opacity"; from: 1; to: 0; duration: 200 }
        }
    }
}
