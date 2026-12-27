.pragma library

// "3:07", "1:02:45"
function time(ms) {
    if (!ms || ms < 0)
        return "0:00"
    const s = Math.floor(ms / 1000)
    const h = Math.floor(s / 3600), m = Math.floor((s % 3600) / 60), sec = s % 60
    const two = (n) => (n < 10 ? "0" : "") + n
    return h > 0 ? h + ":" + two(m) + ":" + two(sec) : m + ":" + two(sec)
}

function count(n, one, many) {
    return n + " " + (n === 1 ? one : many)
}

// "Artist · Album"
function songLine(song) {
    const parts = []
    if (song.artist) parts.push(song.artist)
    if (song.album) parts.push(song.album)
    return parts.join(" \u00b7 ")
}

function totalTime(songs) {
    let ms = 0
    for (const s of songs) ms += s.duration || 0
    const min = Math.round(ms / 60000)
    return min >= 60 ? Math.floor(min / 60) + " hr " + (min % 60) + " min" : min + " min"
}
