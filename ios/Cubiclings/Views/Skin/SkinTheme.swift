import SwiftUI

/// Everything that makes one skin look like itself. Views never switch on `Skin` directly: they ask the
/// theme how to draw (panel, button, wallet, desk, focus bar) and which words to use.
struct SkinTheme {
    var palette: SkinPalette
    /// Body text.
    var text: SkinFont = .pixel
    /// Big numbers: the wallet, the focus timer.
    var numbers: SkinFont = .pixelDigits
    var background: SkinBackground = .solid
    var panel: PanelStyle = .chunky
    var button: ButtonKind = .chunky
    var wallet: WalletKind = .gold
    var desks: DeskKind = .cards
    var focusBar: FocusBarKind = .chunky
    /// The company notice ticker over the home screen.
    var ticker = false
    /// Scanlines over everything (CRT skins).
    var scanlines = false
    var words: SkinWords = SkinWords()

    func font(_ size: CGFloat, relativeTo style: Font.TextStyle = .body) -> Font { text.font(size, relativeTo: style) }
    func number(_ size: CGFloat) -> Font { numbers.font(size, relativeTo: .largeTitle) }
}

enum SkinFont {
    /// Fusion Pixel 12px.
    case pixel
    /// Press Start 2P (digits only; anything else falls back to the system font).
    case pixelDigits
    case system(Font.Weight, Font.Design)

    func font(_ size: CGFloat, relativeTo style: Font.TextStyle) -> Font {
        switch self {
        case .pixel: return Pixel.text(size, relativeTo: style)
        case .pixelDigits: return Pixel.digits(size * 0.88)
        case .system(let weight, let design): return .system(size: size, weight: weight, design: design)
        }
    }
}

/// What sits behind the whole home screen.
enum SkinBackground {
    case solid
    /// A desktop: solid colour with a faint dot grid.
    case dots
    /// A dark radial glow from the top.
    case glow(Color)
}

/// How a card (job market, work orders, job hop, tips) draws its frame and title.
enum PanelStyle {
    /// Thick ink outline with a hard drop shadow; title in the card.
    case chunky
    /// A grey bevelled window with a blue title bar; the title goes in the bar.
    case window
    /// A dark card with a glowing neon border.
    case neon(Color)

    var isWindow: Bool { if case .window = self { return true } else { return false } }
}

enum ButtonKind {
    /// Sits on an ink base and sinks when pressed.
    case chunky
    /// A grey bevelled push button.
    case bevel
    /// An outlined, glowing pill.
    case neon
}

enum WalletKind {
    /// Striped gold card with pixel digits, a mood sticker and a stamp.
    case gold
    /// A spreadsheet window: balance in cell A1.
    case spreadsheet
    /// An arcade scoreboard with a combo counter.
    case scoreboard
}

enum DeskKind {
    /// Cream desk cards over the tier's office, with level tags and speech bubbles.
    case cards
    /// Desktop icons with ".exe" names and tooltips, over a grid.
    case icons
    /// Coworkers glowing on a dark floor grid.
    case glow
}

enum FocusBarKind {
    /// Chunky segmented minutes and a big red button.
    case chunky
    /// A taskbar: Start-style clock-in button, minute buttons and a tray clock.
    case taskbar
    /// Neon minute pills and a gradient "insert coin" button.
    case neon
}

/// The words a skin swaps in. Nil means the default text.
struct SkinWords {
    /// Clock-in button.
    var clockIn: String?
    /// Job market card title.
    var jobMarket: String?
    /// Desk area title (skins that frame it as a window).
    var desks: String?
    /// The wallet's label.
    var wallet: String?
}

extension SkinTheme {
    static let arcade = SkinTheme(palette: .arcade, ticker: true)

    static var intranet: SkinTheme {
        SkinTheme(palette: .intranet, text: .pixel, numbers: .pixelDigits, background: .dots, panel: .window,
                  button: .bevel, wallet: .spreadsheet, desks: .icons, focusBar: .taskbar,
                  words: SkinWords(clockIn: L.t("Start grinding"), jobMarket: L.t("JobMarket.exe"),
                                   desks: L.t("Desks.exe"), wallet: L.t("Payroll.xls")))
    }

    static var neon: SkinTheme {
        SkinTheme(palette: .neon, background: .glow(Color(hex: 0x3B1F6E)), panel: .neon(Color(hex: 0xFFE14D)),
                  button: .neon, wallet: .scoreboard, desks: .glow, focusBar: .neon, scanlines: true,
                  words: SkinWords(clockIn: L.t("▶ INSERT COIN · Clock in"), wallet: L.t("CREDITS")))
    }
}

extension View {
    /// The skin's body font.
    func skinFont(_ size: CGFloat, relativeTo style: Font.TextStyle = .body) -> some View {
        modifier(SkinFontModifier(size: size, style: style, number: false))
    }

    /// The skin's number font.
    func skinNumber(_ size: CGFloat) -> some View {
        modifier(SkinFontModifier(size: size, style: .largeTitle, number: true))
    }
}

private struct SkinFontModifier: ViewModifier {
    @Environment(\.skin) private var skin
    let size: CGFloat
    let style: Font.TextStyle
    let number: Bool

    func body(content: Content) -> some View {
        content.font(number ? skin.theme.number(size) : skin.theme.font(size, relativeTo: style))
    }
}

/// The screen background of a skin.
struct SkinBackdrop: View {
    @Environment(\.skin) private var skin

    var body: some View {
        let p = skin.palette
        switch skin.theme.background {
        case .solid:
            p.paper
        case .dots:
            p.paper.overlay(
                Canvas { ctx, size in
                    var y: CGFloat = 0
                    while y < size.height {
                        var x: CGFloat = 0
                        while x < size.width {
                            ctx.fill(Path(CGRect(x: x, y: y, width: 1, height: 1)), with: .color(.white.opacity(0.12)))
                            x += 6
                        }
                        y += 6
                    }
                }
            )
        case .glow(let color):
            p.paper.overlay(
                RadialGradient(colors: [color, .clear], center: .top, startRadius: 0, endRadius: 520)
            )
        }
    }
}

/// CRT scanlines, drawn once.
struct Scanlines: View {
    var body: some View {
        Canvas { ctx, size in
            var y: CGFloat = 0
            while y < size.height {
                ctx.fill(Path(CGRect(x: 0, y: y, width: size.width, height: 1)), with: .color(.black.opacity(0.22)))
                y += 3
            }
        }
        .allowsHitTesting(false)
        .accessibilityHidden(true)
    }
}
