import SwiftUI

// Wallets for the third batch of skins: sticky notes, a handheld console, a cultivation sect's scroll,
// a cyber temple's merit counter, a burnout checkup report and a CCTV console.

@MainActor private func rateText(_ store: OfficeStore) -> String {
    L.coins(store.focusing ? store.focusRate : store.idleRate) + L.t("/min")
}

// MARK: - 07 · sticky notes

/// The balance on a yellow sticky note, with a blue TODO note pinned beside it.
struct StickyWallet: View {
    @EnvironmentObject private var store: OfficeStore
    let actions: HeaderActions

    var body: some View {
        VStack(alignment: .trailing, spacing: 10) {
            HeaderButtons(actions: actions)
            HStack(alignment: .top, spacing: 12) {
                VStack(alignment: .leading, spacing: 6) {
                    Text(L.t("\(store.company.name) piggy bank")).skinFont(16).lineLimit(1).minimumScaleFactor(0.7)
                    HStack(spacing: 2) {
                        Text(verbatim: "¥").skinNumber(24)
                        WalletNumber(size: 30)
                    }
                    .foregroundStyle(Color(hex: 0xC62828))
                    Text(L.t("Today +\(L.coins(store.today)) ✓ · \(rateText(store))")).skinFont(13)
                }
                .padding(12)
                .padding(.top, 6)
                .frame(maxWidth: .infinity, alignment: .leading)
                .stickyNote(Color(hex: 0xFFF176))
                .rotationEffect(.degrees(-2))
                VStack(alignment: .leading, spacing: 4) {
                    Text(verbatim: "TODO").skinFont(12)
                    Text(L.t("☐ Clock in")).skinFont(13)
                    Text(L.t("☐ Look busy")).skinFont(13)
                    Text(L.t("Go home")).skinFont(13).strikethrough()
                }
                .padding(10)
                .padding(.top, 10)
                .frame(width: 112, alignment: .leading)
                .background(Rectangle().fill(Color(hex: 0x8FD3F4)).shadow(color: .black.opacity(0.3), radius: 3, x: 1, y: 3))
                .overlay(alignment: .top) {
                    Rectangle().fill(Color.white.opacity(0.55)).frame(width: 50, height: 14).offset(y: -6)
                }
                .rotationEffect(.degrees(3))
            }
            .foregroundStyle(Color(hex: 0x2B2B2B))
        }
    }
}

// MARK: - 08 · handheld console

/// The wallet on a handheld console's green screen, inside the grey bezel.
struct HandheldWallet: View {
    @EnvironmentObject private var store: OfficeStore
    let actions: HeaderActions

    var body: some View {
        VStack(alignment: .leading, spacing: 6) {
            HStack(spacing: 6) {
                Circle().fill(Color(hex: 0xE2372A)).frame(width: 7, height: 7)
                Text(verbatim: "BATTERY").skinNumber(7).foregroundStyle(Color(hex: 0xC9C6D6))
                Spacer()
                HeaderButtons(actions: actions)
            }
            VStack(alignment: .leading, spacing: 8) {
                Text(verbatim: store.company.name + "  LV\(store.company.index + 1)").skinFont(14)
                HStack(alignment: .lastTextBaseline, spacing: 2) {
                    WalletNumber(size: 30)
                    Text(verbatim: "G").skinNumber(14)
                    RateFloater(tick: store.revision, size: 10)
                }
                Text(verbatim: "+" + L.coins(store.today) + " TODAY").skinNumber(10)
            }
            .foregroundStyle(Handheld.dark)
            .padding(12)
            .frame(maxWidth: .infinity, alignment: .leading)
            .background(Handheld.screen)
        }
        .padding(12)
        .background(UnevenRoundedRectangle(topLeadingRadius: 10, bottomLeadingRadius: 10, bottomTrailingRadius: 36,
                                           topTrailingRadius: 10).fill(Handheld.bezel))
    }
}

/// The handheld's four-shade green.
enum Handheld {
    static let screen = Color(hex: 0x9BBC0F)
    static let dark = Color(hex: 0x0F380F)
    static let mid = Color(hex: 0x306230)
    static let bezel = Color(hex: 0x6F6E7A)
}

// MARK: - 09 · cultivation sect

/// The sect's name in big brush-like type, the balance as spirit stones in a framed box, and a red seal.
struct SectWallet: View {
    @EnvironmentObject private var store: OfficeStore
    @Environment(\.skin) private var skin
    let actions: HeaderActions

    static func realm(_ tier: Int) -> String {
        [L.t("Qi refining"), L.t("Foundation"), L.t("Golden core"), L.t("Nascent soul"), L.t("Ascension")][min(4, max(0, tier))]
    }

    var body: some View {
        let p = skin.palette
        VStack(spacing: 6) {
            HStack {
                Spacer()
                HeaderButtons(actions: actions)
            }
            Text(L.t("\(store.company.name) Sect")).skinFont(34, relativeTo: .largeTitle).lineLimit(1).minimumScaleFactor(0.6)
            Text(L.t("Office cultivation · \(Self.realm(store.company.index)) stage, level \(store.company.index + 1)"))
                .skinFont(13)
                .tracking(2)
            VStack(spacing: 6) {
                Text(L.t("Spirit stones")).skinFont(13).tracking(4)
                Text(verbatim: L.pick(L.coins(store.wallet), ChineseNumber.text(Int(store.wallet))))
                    .skinFont(30, relativeTo: .largeTitle)
                    .foregroundStyle(Color(hex: 0x2F5D3A))
                    .lineLimit(1)
                    .minimumScaleFactor(0.4)
                    .contentTransition(.numericText())
                    .accessibilityLabel(L.t("\(L.coins(store.wallet)) coins"))
                Text(L.t("Absorbed today \(L.coins(store.today)) · seclusion \(rateText(store))"))
                    .skinFont(12)
                    .foregroundStyle(p.muted)
            }
            .padding(.vertical, 14)
            .padding(.horizontal, 10)
            .frame(maxWidth: .infinity)
            .background(Color(hex: 0xC9C2B0).opacity(0.45))
            .overlay(Rectangle().strokeBorder(p.ink, lineWidth: 1.5))
            .overlay(alignment: .topLeading) { cornerBox.offset(x: -6, y: -6) }
            .overlay(alignment: .bottomTrailing) { cornerBox.offset(x: 6, y: 6) }
            .overlay(alignment: .topTrailing) {
                Text(L.t("Dao heart steady"))
                    .skinFont(15)
                    .multilineTextAlignment(.center)
                    .frame(width: 58, height: 58)
                    .foregroundStyle(.white)
                    .background(RoundedRectangle(cornerRadius: 6).fill(Color(hex: 0xC62828)))
                    .rotationEffect(.degrees(-8))
                    .offset(x: 6, y: -22)
                    .accessibilityHidden(true)
            }
            .padding(.top, 10)
        }
    }

    private var cornerBox: some View {
        Rectangle().fill(skin.palette.paper).frame(width: 12, height: 12)
            .overlay(Rectangle().strokeBorder(skin.palette.ink, lineWidth: 1.5))
    }
}

/// Writes a whole number in Chinese numerals: 1784 → 一千七百八十四.
enum ChineseNumber {
    private static let digits = ["零", "一", "二", "三", "四", "五", "六", "七", "八", "九"]
    private static let units = ["", "十", "百", "千"]

    static func text(_ n: Int) -> String {
        guard n > 0 else { return "零" }
        if n >= 100_000_000 { return text(n / 100_000_000) + "億" + rest(n % 100_000_000, 10_000_000) }
        if n >= 10_000 { return text(n / 10_000) + "萬" + rest(n % 10_000, 1000) }
        var out = ""
        var zero = false
        for i in stride(from: 3, through: 0, by: -1) {
            let d = (n / Int(pow(10.0, Double(i)))) % 10
            if d == 0 {
                if !out.isEmpty { zero = true }
            } else {
                if zero { out += "零"; zero = false }
                out += (d == 1 && i == 1 && out.isEmpty ? "" : digits[d]) + units[i]
            }
        }
        return out
    }

    /// The part after 萬 or 億, with a 零 when it doesn't fill its places.
    private static func rest(_ n: Int, _ top: Int) -> String {
        guard n > 0 else { return "" }
        return (n < top ? "零" : "") + text(n)
    }
}

// MARK: - 10 · cyber temple

/// Merit in huge glowing gold digits, under the temple's name.
struct MeritWallet: View {
    @EnvironmentObject private var store: OfficeStore
    @Environment(\.skin) private var skin
    let actions: HeaderActions

    var body: some View {
        let p = skin.palette
        VStack(spacing: 6) {
            HStack {
                Spacer()
                HeaderButtons(actions: actions)
            }
            Text(L.t("\(store.company.name) · Cyber Zen Temple")).skinFont(14).tracking(6).foregroundStyle(p.muted)
            Text(L.t("Merit today")).skinFont(14).tracking(6).foregroundStyle(p.muted)
            WalletNumber(size: 56)
                .foregroundStyle(p.gold)
                .shadow(color: Color(hex: 0xFF9D00).opacity(0.7), radius: 14)
            Text(L.t("+\(L.coins(store.today)) · knocks itself \(rateText(store))")).skinFont(13).foregroundStyle(p.muted)
        }
        .frame(maxWidth: .infinity)
    }
}

// MARK: - 11 · checkup report

/// A burnout checkup: the title on the blue band, a ring gauge with the balance, and a table of results.
struct CheckupWallet: View {
    @EnvironmentObject private var store: OfficeStore
    @Environment(\.skin) private var skin
    let actions: HeaderActions

    /// How burnt out the office is: higher with every session today, maxed while you focus.
    private var burnout: Int { store.focusing ? 98 : min(97, 62 + store.sessionsToday * 9) }

    var body: some View {
        let p = skin.palette
        VStack(alignment: .leading, spacing: 12) {
            HStack(alignment: .top) {
                VStack(alignment: .leading, spacing: 4) {
                    Text(L.t("Burnout Checkup Report")).skinFont(22, relativeTo: .title2)
                    Text(L.t("Patient: \(store.company.name) · No. NM-2026-1219")).skinFont(12).opacity(0.85)
                }
                Spacer()
                HeaderButtons(actions: actions)
            }
            .foregroundStyle(.white)
            HStack(spacing: 14) {
                ZStack {
                    Circle().stroke(p.cta.opacity(0.15), lineWidth: 9)
                    Circle().trim(from: 0, to: Double(burnout) / 100)
                        .stroke(p.cta, style: StrokeStyle(lineWidth: 9, lineCap: .round))
                        .rotationEffect(.degrees(-90))
                    VStack(spacing: 0) {
                        Text(L.t("Burnout")).skinFont(10).foregroundStyle(p.muted)
                        Text(verbatim: "\(burnout)%").skinNumber(18).foregroundStyle(p.cta)
                    }
                }
                .frame(width: 84, height: 84)
                .accessibilityElement(children: .combine)
                VStack(alignment: .leading, spacing: 4) {
                    Text(L.t("Salary balance")).skinFont(13)
                    HStack(spacing: 2) {
                        Text(verbatim: "¥").skinNumber(22)
                        WalletNumber(size: 26)
                    }
                    Text(L.t("Today +\(L.coins(store.today)) ↑ · \(rateText(store))")).skinFont(12).foregroundStyle(p.good)
                }
                Spacer(minLength: 0)
            }
            .padding(14)
            .background(RoundedRectangle(cornerRadius: 12).fill(.white))
            .shadow(color: .black.opacity(0.08), radius: 6, y: 2)
            VStack(spacing: 0) {
                row(L.t("Item"), L.t("Result"), L.t("Normal"), nil, header: true)
                row(L.t("Shifts today"), "\(store.sessionsToday)", "<8", true)
                row(L.t("Slacking"), store.focusing ? L.t("Low") : L.t("High"), L.t("Moderate"), !store.focusing)
                row(L.t("Mental state"), L.t("Unhinged"), L.t("Stable"), true)
                row(L.t("Pie tolerance"), L.t("Very high"), "—", true)
                row(L.t("Glasses of water"), "\(max(1, store.sessionsToday))", "8", false)
            }
            .background(RoundedRectangle(cornerRadius: 12).fill(.white))
            .clipShape(RoundedRectangle(cornerRadius: 12))
        }
        .foregroundStyle(p.body)
    }

    private func row(_ item: String, _ result: String, _ normal: String, _ up: Bool?, header: Bool = false) -> some View {
        let p = skin.palette
        return HStack {
            Text(verbatim: item).frame(maxWidth: .infinity, alignment: .leading)
            Text(verbatim: result).frame(maxWidth: .infinity, alignment: .leading)
                .foregroundStyle(header ? p.muted : (up == true ? Color(hex: 0xE53935) : p.cta))
            Text(verbatim: normal).frame(width: 62, alignment: .leading).foregroundStyle(p.muted)
            Text(verbatim: up.map { $0 ? "↑" : "↓" } ?? "")
                .foregroundStyle(up == true ? Color(hex: 0xE53935) : p.cta)
                .frame(width: 18)
        }
        .skinFont(header ? 12 : 14)
        .foregroundStyle(header ? p.muted : p.body)
        .padding(.horizontal, 12)
        .frame(height: header ? 30 : 36)
        .background(header ? Color(hex: 0xF1F4F9) : .white)
        .overlay(alignment: .bottom) { Rectangle().fill(Color(hex: 0xEEF0F4)).frame(height: 1) }
    }
}

// MARK: - 12 · CCTV

/// The camera's name and time, then console lines with the balance.
struct CCTVWallet: View {
    @EnvironmentObject private var store: OfficeStore
    @Environment(\.skin) private var skin
    let actions: HeaderActions

    var body: some View {
        let p = skin.palette
        VStack(alignment: .leading, spacing: 6) {
            HStack {
                Text(verbatim: "CAM-01 · " + store.company.name).skinFont(16).lineLimit(1).minimumScaleFactor(0.7)
                Spacer()
                TimelineView(.periodic(from: .now, by: 30)) { context in
                    Text(context.date, format: .dateTime.month(.twoDigits).day(.twoDigits).hour().minute()).skinNumber(9)
                }
                .accessibilityHidden(true)
                HeaderButtons(actions: actions)
            }
            HStack(spacing: 4) {
                Text(verbatim: "> " + L.t("Balance") + " ¥")
                WalletNumber(size: 20)
                Text(verbatim: "· +" + rateText(store))
                Spacer(minLength: 0)
            }
            .skinFont(15)
            Text(verbatim: "> " + L.t("Today +\(L.coins(store.today)) · slack index \(store.focusing ? L.t("low") : L.t("high"))") + "_")
                .skinFont(14)
        }
        .foregroundStyle(p.body)
    }
}
