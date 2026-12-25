.pragma library

// "1.4 MB"
function size(bytes) {
    if (bytes === undefined || bytes < 0)
        return ""
    const units = ["bytes", "KB", "MB", "GB", "TB"]
    let i = 0
    let n = bytes
    while (n >= 1024 && i < units.length - 1) {
        n /= 1024
        i++
    }
    return (i === 0 ? n : n.toFixed(n < 10 ? 1 : 0)) + " " + units[i]
}

// the glyph for a kind of file (FolderModel's kind role)
function glyph(kind) {
    switch (kind) {
    case "folder": return "folder"
    case "image": return "image"
    case "video": return "video"
    case "audio": return "music"
    case "text": return "document"
    case "archive": return "archive"
    }
    return "file"
}
