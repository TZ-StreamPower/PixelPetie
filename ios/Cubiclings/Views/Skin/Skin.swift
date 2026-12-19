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
    /// 01 · "Slacker aquarium": coworkers are fish in a tank, the wallet is a treasure chest of fish food.
    case aquarium
    /// 02 · "Hustle stocks": the wallet is a stock quote, coworkers are holdings.
    case stocks
    /// 03 · "Time clock": the home screen is a punch clock with an LCD and a fingerprint button.
    case timeClock = "timeclock"
    /// 04 · "Till receipt": the office as a corner-shop receipt.
    case receipt
    /// 05 · "Lucky night market": lantern lights, a lucky jar and a stall for every coworker.
    case nightMarket = "nightmarket"
    /// 06 · "Snack vending": coworkers on vending machine coils.
    case vending
    /// 07 · "Sticky-note wall": a cork board with sticky notes and polaroids.
    case stickies
    /// 08 · "Handheld green": the home screen is a retro handheld console.
    case handheld
    /// 09 · "Office cultivation": ink-wash paper, spirit stones and realms.
    case sect
    /// 10 · "Cyber wooden fish": a black-and-gold temple where merit counts itself.
    case woodenFish = "woodenfish"
    /// 11 · "Burnout checkup": a clean medical report.
    case checkup
    /// 12 · "Meow CCTV": a night-vision monitoring room.
    case cctv
    /// 13 · "Exam answer sheet": the balance as bubbles filled in with a 2B pencil.
    case exam
    /// 14 · "Extra! Extra!": the company's own newspaper.
    case newspaper
    /// 15 · "Burnout forecast": a weather app.
    case weather
    /// 16 · "Staff badge": the home screen is a badge on a lanyard.
    case badge

    var id: String { rawValue }

    var theme: SkinTheme {
        switch self {
        case .arcade: return .arcade
        case .intranet: return .intranet
        case .neon: return .neon
        case .aquarium: return .aquarium
        case .stocks: return .stocks
        case .timeClock: return .timeClock
        case .receipt: return .receipt
        case .nightMarket: return .nightMarket
        case .vending: return .vending
        case .stickies: return .stickies
        case .handheld: return .handheld
        case .sect: return .sect
        case .woodenFish: return .woodenFish
        case .checkup: return .checkup
        case .cctv: return .cctv
        case .exam: return .exam
        case .newspaper: return .newspaper
        case .weather: return .weather
        case .badge: return .badge
        }
    }

    var palette: SkinPalette { theme.palette }

    /// The name in the skin shop.
    var title: String {
        switch self {
        case .arcade: return L.t("Meme Arcade")
        case .intranet: return L.t("Intranet 98")
        case .neon: return L.t("Overtime Neon")
        case .aquarium: return L.t("Slacker Aquarium")
        case .stocks: return L.t("Hustle Stocks")
        case .timeClock: return L.t("Time Clock")
        case .receipt: return L.t("Till Receipt")
        case .nightMarket: return L.t("Lucky Night Market")
        case .vending: return L.t("Snack Vending")
        case .stickies: return L.t("Sticky-Note Wall")
        case .handheld: return L.t("Handheld Green")
        case .sect: return L.t("Office Cultivation")
        case .woodenFish: return L.t("Cyber Wooden Fish")
        case .checkup: return L.t("Burnout Checkup")
        case .cctv: return L.t("Meow CCTV")
        case .exam: return L.t("Exam Answer Sheet")
        case .newspaper: return L.t("Extra! Extra!")
        case .weather: return L.t("Burnout Forecast")
        case .badge: return L.t("Staff Badge")
        }
    }

    /// One line under the name in the shop.
    var blurb: String {
        switch self {
        case .arcade: return L.t("Chunky outlines, a gold wallet and a notice board. On the house.")
        case .intranet: return L.t("Your office is an old desktop PC. Every hire is a dialog you can only say yes to.")
        case .neon: return L.t("Late-night arcade cabinet: neon, scanlines, and your wallet as a high score.")
        case .aquarium: return L.t("Your coworkers swim in a fish tank. The wallet is a chest of fish food.")
        case .stocks: return L.t("Your pay is a stock quote. Clock in to buy, clock out to sell.")
        case .timeClock: return L.t("A punch clock with a green LCD. Press the fingerprint to start your shift.")
        case .receipt: return L.t("The whole office prints out as one long till receipt.")
        case .nightMarket: return L.t("Lantern lights, a lucky jar, and a market stall for every coworker.")
        case .vending: return L.t("Coworkers sit on vending machine coils. Insert coin to clock in.")
        case .stickies: return L.t("A cork board of sticky notes and polaroids, all in handwriting.")
        case .handheld: return L.t("A retro handheld: A to clock in, the D-pad to pick minutes.")
        case .sect: return L.t("Coins are spirit stones, levels are realms, and clocking in is meditation.")
        case .woodenFish: return L.t("A wooden fish that knocks itself. Every coin is merit.")
        case .checkup: return L.t("Your pay as a medical report. Burnout index: off the charts.")
        case .cctv: return L.t("Night-vision cameras. The AI marks who's working and who's reasonably slacking.")
        case .exam: return L.t("A red answer sheet: your balance is the candidate number, coworkers are questions.")
        case .newspaper: return L.t("Your balance makes the front page. Coworkers are in the society pages.")
        case .weather: return L.t("A weather app where the temperature is burnout and Friday is always 15°.")
        case .badge: return L.t("A staff badge on a lanyard. Swipe it to clock in.")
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
    /// Text on flat and paper panels, when it differs from `body`.
    var panelText: Color? = nil
    /// Text on the wallet (when the wallet fill is dark).
    var walletText: Color? = nil
    /// Speech bubble fill and text for skins without their own bubble.
    var bubble: Color? = nil
    var bubbleText: Color? = nil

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

    static let aquarium = SkinPalette(
        paper: Color(hex: 0x1F8FB8), ink: Color(hex: 0x3B1E0B), card: Color.white.opacity(0.22),
        gold: Color(hex: 0x8A4B1F), cta: Color(hex: 0xFF8A3D), blue: Color(hex: 0x3A7BFF),
        good: Color(hex: 0xA8FF8A), muted: Color(hex: 0xD6F3FF), tickerText: Color(hex: 0xFFE27A),
        text: .white, walletText: Color(hex: 0xFFE6A8), bubble: .white, bubbleText: Color(hex: 0x0E5A86)
    )

    static let stocks = SkinPalette(
        paper: .white, ink: Color(hex: 0x1D1D1F), card: .white,
        gold: Color(hex: 0xFFB020), cta: Color(hex: 0xE8382F), blue: Color(hex: 0x7B5CFF),
        good: Color(hex: 0x1AA260), muted: Color(hex: 0x8A8F98), tickerText: .white,
        bubble: Color(hex: 0xFFF4F4), bubbleText: Color(hex: 0xE8382F)
    )

    static let timeClock = SkinPalette(
        paper: Color(hex: 0xD9D3C3), ink: Color(hex: 0x3A3528), card: .white,
        gold: Color(hex: 0xFFB020), cta: Color(hex: 0x1458B8), blue: Color(hex: 0x3A7BFF),
        good: Color(hex: 0x2F6B1F), muted: Color(hex: 0x7B7462), tickerText: .white,
        text: Color(hex: 0x2A2A2A)
    )

    static let receipt = SkinPalette(
        paper: Color(hex: 0x4A4D52), ink: Color(hex: 0x1D1D1D), card: .white,
        gold: Color(hex: 0xFFD23F), cta: Color(hex: 0xFFD23F), blue: Color(hex: 0x3A7BFF),
        good: Color(hex: 0x1A9B4B), muted: Color(hex: 0x9EA3AA), tickerText: Color(hex: 0xFFD23F),
        ctaText: Color(hex: 0x1D1D1D), text: .white, panelText: Color(hex: 0x222222)
    )

    static let nightMarket = SkinPalette(
        paper: Color(hex: 0x2A1238), ink: Color(hex: 0x6B1F15), card: Color(hex: 0x3D1D50),
        gold: Color(hex: 0xFFCF3D), cta: Color(hex: 0xE8473D), blue: Color(hex: 0xA45BFF),
        good: Color(hex: 0x7DFF6B), muted: Color(hex: 0xA98BBD), tickerText: Color(hex: 0xFFE6A8),
        text: Color(hex: 0xFFE6A8), panelText: Color(hex: 0x6B1F15)
    )

    static let vending = SkinPalette(
        paper: Color(hex: 0xD8342F), ink: Color(hex: 0x8F1814), card: Color(hex: 0xFFF8D6),
        gold: Color(hex: 0xFFD23F), cta: Color(hex: 0xFFD23F), blue: Color(hex: 0x3A7BFF),
        good: Color(hex: 0x7DFF6B), muted: Color(hex: 0xF2B8B5), tickerText: Color(hex: 0xFFD23F),
        ctaText: Color(hex: 0x1D1D1D), text: .white, panelText: Color(hex: 0x222222)
    )

    static let stickies = SkinPalette(
        paper: Color(hex: 0xB9834B), ink: Color(hex: 0x3E2A14), card: Color(hex: 0xFFF176),
        gold: Color(hex: 0xFFF176), cta: Color(hex: 0xC5E1A5), blue: Color(hex: 0x42A5F5),
        good: Color(hex: 0x2E7D32), muted: Color(hex: 0x7A5A36), tickerText: .white,
        ctaText: Color(hex: 0x2B2B2B), text: .white, panelText: Color(hex: 0x2B2B2B),
        bubble: .white, bubbleText: Color(hex: 0x2B2B2B)
    )

    static let handheld = SkinPalette(
        paper: Color(hex: 0xC9C6BF), ink: Color(hex: 0x2B2B2B), card: Color(hex: 0x9BBC0F),
        gold: Color(hex: 0x9BBC0F), cta: Color(hex: 0x9B2257), blue: Color(hex: 0x2B2A8C),
        good: Color(hex: 0x306230), muted: Color(hex: 0x6F6E7A), tickerText: Color(hex: 0x9BBC0F),
        text: Color(hex: 0x2B2B2B), panelText: Color(hex: 0x0F380F),
        bubble: Color(hex: 0x9BBC0F), bubbleText: Color(hex: 0x0F380F)
    )

    static let sect = SkinPalette(
        paper: Color(hex: 0xEDE6D6), ink: Color(hex: 0x2B2620), card: Color(hex: 0xF6F0E2),
        gold: Color(hex: 0xC9A227), cta: Color(hex: 0x2B2620), blue: Color(hex: 0x4F8A65),
        good: Color(hex: 0x2F5D3A), muted: Color(hex: 0x8A8070), tickerText: Color(hex: 0xF3EBD8),
        ctaText: Color(hex: 0xF3EBD8), text: Color(hex: 0x2B2620)
    )

    static let woodenFish = SkinPalette(
        paper: Color(hex: 0x0E0B08), ink: Color(hex: 0x3A3020), card: Color(hex: 0x16120C),
        gold: Color(hex: 0xF2C14E), cta: Color(hex: 0x16120C), blue: Color(hex: 0xA45BFF),
        good: Color(hex: 0xF2C14E), muted: Color(hex: 0x8A7A5A), tickerText: Color(hex: 0xF2C14E),
        ctaText: Color(hex: 0xF2C14E), text: Color(hex: 0xE8DCC0),
        bubble: Color(hex: 0x16120C), bubbleText: Color(hex: 0xF2C14E)
    )

    static let checkup = SkinPalette(
        paper: Color(hex: 0xEEF3FA), ink: Color(hex: 0x1F2A3A), card: .white,
        gold: Color(hex: 0xFFB020), cta: Color(hex: 0x1E6FD9), blue: Color(hex: 0x1E6FD9),
        good: Color(hex: 0x22A06B), muted: Color(hex: 0x8A94A6), tickerText: .white,
        text: Color(hex: 0x1F2A3A)
    )

    static let cctv = SkinPalette(
        paper: Color(hex: 0x050A05), ink: Color(hex: 0x7DFF8A), card: Color(hex: 0x0A140A),
        gold: Color(hex: 0xFFD23F), cta: Color(hex: 0x7DFF8A), blue: Color(hex: 0x3BB24A),
        good: Color(hex: 0x7DFF8A), muted: Color(hex: 0x4F8A55), tickerText: Color(hex: 0x050A05),
        ctaText: Color(hex: 0x050A05), text: Color(hex: 0x7DFF8A),
        bubble: Color(hex: 0x0A140A), bubbleText: Color(hex: 0x7DFF8A)
    )

    static let exam = SkinPalette(
        paper: Color(hex: 0xFBF6EC), ink: Color(hex: 0x2B2B2B), card: .white,
        gold: Color(hex: 0xFFD23F), cta: Color(hex: 0x2B2B2B), blue: Color(hex: 0x3A7BFF),
        good: Color(hex: 0x2E7D32), muted: Color(hex: 0x9A8F80), tickerText: .white,
        text: Color(hex: 0x2B2B2B), bubble: .white, bubbleText: Color(hex: 0xD32F2F)
    )

    static let newspaper = SkinPalette(
        paper: Color(hex: 0xEFE8D8), ink: Color(hex: 0x1D1D1D), card: Color(hex: 0xEFE8D8),
        gold: Color(hex: 0xC8102E), cta: .white, blue: Color(hex: 0x1D1D1D),
        good: Color(hex: 0x1D1D1D), muted: Color(hex: 0x6B6355), tickerText: Color(hex: 0xEFE8D8),
        ctaText: Color(hex: 0x1D1D1D), text: Color(hex: 0x1D1D1D)
    )

    static let weather = SkinPalette(
        paper: Color(hex: 0x7FA6E3), ink: Color(hex: 0x1F3F7A), card: Color.white.opacity(0.18),
        gold: Color(hex: 0xFFD23F), cta: .white, blue: Color(hex: 0x2F6FD0),
        good: Color(hex: 0xB9F6CA), muted: Color(hex: 0xDCE8FA), tickerText: .white,
        ctaText: Color(hex: 0x2F6FD0), text: .white, bubble: .white, bubbleText: Color(hex: 0x2F6FD0)
    )

    static let badge = SkinPalette(
        paper: Color(hex: 0x2B3440), ink: Color(hex: 0x1B222B), card: Color(hex: 0x36414E),
        gold: Color(hex: 0xFFD23F), cta: Color(hex: 0x2FB65A), blue: Color(hex: 0x3A7BFF),
        good: Color(hex: 0x2FB65A), muted: Color(hex: 0xA9B4C2), tickerText: .white,
        text: .white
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
