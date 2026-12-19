import SwiftUI

/// A home-screen look. `.arcade` is the default and free; every other skin is a one-off purchase that
/// anyone can try for a few minutes first (`SkinManager`). Each skin is data (`theme`): colours, fonts,
/// how panels, buttons, the wallet, desks and the focus bar draw, and the words it uses.
enum Skin: String, CaseIterable, Identifiable {
    /// A · "Meme arcade": cream paper, thick ink outlines, hard drop shadows, a gold wallet card.
    case arcade
    /// B · "Intranet 98": the office as an old desktop computer, windows with title bars, a spreadsheet wallet.
    case intranet
    /// C · "Overtime neon": a dark arcade cabinet with neon glow, scanlines and a scoreboard wallet.
    case neon

    var id: String { rawValue }

    var theme: SkinTheme {
        switch self {
        case .arcade: return .arcade
        case .intranet: return .intranet
        case .neon: return .neon
        }
    }

    var palette: SkinPalette { theme.palette }

    /// The name in the skin shop.
    var title: String {
        switch self {
        case .arcade: return L.t("Meme Arcade")
        case .intranet: return L.t("Intranet 98")
        case .neon: return L.t("Overtime Neon")
        }
    }

    /// One line under the name in the shop.
    var blurb: String {
        switch self {
        case .arcade: return L.t("Chunky outlines, a gold wallet and a notice board. On the house.")
        case .intranet: return L.t("Your office is an old desktop PC. Every hire is a dialog you can only say yes to.")
        case .neon: return L.t("Late-night arcade cabinet: neon, scanlines, and your wallet as a high score.")
        }
    }

    /// The App Store product that unlocks this skin; nil for the free one.
    var productID: String? { self == .arcade ? nil : "com.pixelpetie.cubiclings.skin.\(rawValue)" }

    /// The skin a product id unlocks.
    static func forProduct(_ id: String) -> Skin? { allCases.first { $0.productID == id } }

    /// Price shown until the App Store answers.
    var fallbackPrice: String { "$0.99" }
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
    /// Ticker text on its ink band; also text on ink-filled buttons.
    var tickerText: Color
    /// Text on the call-to-action colour.
    var ctaText: Color = .white
    /// Body text on cards (usually `ink`).
    var text: Color? = nil

    var body: Color { text ?? ink }

    static let arcade = SkinPalette(
        paper: Color(hex: 0xFFF3D6), ink: Color(hex: 0x1D1626), card: Color(hex: 0xFFF8E6),
        gold: Color(hex: 0xFFC928), cta: Color(hex: 0xFF4D3D), blue: Color(hex: 0x3A7BFF),
        good: Color(hex: 0x1A9B4B), muted: Color(hex: 0x8A7A66), tickerText: Color(hex: 0xFFD23F)
    )

    static let intranet = SkinPalette(
        paper: Color(hex: 0x2A8A8A), ink: Color(hex: 0x000000), card: Color(hex: 0xC3C3C3),
        gold: Color(hex: 0xFFFFFF), cta: Color(hex: 0xC3C3C3), blue: Color(hex: 0x0A1F8C),
        good: Color(hex: 0x007A00), muted: Color(hex: 0x555555), tickerText: Color(hex: 0xFFFFFF),
        ctaText: .black
    )

    static let neon = SkinPalette(
        paper: Color(hex: 0x120D22), ink: Color(hex: 0xFF3FA4), card: Color(hex: 0x0A0618),
        gold: Color(hex: 0xFFE14D), cta: Color(hex: 0xFF3FA4), blue: Color(hex: 0x2EF2FF),
        good: Color(hex: 0x7DFF6B), muted: Color(hex: 0x8E84B8), tickerText: Color(hex: 0x2EF2FF),
        text: Color(hex: 0xE9E4FF)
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
