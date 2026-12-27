import QtQuick
import QtCore
import Ginna.Shell

import "style"
import "components"
import "pages"

// The shell UI (PhoneShell: "Shell" clashes with a QtWayland.Compositor type): status bar, two
// pages (Start | all apps, components/Pager), the app window layer, the on-screen keyboard, the
// navigation bar, notifications (toasts and the action center pulled down from the status bar) and
// the lock screen with the power key and the screen timeout. Used by Main.qml (compositor on the phone) and Preview.qml (desktop window).
Rectangle {
    id: shell
    color: Theme.background

    // ---- pinned tiles (persisted) ----
    Settings {
        id: settings
        category: "start"
        property string pins: ""            // JSON [{ appId, size, live }] (live: false = off)
        property string accent: "cobalt"
        property int tilesPerRow: 2
    }
    Settings {
        id: timeSettings
        category: "time"
        property bool clock24: false
    }
    Settings {
        id: displaySettings
        category: "display"
        property int timeout: Theme.screenTimeout
    }
    property var pins: []
    readonly property var pinnedIds: pins.map(p => p.appId)

    function savePins() { settings.pins = JSON.stringify(pins) }
    function togglePin(appId) {
        const i = pinnedIds.indexOf(appId)
        if (i >= 0)
            pins = pins.filter((_, j) => j !== i)
        else
            pins = pins.concat([{ appId: appId, size: "medium" }])
        savePins()
    }
    // tiles of apps that are gone (uninstalled, hidden) are taken off Start: they could not be
    // unpinned from All apps any more
    function dropMissingPins() {
        const kept = pins.filter(p => AppModel.get(p.appId).appId !== undefined)
        if (kept.length === pins.length)
            return
        pins = kept
        savePins()
    }
    Connections {
        target: AppModel
        function onCountChanged() { shell.dropMissingPins() }
    }
    function cycleSize(index) {
        const next = { medium: "wide", wide: "small", small: "medium" }
        const p = pins.slice()
        p[index] = Object.assign({}, p[index], { size: next[p[index].size] || "medium" })
        pins = p
        savePins()
    }
    Component.onCompleted: {
        // it starts locked: Start enters with the first unlock too
        if (lockScreen.locked)
            startScreen.hideForLock()
        Display.idleTimeout = displaySettings.timeout
        Theme.clock24 = timeSettings.clock24
        Theme.accentName = settings.accent
        Theme.tilesPerRow = Math.max(2, Math.min(4, settings.tilesPerRow))
        try { pins = JSON.parse(settings.pins) } catch (e) { pins = [] }
        // built-in apps were "ginna-<name>.desktop" before the rename to Apollo OS
        if (pins.some(p => p.appId.startsWith("ginna-"))) {
            pins = pins.map(p => Object.assign({}, p, { appId: p.appId.replace(/^ginna-/, "apollo-") }))
            savePins()
        }
        dropMissingPins()
        if (!pins.length) {
            // first run: pin the first few apps
            const p = []
            for (let i = 0; i < Math.min(AppModel.count, 6); i++) {
                const app = AppModel.get(AppModel.idAt(i))
                if (app.appId) p.push({ appId: app.appId, size: i === 0 ? "wide" : "medium" })
            }
            pins = p
            savePins()
        }
    }

    // ---- app windows ----
    // [{ item, toplevel }] for Wayland windows, [{ item, builtin: name }] for built-in apps; each
    // also gets used (when last shown, ms) and snapshot (its picture for the app switcher)
    property var windows: []
    property int current: -1
    readonly property bool appShown: current >= 0 && appLayer.opacity > 0

    function launch(app) {
        if (!app || !app.exec)
            return
        if (app.exec.startsWith("apollo:")) {
            openBuiltin(app.exec.slice(7))
            return
        }
        if (app.terminal) {
            // apps that run in a terminal open in the Terminal (Settings > For developers)
            if (!DeveloperOptions.terminal)
                return
            openBuiltin("terminal")
            const w = windows.find(w => w.builtin === "terminal")
            if (w)
                w.item.runCommand(app.exec, app.name)
            return
        }
        Launcher.launch(app.exec)
        launchTimeout.restart()
    }
    // built-in apps (qml/apps/<name>/<Name>App.qml): one instance each, kept like a window
    function openBuiltin(name) {
        let i = windows.findIndex(w => w.builtin === name)
        if (i >= 0) {
            windows[i].item.reset()
        } else {
            const file = name.charAt(0).toUpperCase() + name.slice(1) + "App.qml"
            const component = Qt.createComponent("apps/" + name + "/" + file)
            if (component.status !== Component.Ready) {
                console.warn("built-in app", name, component.errorString())
                return
            }
            const item = component.createObject(appLayer)
            item.anchors.fill = appLayer
            // apps that can end themselves (the Terminal, when its last session exits)
            if ("closeRequested" in item)
                item.closeRequested.connect(() => removeWindow(item))
            // apps that must know when they can be seen (the camera)
            if ("foreground" in item)
                item.foreground = Qt.binding(() => shell.appShown && !shell.locked && Display.on
                    && shell.current >= 0 && shell.windows[shell.current].item === item)
            windows = windows.concat([{ item: item, builtin: name }])
            i = windows.length - 1
        }
        showWindow(i)
    }
    Timer {
        // no window appeared: bring Start back
        id: launchTimeout
        interval: Session.previewMode ? 800 : 8000
        onTriggered: if (!shell.appShown) shell.showStart()
    }

    // called by Main.qml for every new xdg toplevel
    function addWindow(component, toplevel, xdgSurface) {
        const item = component.createObject(appLayer, { shellSurface: xdgSurface })
        item.anchors.fill = appLayer
        toplevel.sendMaximized(appLayer.size)
        windows = windows.concat([{ item: item, toplevel: toplevel }])
        item.surfaceDestroyed.connect(() => removeWindow(item))
        showWindow(windows.length - 1)
    }
    function removeWindow(item) {
        const i = windows.findIndex(w => w.item === item)
        if (i < 0) return
        windows = windows.filter((_, j) => j !== i)
        item.destroy()
        if (current === i) {
            current = -1
            // closed from the app switcher: it stays up, over Start
            if (switcher.shown) {
                appLayer.state = ""
                switcher.cards = switcherCards()
            } else {
                showStart()
            }
        } else if (current > i) {
            current--
        }
        if (switcher.shown)
            switcher.cards = switcherCards()
    }

    // ---- app switcher (hold back) ----
    // the shown app's picture, for its card; then done() (also when there is nothing to take)
    function snapshotCurrent(done) {
        const w = current >= 0 && appLayer.state === "shown" ? windows[current] : null
        if (!w || !w.item.visible) {
            if (done) done()
            return
        }
        const ok = w.item.grabToImage((result) => {
            w.grab = result          // keeps the picture alive
            w.snapshot = result.url
            if (done) done()
        }, Qt.size(w.item.width / 2, w.item.height / 2))
        if (!ok && done)
            done()
    }
    function windowName(w) {
        const app = AppModel.get(w.builtin ? "apollo-" + w.builtin + ".desktop" : w.toplevel.appId + ".desktop")
        return { name: app.name || (w.toplevel ? (w.toplevel.title || w.toplevel.appId) : w.builtin),
                 icon: app.icon || "" }
    }
    // the current app first, then the others from the most recently used
    function switcherCards() {
        const order = windows.map((w, i) => i).sort((a, b) => {
            if (a === current) return -1
            if (b === current) return 1
            return (windows[b].used || 0) - (windows[a].used || 0)
        })
        return order.map(i => {
            const w = windows[i]
            const n = windowName(w)
            return { key: w.item, name: n.name, icon: n.icon, snapshot: w.snapshot || "" }
        })
    }
    function showSwitcher() {
        if (locked || switcher.shown)
            return
        Qt.inputMethod.hide()
        actionCenter.close()
        snapshotCurrent(() => {
            switcher.cards = switcherCards()
            switcher.show()
        })
    }
    function showWindow(i) {
        launchTimeout.stop()
        switcher.hide()
        windows[i].used = Date.now()
        current = i
        for (let j = 0; j < windows.length; j++)
            windows[j].item.visible = j === i
        windows[i].item.forceActiveFocus()
        appLayer.state = "shown"
    }
    // Start: from an app the window zooms out and the tiles swing back in; from all apps the
    // pages slide back; on Start it scrolls to the top
    function showStart() {
        Qt.inputMethod.hide()
        actionCenter.close()
        switcher.hide()
        snapshotCurrent()
        if (appLayer.state === "shown" || startScreen.leaving || appList.leaving) {
            appLayer.state = ""
            current = -1
            pager.jumpTo(0)
            appList.clearSearch()
            appList.reset()
            startScreen.contentY = 0
            startScreen.reset()
        } else if (pager.currentIndex !== 0) {
            appList.clearSearch()
            pager.goTo(0)
        } else {
            startScreen.scrollToTop()
        }
    }
    function showAllApps(focusSearch) {
        // the rows feather in only when the list comes into view, not when it is already shown
        if (appLayer.state === "shown") {
            appLayer.state = ""
            current = -1
            startScreen.reset()
            pager.jumpTo(1)
            appList.reset()
            appList.reveal()
        } else if (pager.currentIndex !== 1) {
            pager.goTo(1)
            appList.reveal()
        }
        if (focusSearch)
            appList.focusSearch()
    }
    function back() {
        if (pairDialog.visible)
            pairDialog.answer(false)
        else if (switcher.shown)
            switcher.hide()
        else if (actionCenter.isOpen)
            actionCenter.close()
        else if (keyboardShown)
            Qt.inputMethod.hide()
        else if (current < 0 && startScreen.editing)
            startScreen.endEditing()
        else if (current >= 0 && windows[current].builtin) {
            if (!windows[current].item.back())
                showStart()
        } else if (current >= 0)
            windows[current].toplevel.sendClose()
        else if (pager.currentIndex !== 0)
            showStart()
    }

    // ---- lock screen, power key, screen timeout ----
    readonly property bool locked: lockScreen.locked
    function lock() {
        Qt.inputMethod.hide()
        actionCenter.close()
        lockScreen.lockNow()
        startScreen.hideForLock()
    }
    Connections {
        target: PowerKey
        function onShortPressed() {
            // the power-off curtain is up: a short press just puts it away
            if (powerOff.shown) {
                powerOff.hide()
                return
            }
            if (screenOffAnim.running) {
                // pressed again while it was going off: stay on
                shell.cancelScreenOff()
            } else if (Display.on) {
                shell.screenOff()
            } else {
                Display.on = true
            }
        }
    }
    // the screen fades to black (what closes with the lock, the keyboard and the action center,
    // moves under it), locks under the black and then the panel goes off: frames drawn after
    // the panel is off all fail
    function screenOff() {
        Qt.inputMethod.hide()
        actionCenter.close()
        screenOffAnim.restart()
    }
    function cancelScreenOff() {
        screenOffAnim.stop()
        curtainIn.restart()
    }
    SequentialAnimation {
        id: screenOffAnim
        NumberAnimation {
            target: curtain; property: "opacity"; to: 1
            duration: 320; easing.type: Easing.InQuad
        }
        ScriptAction { script: shell.lock() }
        // a frame or two for the lock screen under the black
        PauseAnimation { duration: 80 }
        ScriptAction { script: Display.on = false }
    }
    // on again: the black lifts quickly off the lock screen
    NumberAnimation {
        id: curtainIn
        target: curtain; property: "opacity"; to: 0
        duration: 150; easing.type: Easing.OutQuad
    }
    Connections {
        target: Display
        function onOnChanged() {
            if (Display.on && !screenOffAnim.running && curtain.opacity > 0)
                curtainIn.restart()
        }
    }
    // held: slide down to power off (waking the screen for it)
    Connections {
        target: PowerKey
        function onLongPressed() {
            if (screenOffAnim.running)
                shell.cancelScreenOff()
            if (!Display.on)
                Display.on = true
            Display.poke()
            Qt.inputMethod.hide()
            powerOff.show()
        }
    }
    // ---- volume keys: the volume band ----
    Connections {
        target: VolumeKeys
        function onPressed(step) {
            Volume.step(step)
            // with the screen off the volume still changes (music), but nothing is shown
            if (Display.on) {
                Display.poke()
                volumeOverlay.show()
            }
        }
    }
    Connections {
        target: Display
        function onIdle() {
            if (!screenOffAnim.running)
                shell.screenOff()
        }
    }

    // ---- notifications ----
    // a tapped notification: its "default" action if it has one (the app shows itself), and the
    // app's window if it has one open, else the app is started
    property var pendingNotification: null
    function openNotification(n) {
        // on the lock screen: unlock first (it may ask for the PIN), then open it
        if (shell.locked) {
            pendingNotification = n
            lockScreen.requestUnlock()
            return
        }
        actionCenter.close()
        const hasDefault = n.actions && n.actions.indexOf("default") >= 0 && n.actions.indexOf("default") % 2 === 0
        if (hasDefault)
            Notifications.invokeAction(n.id, "default")
        else
            Notifications.dismiss(n.id)
        const i = windows.findIndex(w => w.toplevel && w.toplevel.appId && w.toplevel.appId + ".desktop" === n.desktopEntry)
        if (i >= 0)
            showWindow(i)
        else if (!hasDefault && n.desktopEntry)
            launch(AppModel.get(n.desktopEntry))
    }
    Connections {
        target: Notifications
        function onPosted(notification) { toast.show(notification) }
    }

    // ---- on-screen keyboard ----
    // loaded, not imported: without qt6-virtualkeyboard (a desktop preview) the shell still runs
    readonly property bool keyboardShown: keyboard.item ? keyboard.item.shown : false
    // the shell's pages follow the keyboard as it slides; apps are resized once, when it is up
    // (it slides over the app first) or at once when it goes down (the app grows behind it), so
    // no empty band shows between them and the keyboard and they get no resize per frame
    readonly property real keyboardSlideHeight: keyboard.item ? keyboard.item.visibleHeight : 0
    property real appKeyboardInset: 0
    onKeyboardShownChanged: {
        if (keyboardShown) {
            appInsetTimer.restart()
        } else {
            appInsetTimer.stop()
            appKeyboardInset = 0
        }
    }
    Timer {
        id: appInsetTimer
        interval: Theme.durationNormal
        onTriggered: shell.appKeyboardInset = keyboard.height
    }
    Loader {
        id: keyboard
        source: "components/Keyboard.qml"
        enabled: !actionCenter.isOpen
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: navBar.top
        // over the lock screen while it asks for a password
        z: pairDialog.wantsKeyboard ? 6.6 : lockScreen.wantsKeyboard ? 4.6 : 2
    }

    // ---- layout ----
    StatusBar {
        id: statusBar
        anchors.top: parent.top
        anchors.left: parent.left
        anchors.right: parent.right
        z: 5
        // see-through over the lock screen and over Start's full-screen picture
        overlay: shell.locked || (startBackground.visible && !shell.appShown)
    }
    // over Start's picture the bar takes the action center's colour at once when it starts to
    // come down (its panel's edge is right under the bar from the start) and fades back to the
    // picture once it is gone
    Rectangle {
        id: statusBarShade
        anchors.fill: statusBar
        z: 4.9
        color: Theme.actionCenterBackground
        opacity: 0
        visible: statusBar.overlay && !shell.locked && opacity > 0
        NumberAnimation {
            id: statusBarShadeFade
            target: statusBarShade
            property: "opacity"
            to: 0
            duration: 200
        }
        Connections {
            target: actionCenter
            function onIsOpenChanged() {
                statusBarShadeFade.stop()
                if (actionCenter.isOpen)
                    statusBarShade.opacity = 1
                else
                    statusBarShadeFade.start()
            }
        }
    }
    // pull the action center down from the status bar
    Item {
        anchors.fill: statusBar
        z: 7
        enabled: !shell.locked
        DragHandler {
            target: null
            xAxis.enabled: false
            onTranslationChanged: if (active) actionCenter.dragTo(translation.y / actionCenter.height)
            onActiveChanged: if (!active) actionCenter.release(centroid.velocity.y)
        }
    }
    ActionCenter {
        id: actionCenter
        anchors.top: statusBar.bottom
        anchors.bottom: navBar.top
        anchors.left: parent.left
        anchors.right: parent.right
        z: 4
        wifiUp: Wifi.enabled
        onNotificationActivated: (n) => shell.openNotification(n)
        onWifiToggled: Wifi.enabled = !Wifi.enabled
    }
    LockScreen {
        id: lockScreen
        anchors.fill: parent
        z: 4.5
        musicOpen: shell.windows.some(w => w.builtin === "music")
        // the desktop preview starts unlocked
        locked: !Session.previewMode
        onUnlocked: {
            startScreen.enterFromLock()
            if (shell.pendingNotification) {
                const n = shell.pendingNotification
                shell.pendingNotification = null
                shell.openNotification(n)
            }
        }
        onLockedChanged: if (locked) shell.pendingNotification = null
    }
    // black over everything as the screen goes off (screenOff); takes the touches meanwhile
    Rectangle {
        id: curtain
        anchors.fill: parent
        z: 20
        color: "black"
        opacity: 0
        visible: opacity > 0
        MouseArea { anchors.fill: parent }
    }
    PowerOffOverlay {
        id: powerOff
        anchors.fill: parent
        z: 9
    }
    VolumeOverlay {
        id: volumeOverlay
        anchors.top: parent.top
        anchors.left: parent.left
        anchors.right: parent.right
        z: 8
    }
    Toast {
        id: toast
        anchors.top: parent.top
        anchors.left: parent.left
        anchors.right: parent.right
        z: 6
        onActivated: (n) => shell.openNotification(n)
        onDismissed: (n) => Notifications.dismiss(n.id)
        onFinished: (n) => Notifications.toastFinished(n.id)
    }

    // Start's full-screen picture (Settings > Personalization): behind Start, the status bar
    // included; it moves up a little as Start scrolls. All apps dims it.
    Image {
        id: startBackground
        readonly property real room: height - shell.height
        width: shell.width
        height: shell.height * Backgrounds.startOverscan
        y: -Math.max(0, Math.min(room, startScreen.contentY * 0.15))
        visible: Backgrounds.startStyle === "fullscreen" && source != ""
        source: Backgrounds.startStyle === "fullscreen" ? Backgrounds.startImage : ""
        fillMode: Image.PreserveAspectCrop
        asynchronous: true
        Rectangle {
            anchors.fill: parent
            color: "black"
            opacity: 0.75 * Math.max(0, Math.min(1, pager.position))
        }
    }

    Item {
        id: content
        // nothing behind the action center takes touches while it is out
        enabled: !actionCenter.isOpen
        anchors.top: statusBar.bottom
        anchors.bottom: navBar.top
        anchors.left: parent.left
        anchors.right: parent.right

        Pager {
            id: pager
            anchors.fill: parent
            anchors.bottomMargin: shell.keyboardSlideHeight
            interactive: !startScreen.leaving && !appList.leaving && !startScreen.editing
            onCurrentIndexChanged: if (currentIndex === 0) appList.clearSearch()

            StartScreen {
                id: startScreen
                pins: shell.pins
                live: Display.on && !shell.locked && !shell.appShown && !switcher.shown
                      && !actionCenter.isOpen && pager.currentIndex === 0
                onLaunch: (app) => shell.launch(app)
                onUnpin: (index) => shell.togglePin(shell.pins[index].appId)
                onResize: (index) => shell.cycleSize(index)
                onReorder: (order) => {
                    shell.pins = order.map(i => shell.pins[i])
                    shell.savePins()
                }
                onSetLive: (index, on) => {
                    const p = shell.pins.slice()
                    p[index] = Object.assign({}, p[index], { live: on })
                    shell.pins = p
                    shell.savePins()
                }
                onAllApps: shell.showAllApps(false)
            }
            AppList {
                id: appList
                pinnedIds: shell.pinnedIds
                onLaunch: (app) => shell.launch(app)
                onTogglePin: (appId) => shell.togglePin(appId)
            }
        }

        // app windows on top of Start; zoom in when shown
        Item {
            id: appLayer
            readonly property size size: Qt.size(width, height)
            anchors.fill: parent
            anchors.bottomMargin: shell.appKeyboardInset
            onSizeChanged: {
                for (const w of shell.windows) {
                    if (w.toplevel)
                        w.toplevel.sendMaximized(size)
                }
            }
            opacity: 0
            scale: 0.9
            visible: opacity > 0
            states: State {
                name: "shown"
                PropertyChanges { appLayer.opacity: 1; appLayer.scale: 1 }
            }
            transitions: Transition {
                NumberAnimation { properties: "opacity,scale"; duration: Theme.durationNormal; easing.type: Theme.easing }
            }
        }
    }

    // Bluetooth pairing questions, over everything but the keyboard they may need
    BluetoothPairDialog {
        id: pairDialog
        anchors.top: parent.top
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: navBar.top
        z: 6.5
    }

    TaskSwitcher {
        id: switcher
        anchors.top: parent.top
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: navBar.top
        z: 4
        onActivate: (key) => {
            const i = shell.windows.findIndex(w => w.item === key)
            if (i >= 0)
                shell.showWindow(i)
            else
                hide()
        }
        onClose: (key) => {
            const i = shell.windows.findIndex(w => w.item === key)
            if (i < 0)
                return
            cards = cards.filter(c => c.key !== key)
            const w = shell.windows[i]
            if (w.builtin)
                shell.removeWindow(w.item)
            else
                w.toplevel.sendClose()
        }
        onDismissed: hide()
    }

    NavBar {
        id: navBar
        anchors.bottom: parent.bottom
        anchors.left: parent.left
        anchors.right: parent.right
        z: 3
        onBack: shell.back()
        onBackHeld: shell.showSwitcher()
        onStart: shell.showStart()
        onSearch: shell.showAllApps(true)
    }
}
