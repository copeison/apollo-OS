import QtQuick
import QtCore

// The shell UI: status bar, a two-page panorama (Start | all apps), the app window layer and the
// navigation bar. Used by Main.qml (compositor on the phone) and Preview.qml (desktop window).
Rectangle {
    id: shell
    color: Theme.background

    // ---- pinned tiles (persisted) ----
    Settings {
        id: settings
        category: "start"
        property string pins: ""            // JSON [{ appId, size }]
        property string accent: "cobalt"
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
    function cycleSize(index) {
        const next = { medium: "wide", wide: "small", small: "medium" }
        const p = pins.slice()
        p[index] = { appId: p[index].appId, size: next[p[index].size] || "medium" }
        pins = p
        savePins()
    }
    Component.onCompleted: {
        Theme.accentName = settings.accent
        try { pins = JSON.parse(settings.pins) } catch (e) { pins = [] }
        if (!pins.length) {
            // first run: pin the first few apps
            const p = []
            for (let i = 0; i < Math.min(apps.count, 6); i++) {
                const app = apps.get(appIdAt(i))
                if (app.appId) p.push({ appId: app.appId, size: i === 0 ? "wide" : "medium" })
            }
            pins = p
            savePins()
        }
    }
    // model index -> desktop id (AppModel exposes get(id); walk the list via a hidden Repeater)
    Repeater { id: idProbe; model: apps; delegate: Item { required property string appId } }
    function appIdAt(i) { const it = idProbe.itemAt(i); return it ? it.appId : "" }

    // ---- app windows ----
    property var windows: []                // [{ item, toplevel }]
    property int current: -1
    readonly property bool appShown: current >= 0 && appLayer.opacity > 0

    function launch(app) {
        if (!app || !app.exec)
            return
        launcher.launch(app.exec, app.terminal)
        launchTimeout.restart()
    }
    Timer {
        // no window appeared: bring Start back
        id: launchTimeout
        interval: previewMode ? 800 : 8000
        onTriggered: if (!shell.appShown) shell.showStart()
    }

    // called by Main.qml for every new xdg toplevel
    function addWindow(component, toplevel, xdgSurface) {
        const item = component.createObject(appLayer, { shellSurface: xdgSurface })
        item.anchors.fill = appLayer
        toplevel.sendMaximized(Qt.size(appLayer.width, appLayer.height))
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
            showStart()
        } else if (current > i) {
            current--
        }
    }
    function showWindow(i) {
        launchTimeout.stop()
        current = i
        for (let j = 0; j < windows.length; j++)
            windows[j].item.visible = j === i
        windows[i].item.forceActiveFocus()
        appLayer.state = "shown"
    }
    function showStart() {
        appLayer.state = ""
        current = -1
        panorama.positionViewAtIndex(0, ListView.Beginning)
        startScreen.reset()
        startScreen.contentY = 0
    }
    function back() {
        if (current >= 0) {
            windows[current].toplevel.sendClose()
        } else if (panorama.currentIndex === 1) {
            appList.clearSearch()
            panorama.currentIndex = 0
        }
    }

    // ---- layout ----
    StatusBar {
        id: statusBar
        anchors.top: parent.top
        anchors.left: parent.left
        anchors.right: parent.right
        z: 3
    }

    Item {
        id: content
        anchors.top: statusBar.bottom
        anchors.bottom: navBar.top
        anchors.left: parent.left
        anchors.right: parent.right

        ListView {
            id: panorama
            anchors.fill: parent
            orientation: ListView.Horizontal
            snapMode: ListView.SnapOneItem
            highlightRangeMode: ListView.StrictlyEnforceRange
            highlightMoveDuration: Theme.durationNormal
            boundsBehavior: Flickable.StopAtBounds
            interactive: !startScreen.leaving
            clip: true
            model: ObjectModel {
                StartScreen {
                    id: startScreen
                    width: panorama.width
                    height: panorama.height
                    pins: shell.pins
                    onLaunch: (app) => shell.launch(app)
                    onPinMenu: (pin, index) => shell.cycleSize(index)
                    onAllApps: panorama.currentIndex = 1
                }
                AppList {
                    id: appList
                    width: panorama.width
                    height: panorama.height
                    pinnedIds: shell.pinnedIds
                    onLaunch: (app) => {
                        panorama.currentIndex = 0
                        startScreen.launchWithTurnstile(app, -1)
                    }
                    onTogglePin: (appId) => shell.togglePin(appId)
                }
            }
        }

        // app windows on top of Start; zoom in when shown
        Item {
            id: appLayer
            anchors.fill: parent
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

    NavBar {
        id: navBar
        anchors.bottom: parent.bottom
        anchors.left: parent.left
        anchors.right: parent.right
        z: 3
        onBack: shell.back()
        onStart: shell.showStart()
        onSearch: {
            shell.showStart()
            panorama.currentIndex = 1
        }
    }
}
