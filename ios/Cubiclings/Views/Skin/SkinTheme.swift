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
    /// Solid colour with a faint dot grid (a desktop, a plastic case).
    case dots(Color)
    /// A fish tank: water gradient, light rays, bubbles, weeds and sand at the bottom.
    case aquarium
    /// A night market: dark sky with a string of coloured bulbs across the top.
    case lanterns
    /// A cork board.
    case cork
    /// Rice paper with faint ink-wash mountains.
    case inkwash
    /// A light page under a coloured band at the top (a medical report).
    case header(Color)
    /// A top-to-bottom gradient (a weather app's sky).
    case gradient([Color])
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
    /// A plain rounded frame (any colours): bubbles, trading app cards, market signs.
    case flat(border: Color, fill: Color, radius: CGFloat = 12, line: CGFloat = 2)
    /// White thermal paper with a torn zigzag edge at the bottom.
    case paper
    /// A sticky note of this colour with a pin.
    case sticky(Color)
    /// A cream scroll with dark wooden rods top and bottom.
    case scroll

    var isWindow: Bool { if case .window = self { return true } else { return false } }
    var isChunky: Bool { if case .chunky = self { return true } else { return false } }
}

enum ButtonKind {
    /// Sits on an ink base and sinks when pressed.
    case chunky
    /// A grey bevelled push button.
    case bevel
    /// An outlined, glowing pill.
    case neon
    /// A flat rounded rectangle, like a trading app.
    case flat
    /// A capsule with a gold rim.
    case pill
    /// A big sticky note, slightly crooked.
    case sticky
    /// A solid ink block with cream serif text.
    case ink
}

enum WalletKind {
    /// Striped gold card with pixel digits, a mood sticker and a stamp.
    case gold
    /// A spreadsheet window: balance in cell A1.
    case spreadsheet
    /// An arcade scoreboard with a combo counter.
    case scoreboard
    /// A stock quote with a candlestick chart.
    case stock
    /// A time clock: a green LCD with the balance and the time.
    case lcd
    /// The top of a till receipt: shop name, totals and a barcode.
    case receipt
    /// A lantern sign and a gold lucky jar.
    case jar
    /// A vending machine's logo and green LED balance.
    case vending
    /// A sticky note with the balance and a TODO note beside it.
    case sticky
    /// A handheld console's green screen.
    case gameboy
    /// A cultivation sect's scroll: spirit stones, a realm and a red seal.
    case scroll
    /// Merit in big gold numbers at a cyber temple.
    case merit
    /// A medical report: a burnout gauge and a table of results.
    case checkup
    /// A CCTV console line: camera, time and the balance.
    case cctv
    /// An exam answer sheet: the balance filled in as bubbles.
    case answerSheet
    /// A newspaper masthead and an "extra" headline about the balance.
    case newspaper
    /// A weather app: the burnout "temperature" in huge type.
    case weather
    /// A staff badge on a lanyard, with the balance on the card.
    case badge
}

enum DeskKind {
    /// Cream desk cards over the tier's office, with level tags and speech bubbles.
    case cards
    /// Desktop icons with ".exe" names and tooltips, over a grid.
    case icons
    /// Coworkers glowing on a dark floor grid.
    case glow
    /// Coworkers swimming loose in the tank.
    case floating
    /// A stock portfolio: one row per coworker with their move today.
    case holdings
    /// Green-tinted figures on the time clock's LCD, with an attendance line.
    case lcd
    /// Receipt line items: coworker, job, rate.
    case lineItems
    /// Night-market stalls with striped awnings.
    case stalls
    /// Vending machine slots with price tags.
    case shelf
    /// Polaroids pinned to the board.
    case polaroids
    /// Green-tinted figures on a handheld's screen.
    case handheld
    /// Cultivators with a glowing aura and their realm.
    case immortals
    /// A big wooden fish that knocks itself, with coworkers sitting below.
    case woodenFish
    /// A ward: coworkers as patients in one row.
    case ward
    /// A night-vision camera with AI boxes around who's working and who's slacking.
    case cctv
    /// Multiple-choice questions, one coworker per question, graded in red.
    case multipleChoice
    /// A news photo and article columns.
    case columns
    /// Weather cards: hourly burnout, each desk's "feels like" and the week ahead.
    case forecast
    /// A row of small coworkers under the badge.
    case badgeRow
}

enum FocusBarKind {
    /// Chunky segmented minutes and a big red button.
    case chunky
    /// A taskbar: Start-style clock-in button, minute buttons and a tray clock.
    case taskbar
    /// Neon minute pills and a gradient "insert coin" button.
    case neon
    /// Round bubble minute buttons on sand.
    case round
    /// Flat segmented minutes and a red "buy" button; clocking out is "sell".
    case trading
    /// Plastic minute keys over a big round fingerprint button.
    case fingerprint
    /// Square keys and a big flat button (till, vending machine).
    case keys
    /// Outlined capsule minutes and a capsule button.
    case pills
    /// Minutes written on a taped paper strip, the chosen one circled in red.
    case circled
    /// A handheld's D-pad, A and B buttons.
    case gamepad
    /// Incense sticks for minutes: "one stick", "two sticks"…
    case incense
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
    /// Clock-out button.
    var clockOut: String?
}

extension SkinTheme {
    static let arcade = SkinTheme(palette: .arcade, ticker: true)

    static var intranet: SkinTheme {
        SkinTheme(palette: .intranet, text: .pixel, numbers: .pixelDigits, background: .dots(.white.opacity(0.12)), panel: .window,
                  button: .bevel, wallet: .spreadsheet, desks: .icons, focusBar: .taskbar,
                  words: SkinWords(clockIn: L.t("Start grinding"), jobMarket: L.t("JobMarket.exe"),
                                   desks: L.t("Desks.exe"), wallet: L.t("Payroll.xls")))
    }

    static var neon: SkinTheme {
        SkinTheme(palette: .neon, background: .glow(Color(hex: 0x3B1F6E)), panel: .neon(Color(hex: 0xFFE14D)),
                  button: .neon, wallet: .scoreboard, desks: .glow, focusBar: .neon, scanlines: true,
                  words: SkinWords(clockIn: L.t("▶ INSERT COIN · Clock in"), wallet: L.t("CREDITS")))
    }

    static var aquarium: SkinTheme {
        SkinTheme(palette: .aquarium, background: .aquarium,
                  panel: .flat(border: .white, fill: Color.white.opacity(0.22), radius: 20, line: 3),
                  button: .chunky, wallet: .gold, desks: .floating, focusBar: .round,
                  words: SkinWords(clockIn: L.t("Blow a bubble · Clock in"), jobMarket: L.t("New fish arrived"),
                                   wallet: L.t("Fish food")))
    }

    static var stocks: SkinTheme {
        SkinTheme(palette: .stocks, text: .system(.medium, .default), numbers: .system(.semibold, .monospaced),
                  panel: .flat(border: Color(hex: 0xF3B7B4), fill: Color(hex: 0xFFF4F4), radius: 8, line: 1.5),
                  button: .flat, wallet: .stock, desks: .holdings, focusBar: .trading,
                  words: SkinWords(clockIn: L.t("Buy (clock in)"), jobMarket: L.t("New listing"),
                                   wallet: L.t("Hustle index"), clockOut: L.t("Sell (clock out)")))
    }

    static var timeClock: SkinTheme {
        SkinTheme(palette: .timeClock, background: .dots(Color.black.opacity(0.08)), panel: .paper,
                  button: .chunky, wallet: .lcd, desks: .lcd, focusBar: .fingerprint,
                  words: SkinWords(clockIn: L.t("Press fingerprint to clock in"), jobMarket: L.t("Visitor log")))
    }

    static var receipt: SkinTheme {
        SkinTheme(palette: .receipt, text: .system(.regular, .monospaced), numbers: .system(.bold, .monospaced),
                  panel: .paper, button: .chunky, wallet: .receipt, desks: .lineItems, focusBar: .keys,
                  words: SkinWords(clockIn: L.t("Check out · Clock in"), jobMarket: L.t("Talent counter")))
    }

    static var nightMarket: SkinTheme {
        SkinTheme(palette: .nightMarket, background: .lanterns,
                  panel: .flat(border: Color(hex: 0xC8312B), fill: Color(hex: 0xFFF1D6), radius: 10, line: 3),
                  button: .pill, wallet: .jar, desks: .stalls, focusBar: .pills,
                  words: SkinWords(clockIn: L.t("Open the stall · Clock in"), jobMarket: L.t("Today's fortune draw"),
                                   wallet: L.t("Lucky jar")))
    }

    static var vending: SkinTheme {
        SkinTheme(palette: .vending, text: .system(.bold, .rounded), numbers: .system(.heavy, .monospaced),
                  panel: .flat(border: Color(hex: 0x8F1814), fill: Color(hex: 0xFFF8D6), radius: 8, line: 3),
                  button: .chunky, wallet: .vending, desks: .shelf, focusBar: .keys,
                  words: SkinWords(clockIn: L.t("Insert coin · Clock in"), jobMarket: L.t("New arrival")))
    }

    static var stickies: SkinTheme {
        SkinTheme(palette: .stickies, background: .cork, panel: .sticky(Color(hex: 0xFFF59D)), button: .sticky,
                  wallet: .sticky, desks: .polaroids, focusBar: .circled,
                  words: SkinWords(clockIn: L.t("Clock in!! ✍️"), jobMarket: L.t("Help wanted")))
    }

    static var handheld: SkinTheme {
        SkinTheme(palette: .handheld,
                  panel: .flat(border: Color(hex: 0x0F380F), fill: Color(hex: 0x9BBC0F), radius: 2, line: 3),
                  button: .chunky, wallet: .gameboy, desks: .handheld, focusBar: .gamepad,
                  words: SkinWords(jobMarket: L.t("A wild coworker appeared!")))
    }

    static var sect: SkinTheme {
        SkinTheme(palette: .sect, text: .system(.regular, .serif), numbers: .system(.bold, .serif), background: .inkwash,
                  panel: .scroll, button: .ink, wallet: .scroll, desks: .immortals, focusBar: .incense,
                  words: SkinWords(clockIn: L.t("Meditate (clock in)"), jobMarket: L.t("A wanderer seeks the sect"),
                                   clockOut: L.t("Leave seclusion")))
    }

    static var woodenFish: SkinTheme {
        SkinTheme(palette: .woodenFish, text: .system(.regular, .serif), numbers: .system(.bold, .serif),
                  background: .glow(Color(hex: 0x2A1E0C)),
                  panel: .flat(border: Color(hex: 0x3A3020), fill: Color(hex: 0x16120C), radius: 0, line: 1),
                  button: .pill, wallet: .merit, desks: .woodenFish, focusBar: .pills,
                  words: SkinWords(clockIn: L.t("Knock the fish · Clock in"), jobMarket: L.t("A destined visitor")))
    }

    static var checkup: SkinTheme {
        SkinTheme(palette: .checkup, text: .system(.medium, .default), numbers: .system(.bold, .rounded),
                  background: .header(Color(hex: 0x1E6FD9)),
                  panel: .flat(border: .clear, fill: .white, radius: 12, line: 0),
                  button: .flat, wallet: .checkup, desks: .ward, focusBar: .trading,
                  words: SkinWords(clockIn: L.t("Prescription: clock in"), jobMarket: L.t("Registration desk"),
                                   clockOut: L.t("Discharge (clock out)")))
    }

    static var cctv: SkinTheme {
        SkinTheme(palette: .cctv,
                  panel: .flat(border: Color(hex: 0x7DFF8A).opacity(0.5), fill: Color(hex: 0x0A140A), radius: 0, line: 1.5),
                  button: .flat, wallet: .cctv, desks: .cctv, focusBar: .trading, scanlines: true,
                  words: SkinWords(clockIn: L.t("● Start supervising"), jobMarket: L.t("Door camera: visitor")))
    }

    static var exam: SkinTheme {
        SkinTheme(palette: .exam, text: .system(.medium, .default), numbers: .system(.bold, .monospaced),
                  panel: .flat(border: Color(hex: 0xD32F2F), fill: .white, radius: 0, line: 2),
                  button: .flat, wallet: .answerSheet, desks: .multipleChoice, focusBar: .trading,
                  words: SkinWords(clockIn: L.t("✏ Start the exam (clock in)"), jobMarket: L.t("Make-up exam: new candidate"),
                                   clockOut: L.t("Hand in (clock out)")))
    }

    static var newspaper: SkinTheme {
        SkinTheme(palette: .newspaper, text: .system(.regular, .serif), numbers: .system(.black, .serif),
                  panel: .flat(border: Color(hex: 0x1D1D1D), fill: Color(hex: 0xEFE8D8), radius: 0, line: 2),
                  button: .ink, wallet: .newspaper, desks: .columns, focusBar: .chunky,
                  words: SkinWords(clockIn: L.t("📰 Today's edition (clock in)"), jobMarket: L.t("Classifieds: help wanted")))
    }

    static var weather: SkinTheme {
        SkinTheme(palette: .weather, text: .system(.medium, .rounded), numbers: .system(.semibold, .rounded),
                  background: .gradient([Color(hex: 0x3C6FC9), Color(hex: 0x6E9BE0), Color(hex: 0x9DBDEB)]),
                  panel: .flat(border: Color.white.opacity(0.25), fill: Color.white.opacity(0.18), radius: 16, line: 1),
                  button: .flat, wallet: .weather, desks: .forecast, focusBar: .trading,
                  words: SkinWords(clockIn: L.t("☂ Take an umbrella (clock in)"), jobMarket: L.t("⚠ Weather alert: visitor")))
    }

    static var badge: SkinTheme {
        SkinTheme(palette: .badge, text: .system(.medium, .default), numbers: .system(.bold, .monospaced),
                  panel: .flat(border: .clear, fill: Color(hex: 0x36414E), radius: 10, line: 0),
                  button: .flat, wallet: .badge, desks: .badgeRow, focusBar: .trading,
                  words: SkinWords(clockIn: L.t("“Beep” · Swipe to clock in"), jobMarket: L.t("Visitor badge request")))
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
        case .dots(let dot):
            p.paper.overlay(
                Canvas { ctx, size in
                    var y: CGFloat = 0
                    while y < size.height {
                        var x: CGFloat = 0
                        while x < size.width {
                            ctx.fill(Path(CGRect(x: x, y: y, width: 1, height: 1)), with: .color(dot))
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
        case .aquarium:
            AquariumBackdrop()
        case .lanterns:
            LanternBackdrop()
        case .cork:
            Color(hex: 0xB9834B).overlay(
                Canvas { ctx, size in
                    var rng = SplitMix(seed: 42)
                    for _ in 0..<Int(size.width * size.height / 90) {
                        let x = CGFloat(rng.next() % UInt64(max(1, size.width)))
                        let y = CGFloat(rng.next() % UInt64(max(1, size.height)))
                        let dark = rng.next() % 2 == 0
                        ctx.fill(Path(CGRect(x: x, y: y, width: 2, height: 2)),
                                 with: .color(dark ? Color(hex: 0x8C5A2B).opacity(0.6) : Color(hex: 0xD9A56B).opacity(0.5)))
                    }
                }
            )
        case .inkwash:
            p.paper.overlay(alignment: .top) {
                Canvas { ctx, size in
                    for (left, peak, width, alpha) in [(-0.1, 0.13, 0.55, 0.22), (0.45, 0.2, 0.7, 0.16), (0.2, 0.26, 0.5, 0.1)] {
                        var hill = Path()
                        let base = size.height * 0.36
                        hill.move(to: CGPoint(x: size.width * left, y: base))
                        hill.addLine(to: CGPoint(x: size.width * (left + width / 2), y: size.height * peak))
                        hill.addLine(to: CGPoint(x: size.width * (left + width), y: base))
                        hill.closeSubpath()
                        ctx.fill(hill, with: .linearGradient(Gradient(colors: [Color(hex: 0x4A4A44).opacity(alpha), .clear]),
                                                             startPoint: CGPoint(x: 0, y: size.height * peak),
                                                             endPoint: CGPoint(x: 0, y: base)))
                    }
                }
            }
        case .header(let band):
            p.paper.overlay(alignment: .top) {
                band.frame(height: 210)
            }
        case .gradient(let colors):
            LinearGradient(colors: colors, startPoint: .top, endPoint: .bottom)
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

/// Water from light to deep blue, two light rays, a few bubbles, weeds and sand at the bottom. Drawn once.
struct AquariumBackdrop: View {
    var body: some View {
        LinearGradient(stops: [.init(color: Color(hex: 0x5FD3E6), location: 0),
                               .init(color: Color(hex: 0x1F8FB8), location: 0.45),
                               .init(color: Color(hex: 0x0E5A86), location: 1)],
                       startPoint: .top, endPoint: .bottom)
            .overlay {
                Canvas { ctx, size in
                    for (x, alpha) in [(0.15, 0.3), (0.58, 0.18)] {
                        var ray = Path()
                        let left = size.width * x
                        ray.move(to: CGPoint(x: left, y: 0))
                        ray.addLine(to: CGPoint(x: left + 60, y: 0))
                        ray.addLine(to: CGPoint(x: left - 140, y: size.height * 0.8))
                        ray.addLine(to: CGPoint(x: left - 200, y: size.height * 0.8))
                        ray.closeSubpath()
                        ctx.fill(ray, with: .linearGradient(Gradient(colors: [.white.opacity(alpha), .clear]),
                                                            startPoint: .zero, endPoint: CGPoint(x: 0, y: size.height * 0.8)))
                    }
                    let bubbles: [(CGFloat, CGFloat, CGFloat)] = [(0.1, 0.32, 10), (0.24, 0.27, 14), (0.8, 0.22, 8), (0.88, 0.3, 12),
                                                                   (0.52, 0.17, 6), (0.16, 0.5, 9), (0.7, 0.5, 7), (0.93, 0.62, 10)]
                    for (x, y, d) in bubbles {
                        let r = CGRect(x: size.width * x, y: size.height * y, width: d, height: d)
                        ctx.stroke(Path(ellipseIn: r), with: .color(.white.opacity(0.7)), lineWidth: 2)
                    }
                    let floor = size.height - 110
                    for (x, h) in [(14.0, 110.0), (30.0, 70.0), (size.width - 36, 90.0), (size.width - 22, 56.0)] {
                        let weed = Path(roundedRect: CGRect(x: x, y: floor - h, width: 12, height: h + 20), cornerRadius: 6)
                        ctx.fill(weed, with: .color(Color(hex: 0x2FAE5B)))
                    }
                    ctx.fill(Path(CGRect(x: 0, y: floor, width: size.width, height: size.height - floor)),
                             with: .color(Color(hex: 0xE9C98B)))
                    ctx.fill(Path(CGRect(x: 0, y: floor, width: size.width, height: 4)), with: .color(Color(hex: 0xC9A464)))
                }
            }
            .allowsHitTesting(false)
            .accessibilityHidden(true)
    }
}

/// A dark purple night sky with a few faint stars. Drawn once. (The bulbs hang on the jar wallet.)
struct LanternBackdrop: View {
    var body: some View {
        Color(hex: 0x2A1238)
            .overlay {
                Canvas { ctx, size in
                    let stars: [(CGFloat, CGFloat)] = [(0.08, 0.04), (0.3, 0.09), (0.62, 0.03), (0.86, 0.1), (0.5, 0.6),
                                                       (0.12, 0.7), (0.9, 0.55), (0.72, 0.8)]
                    for (x, y) in stars {
                        ctx.fill(Path(CGRect(x: size.width * x, y: size.height * y, width: 2, height: 2)),
                                 with: .color(Color(hex: 0xFFE6A8).opacity(0.35)))
                    }
                }
            }
            .allowsHitTesting(false)
            .accessibilityHidden(true)
    }
}

/// A sagging string of coloured bulbs.
struct BulbString: View {
    static let bulbs: [Color] = [Color(hex: 0xFF5D5D), Color(hex: 0xFFD23F), Color(hex: 0x7DFF6B),
                                 Color(hex: 0x5EC8FF), Color(hex: 0xFF8AD8)]

    var body: some View {
        Canvas { ctx, size in
            let count = 14
            var wire = Path()
            for i in 0...count {
                let x = size.width * CGFloat(i) / CGFloat(count)
                let y = 4 + sin(CGFloat(i) / CGFloat(count) * .pi) * 14
                if i == 0 { wire.move(to: CGPoint(x: x, y: y)) } else { wire.addLine(to: CGPoint(x: x, y: y)) }
            }
            ctx.stroke(wire, with: .color(Color(hex: 0x6B4A2A)), lineWidth: 2)
            for i in 0..<count {
                let x = size.width * (CGFloat(i) + 0.5) / CGFloat(count)
                let y = 4 + sin((CGFloat(i) + 0.5) / CGFloat(count) * .pi) * 14
                let color = Self.bulbs[i % Self.bulbs.count]
                let bulb = CGRect(x: x - 5, y: y, width: 10, height: 13)
                ctx.fill(Path(ellipseIn: bulb.insetBy(dx: -5, dy: -5)), with: .color(color.opacity(0.25)))
                ctx.fill(Path(ellipseIn: bulb), with: .color(color))
            }
        }
        .frame(height: 36)
        .allowsHitTesting(false)
        .accessibilityHidden(true)
    }
}
