import SwiftUI

/// The top of the home screen: company, the header buttons and the wallet, drawn the current skin's way.
struct HeaderView: View {
    @EnvironmentObject private var store: OfficeStore
    @Environment(\.skin) private var skin
    @State private var showingSettings = false
    @State private var showingRoster = false

    var body: some View {
        let actions = HeaderActions(roster: { showingRoster = true }, payslip: { store.showingPayslip = true },
                                    settings: { showingSettings = true })
        Group {
            switch skin.theme.wallet {
            case .gold: GoldWallet(actions: actions)
            case .spreadsheet: SpreadsheetWallet(actions: actions)
            case .scoreboard: ScoreboardWallet(actions: actions)
            case .stock: StockWallet(actions: actions)
            case .lcd: TimeClockWallet(actions: actions)
            case .receipt: ReceiptWallet(actions: actions)
            case .jar: JarWallet(actions: actions)
            case .vending: VendingWallet(actions: actions)
            case .sticky: StickyWallet(actions: actions)
            case .gameboy: HandheldWallet(actions: actions)
            case .scroll: SectWallet(actions: actions)
            case .merit: MeritWallet(actions: actions)
            case .checkup: CheckupWallet(actions: actions)
            case .cctv: CCTVWallet(actions: actions)
            case .answerSheet: AnswerSheetWallet(actions: actions)
            case .newspaper: NewspaperWallet(actions: actions)
            case .weather: WeatherWallet(actions: actions)
            case .badge: BadgeWallet(actions: actions)
            }
        }
        .sheet(isPresented: $showingSettings) { SettingsView() }
        .sheet(isPresented: $showingRoster) { RosterView() }
    }
}

/// What the header buttons do. Every wallet shows the same four (roster and payslip only after the tutorial).
struct HeaderActions {
    let roster: () -> Void
    let payslip: () -> Void
    let settings: () -> Void
}

/// The roster, payslip, skin shop and settings buttons, in the current skin's style.
struct HeaderButtons: View {
    @EnvironmentObject private var store: OfficeStore
    @EnvironmentObject private var skins: SkinManager
    @Environment(\.skin) private var skin
    let actions: HeaderActions

    var body: some View {
        HStack(spacing: 8) {
            if store.supporter { Text(verbatim: "♥").foregroundStyle(skin.palette.cta) }
            if store.tutorial == .done {
                button("person.3.fill", action: actions.roster).accessibilityLabel(L.t("Roster"))
                button("doc.text.fill", action: actions.payslip)
                    .accessibilityLabel(L.t("Today's payslip"))
                    .accessibilityIdentifier("openPayslip")
                button("paintpalette.fill") { skins.showingShop = true }
                    .accessibilityLabel(L.t("Skins"))
                    .accessibilityIdentifier("openSkins")
            }
            button("gearshape.fill", action: actions.settings).accessibilityLabel(L.t("Settings"))
        }
    }

    private func button(_ symbol: String, action: @escaping () -> Void) -> some View {
        let p = skin.palette
        return Button(action: action) {
            Group {
                switch skin.theme.button {
                case .chunky:
                    Image(systemName: symbol)
                        .font(.system(size: 13, weight: .bold))
                        .foregroundStyle(p.ink)
                        .frame(width: 30, height: 30)
                        .background(RoundedRectangle(cornerRadius: 5).fill(.white))
                        .overlay(RoundedRectangle(cornerRadius: 5).strokeBorder(p.ink, lineWidth: 2.5))
                        .background(RoundedRectangle(cornerRadius: 5).fill(p.ink).offset(x: 2, y: 2))
                case .bevel:
                    Image(systemName: symbol)
                        .font(.system(size: 12, weight: .bold))
                        .foregroundStyle(.black)
                        .frame(width: 28, height: 24)
                        .bevel(raised: true)
                case .neon:
                    Image(systemName: symbol)
                        .font(.system(size: 16, weight: .bold))
                        .neonText(p.ink)
                        .frame(width: 30, height: 30)
                case .flat, .pill, .sticky, .ink:
                    Image(systemName: symbol)
                        .font(.system(size: 14, weight: .semibold))
                        .foregroundStyle(p.walletText ?? p.body)
                        .opacity(0.8)
                        .frame(width: 30, height: 30)
                }
            }
        }
        .buttonStyle(.plain)
    }
}

/// The balance with its accessibility label and a rolling-digit transition.
struct WalletNumber: View {
    @EnvironmentObject private var store: OfficeStore
    var size: CGFloat = 30

    var body: some View {
        Text(L.coins(store.wallet))
            .skinNumber(size)
            .lineLimit(1)
            .minimumScaleFactor(0.5)
            .accessibilityLabel(L.t("\(L.coins(store.wallet)) coins"))
            .contentTransition(.numericText())
            .animation(.default, value: Int(store.wallet))
    }
}

/// "Today 312" and the current per-minute rate.
struct WalletRates: View {
    @EnvironmentObject private var store: OfficeStore

    var body: some View {
        HStack {
            Text(L.t("Today") + " " + L.coins(store.today))
            Spacer()
            Text(store.focusing
                 ? L.t("\(L.coins(store.focusRate))/min while focused")
                 : L.t("\(L.coins(store.idleRate))/min while away"))
        }
        .skinFont(13, relativeTo: .footnote)
    }
}

// MARK: - A · gold card

/// The gold wallet card: company, the header buttons, the balance in big pixel digits, a "+rate" that pops
/// up every few ticks, today's pay and the current rate, plus a mood sticker and a stamp.
struct GoldWallet: View {
    @EnvironmentObject private var store: OfficeStore
    @Environment(\.skin) private var skin
    let actions: HeaderActions

    var body: some View {
        let p = skin.palette
        VStack(alignment: .leading, spacing: 8) {
            HStack(spacing: 8) {
                Text(verbatim: store.company.name + " · Lv\(store.company.index + 1)")
                    .skinFont(16, relativeTo: .headline)
                    .lineLimit(1)
                    .minimumScaleFactor(0.7)
                Spacer()
                HeaderButtons(actions: actions)
            }
            HStack(alignment: .center, spacing: 10) {
                CoinBadge(size: 34)
                WalletNumber(size: 30).shadow(color: .white, radius: 0, x: 3, y: 3)
                RateFloater(tick: store.revision)
                Spacer(minLength: 0)
            }
            WalletRates()
        }
        .padding(.horizontal, 14)
        .padding(.top, 14)
        .padding(.bottom, 12)
        .foregroundStyle(p.walletText ?? p.body)
        .background(GoldStripes())
        .chunky(fill: p.gold)
        .overlay(alignment: .topTrailing) {
            Text(verbatim: Memes.mood(focusing: store.focusing))
                .skinFont(12, relativeTo: .caption2)
                .foregroundStyle(p.ink)
                .padding(.horizontal, 10)
                .padding(.vertical, 2)
                .background(Capsule().fill(.white))
                .overlay(Capsule().strokeBorder(p.ink, lineWidth: 2.5))
                .offset(x: -16, y: -13)
                .accessibilityHidden(true)
        }
        .overlay(alignment: .bottom) {
            RubberStamp(text: Memes.stamp).offset(x: -20, y: 6)
        }
    }
}

/// Diagonal light stripes across the wallet card.
private struct GoldStripes: View {
    var body: some View {
        Canvas { ctx, size in
            var x: CGFloat = -size.height
            while x < size.width {
                var path = Path()
                path.move(to: CGPoint(x: x, y: size.height))
                path.addLine(to: CGPoint(x: x + size.height, y: 0))
                path.addLine(to: CGPoint(x: x + size.height + 10, y: 0))
                path.addLine(to: CGPoint(x: x + 10, y: size.height))
                ctx.fill(path, with: .color(.white.opacity(0.18)))
                x += 20
            }
        }
        .accessibilityHidden(true)
    }
}

/// A pixel coin.
struct CoinBadge: View {
    @Environment(\.skin) private var skin
    var size: CGFloat = 34

    var body: some View {
        Circle()
            .fill(Color(hex: 0xFFE27A))
            .overlay(Circle().inset(by: size * 0.12).stroke(Color(hex: 0xE0A400), lineWidth: size * 0.08))
            .overlay(Text(verbatim: "¥").font(.system(size: size * 0.42, weight: .black, design: .monospaced))
                .foregroundStyle(Color(hex: 0xA26B00)))
            .overlay(Circle().strokeBorder(skin.palette.ink, lineWidth: 3))
            .frame(width: size, height: size)
            .accessibilityHidden(true)
    }
}

/// "+13.8" that floats up and fades every few ticks: what the current per-minute rate adds.
struct RateFloater: View {
    @EnvironmentObject private var store: OfficeStore
    @Environment(\.skin) private var skin
    @Environment(\.accessibilityReduceMotion) private var reduceMotion
    let tick: Int
    var size: CGFloat = 12
    @State private var rise = false

    var body: some View {
        let rate = store.focusing ? store.focusRate : store.idleRate
        Text(verbatim: "+" + L.coins(rate))
            .skinNumber(size)
            .foregroundStyle(skin.palette.good)
            .shadow(color: .white.opacity(skin.theme.wallet == .gold ? 1 : 0), radius: 0, x: 2, y: 2)
            .rotationEffect(.degrees(-6))
            .offset(y: reduceMotion ? -8 : (rise ? -22 : 0))
            .opacity(reduceMotion ? 1 : (rise ? 0 : 1))
            .onChange(of: tick / 3) { _, _ in
                guard !reduceMotion else { return }
                rise = false
                withAnimation(.easeOut(duration: 0.9)) { rise = true }
            }
            .accessibilityHidden(true)
    }
}

// MARK: - B · spreadsheet

/// The wallet as a spreadsheet window: menu bar (the header buttons), the balance selected in A1,
/// today's pay and the rate in the rows below, and a status bar.
struct SpreadsheetWallet: View {
    @EnvironmentObject private var store: OfficeStore
    @Environment(\.skin) private var skin
    let actions: HeaderActions

    var body: some View {
        VStack(spacing: 0) {
            WindowTitleBar(title: "📊 " + (skin.theme.words.wallet ?? "") + " - " + store.company.name)
            HStack {
                Text(L.t("File")).underline()
                Text(L.t("Edit")).underline()
                Text(L.t("Help (none)")).underline()
                Spacer()
                HeaderButtons(actions: actions)
            }
            .skinFont(13, relativeTo: .caption)
            .foregroundStyle(.black)
            .padding(.horizontal, 6)
            .padding(.vertical, 3)
            Grid(horizontalSpacing: 0, verticalSpacing: 0) {
                GridRow {
                    cell("", header: true).frame(width: 28)
                    cell("A", header: true)
                    cell("B", header: true)
                }
                GridRow {
                    cell("1", header: true).frame(width: 28)
                    HStack(spacing: 8) {
                        CoinBadge(size: 26)
                        WalletNumber(size: 26).foregroundStyle(skin.palette.blue)
                        RateFloater(tick: store.revision, size: 10)
                        Spacer(minLength: 0)
                    }
                    .padding(.horizontal, 6)
                    .frame(height: 46)
                    .background(.white)
                    .overlay(Rectangle().strokeBorder(.black, lineWidth: 3))
                    .gridCellColumns(2)
                }
                GridRow {
                    cell("2", header: true).frame(width: 28)
                    cell(L.t("Today"))
                    cell("+" + L.coins(store.today), value: true)
                }
                GridRow {
                    cell("3", header: true).frame(width: 28)
                    cell(store.focusing ? L.t("Focus rate") : L.t("Away rate"))
                    cell("=" + L.coins(store.focusing ? store.focusRate : store.idleRate) + L.t("/min"), value: true)
                }
            }
            .bevel(raised: false, fill: .white)
            .padding(.horizontal, 3)
            HStack(spacing: 3) {
                Text(L.t("Ready")).frame(maxWidth: .infinity, alignment: .leading).padding(.horizontal, 4).bevel(raised: false)
                Text(verbatim: Memes.mood(focusing: store.focusing)).lineLimit(1)
                    .frame(maxWidth: .infinity, alignment: .leading).padding(.horizontal, 4).bevel(raised: false)
            }
            .skinFont(12, relativeTo: .caption2)
            .foregroundStyle(.black)
            .padding(3)
        }
        .bevel(raised: true)
    }

    private func cell(_ text: String, header: Bool = false, value: Bool = false) -> some View {
        Text(verbatim: text)
            .skinFont(13, relativeTo: .caption)
            .foregroundStyle(value ? skin.palette.good : (header ? Color(hex: 0x333333) : .black))
            .lineLimit(1)
            .minimumScaleFactor(0.7)
            .frame(maxWidth: .infinity, minHeight: 26, alignment: header ? .center : (value ? .trailing : .leading))
            .padding(.horizontal, header ? 0 : 6)
            .background(header ? Color(hex: 0xC3C3C3) : .white)
            .overlay(Rectangle().strokeBorder(header ? Color(hex: 0x808080) : Color(hex: 0xC3C3C3), lineWidth: 1))
    }
}

// MARK: - C · scoreboard

/// The wallet as an arcade scoreboard: CREDITS in glowing LED digits and a KPI combo counter.
struct ScoreboardWallet: View {
    @EnvironmentObject private var store: OfficeStore
    @Environment(\.skin) private var skin
    let actions: HeaderActions

    private var combo: Int { max(1, store.sessionsToday) }

    var body: some View {
        let p = skin.palette
        VStack(alignment: .leading, spacing: 10) {
            HStack {
                Text(verbatim: store.company.name + " · " + Self.clock())
                    .skinFont(15, relativeTo: .headline)
                    .neonText(p.blue)
                    .lineLimit(1)
                Spacer()
                HeaderButtons(actions: actions)
            }
            VStack(alignment: .leading, spacing: 6) {
                HStack(alignment: .top) {
                    Text(verbatim: (skin.theme.words.wallet ?? "") + " · " + L.t("Wallet"))
                        .skinFont(11, relativeTo: .caption2)
                        .neonText(p.ink)
                    Spacer()
                    Text(verbatim: "KPI COMBO ×\(combo) 🔥")
                        .skinNumber(9)
                        .neonText(p.good)
                        .rotationEffect(.degrees(4))
                }
                HStack(alignment: .lastTextBaseline, spacing: 8) {
                    WalletNumber(size: 34)
                        .foregroundStyle(p.gold)
                        .shadow(color: Color(hex: 0xFF9D00), radius: 8)
                    RateFloater(tick: store.revision, size: 11)
                }
                WalletRates().foregroundStyle(p.muted)
            }
            .padding(12)
            .neonFrame(color: p.ink, fill: p.card.opacity(0.7))
        }
    }

    private static func clock() -> String {
        let f = DateFormatter()
        f.dateFormat = "HH:mm"
        return f.string(from: Date())
    }
}
