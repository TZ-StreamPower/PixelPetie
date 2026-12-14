import SwiftUI

enum Theme {
    static let paper = Color(red: 0.96, green: 0.93, blue: 0.86)
    static let ink = Color(red: 0.20, green: 0.17, blue: 0.22)
    static let desk = Color(red: 0.78, green: 0.62, blue: 0.45)
    static let deskDark = Color(red: 0.56, green: 0.42, blue: 0.30)
    static let accent = Color(red: 0.93, green: 0.42, blue: 0.36)
    static let coin = Color(red: 0.96, green: 0.72, blue: 0.20)

    static func rarity(_ r: Rarity) -> Color {
        switch r {
        case .n: return Color(red: 0.55, green: 0.55, blue: 0.58)
        case .r: return Color(red: 0.30, green: 0.56, blue: 0.90)
        case .sr: return Color(red: 0.66, green: 0.38, blue: 0.86)
        case .ssr: return Color(red: 0.95, green: 0.62, blue: 0.10)
        }
    }

    static func pixelFont(_ size: CGFloat) -> Font { .system(size: size, weight: .heavy, design: .monospaced) }
}

/// A pixel-art coworker drawn by the shared core, scaled without smoothing.
struct SpriteView: View {
    let coworker: Coworker
    var frame: SpriteFrame = .idle
    var grey = false
    var size: CGFloat = 64

    var body: some View {
        if let image = PixelSprite.image(coworker, frame: frame, grey: grey) {
            Image(decorative: image, scale: 1)
                .interpolation(.none)
                .resizable()
                .frame(width: size, height: size)
                .accessibilityLabel(grey ? L.t("Unknown coworker", "神秘同事") : coworker.name)
        } else {
            Color.clear.frame(width: size, height: size)
        }
    }
}

/// Plays a coworker's signature move on a loop (coworker sheet and roster card).
struct SignatureSprite: View {
    let coworker: Coworker
    var size: CGFloat = 96

    var body: some View {
        TimelineView(.periodic(from: .now, by: 0.45)) { context in
            let frames = coworker.signature.frames + [.idle, .idle]
            let step = Int(context.date.timeIntervalSinceReferenceDate / 0.45) % frames.count
            SpriteView(coworker: coworker, frame: frames[step], size: size)
        }
    }
}
