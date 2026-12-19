import SwiftUI

/// A home-screen look. `.arcade` is the default and free; more skins plug in here
/// (each one supplies its palette, and the home screen's panels ask the skin how to draw themselves).
enum Skin: String, CaseIterable, Identifiable {
    /// "Meme arcade": cream paper, thick ink outlines, hard drop shadows, a gold wallet card.
    case arcade

    var id: String { rawValue }

    var palette: SkinPalette {
        switch self {
        case .arcade: return .arcade
        }
    }
}

/// The colours a skin paints with. Views read them through `@Environment(\.skin)`.
struct SkinPalette {
    /// Screen background.
    var paper: Color
    /// Outlines, shadows and body text.
    var ink: Color
    /// Card fill.
    var card: Color
    /// Wallet card.
    var gold: Color
    /// The main call to action (Clock in, Hire).
    var cta: Color
    /// Secondary actions and level tags.
    var blue: Color
    /// Money going up.
    var good: Color
    /// Hints, footnotes, empty desks.
    var muted: Color
    /// Ticker text on its ink band.
    var tickerText: Color

    static let arcade = SkinPalette(
        paper: Color(hex: 0xFFF3D6),
        ink: Color(hex: 0x1D1626),
        card: Color(hex: 0xFFF8E6),
        gold: Color(hex: 0xFFC928),
        cta: Color(hex: 0xFF4D3D),
        blue: Color(hex: 0x3A7BFF),
        good: Color(hex: 0x1A9B4B),
        muted: Color(hex: 0x8A7A66),
        tickerText: Color(hex: 0xFFD23F)
    )
}

extension Color {
    init(hex: UInt32) {
        self.init(red: Double((hex >> 16) & 0xFF) / 255, green: Double((hex >> 8) & 0xFF) / 255,
                  blue: Double(hex & 0xFF) / 255)
    }
}

private struct SkinKey: EnvironmentKey {
    static let defaultValue: Skin = .arcade
}

extension EnvironmentValues {
    var skin: Skin {
        get { self[SkinKey.self] }
        set { self[SkinKey.self] = newValue }
    }
}

/// The bundled pixel fonts (SIL OFL; see Resources/Fonts). If a font fails to load, SwiftUI falls back
/// to the system font, so text never disappears.
enum Pixel {
    /// Fusion Pixel 12px (Latin and Traditional Chinese). Crispest at multiples of 12.
    static func text(_ size: CGFloat, relativeTo style: Font.TextStyle = .body) -> Font {
        .custom("Fusion-Pixel-12px-Proportional-zh_hant-Regular", size: size, relativeTo: style)
    }

    /// Press Start 2P, for big numbers (digits, comma, dot, plus, colon). Not for Chinese.
    static func digits(_ size: CGFloat) -> Font {
        .custom("PressStart2P-Regular", size: size, relativeTo: .largeTitle)
    }
}
