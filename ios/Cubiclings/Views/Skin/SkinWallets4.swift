import SwiftUI

// Wallets for the fourth batch of skins: an exam answer sheet, a newspaper front page, a weather app and a
// staff badge.

@MainActor private func rateLabel(_ store: OfficeStore) -> String {
    L.coins(store.focusing ? store.focusRate : store.idleRate) + L.t("/min")
}

/// How burnt out the office feels: higher with every shift today, nearly maxed while you focus.
@MainActor func burnoutIndex(_ store: OfficeStore) -> Int {
    store.focusing ? 98 : min(97, 62 + store.sessionsToday * 9)
}

// MARK: - 13 · answer sheet

/// The balance filled in as an exam "candidate number": one column of bubbles per digit.
struct AnswerSheetWallet: View {
    @EnvironmentObject private var store: OfficeStore
    let actions: HeaderActions
    static let red = Color(hex: 0xD32F2F)

    var body: some View {
        let digits = Array(String(max(0, Int(store.wallet))))
        let padded = Array(repeating: Character("0"), count: max(0, 4 - digits.count)) + digits
        VStack(spacing: 6) {
            HStack {
                Spacer()
                HeaderButtons(actions: actions)
            }
            Text(L.t("Office Workers' Unified Exam · Answer Sheet")).skinFont(18, relativeTo: .headline)
                .foregroundStyle(Self.red).lineLimit(1).minimumScaleFactor(0.6)
            Text(L.t("Site: \(store.company.name) · Subject: Grinding (general) · Use a 2B pencil"))
                .skinFont(11).foregroundStyle(Self.red).lineLimit(1).minimumScaleFactor(0.6)
            HStack(spacing: 6) {
                ForEach(Array(padded.enumerated()), id: \.offset) { _, digit in
                    VStack(spacing: 3) {
                        Text(verbatim: "[\(digit)]").skinFont(11).foregroundStyle(Self.red)
                        ForEach(0..<10, id: \.self) { n in
                            let filled = String(digit) == String(n)
                            Capsule()
                                .fill(filled ? Color(hex: 0x222222) : .clear)
                                .overlay(Capsule().strokeBorder(Self.red, lineWidth: 1))
                                .overlay(Text(verbatim: "\(n)").font(.system(size: 7)).foregroundStyle(filled ? .clear : Self.red))
                                .frame(width: 22, height: 9)
                        }
                    }
                    .padding(4)
                    .frame(maxWidth: .infinity)
                    .overlay(Rectangle().strokeBorder(Self.red, lineWidth: 1))
                }
            }
            .accessibilityElement(children: .ignore)
            .accessibilityLabel(L.t("\(L.coins(store.wallet)) coins"))
            Text(L.t("↑ Candidate number = balance · Today +\(L.coins(store.today))"))
                .skinFont(12).foregroundStyle(Self.red)
        }
        .padding(12)
        .background(Color.white)
        .overlay(Rectangle().strokeBorder(Self.red, lineWidth: 2))
    }
}

// MARK: - 14 · newspaper

/// The company's own daily: masthead, dateline, an "extra" band and a headline about the balance.
struct NewspaperWallet: View {
    @EnvironmentObject private var store: OfficeStore
    @Environment(\.skin) private var skin
    let actions: HeaderActions

    var body: some View {
        let p = skin.palette
        VStack(alignment: .leading, spacing: 6) {
            HStack {
                Spacer()
                HeaderButtons(actions: actions)
            }
            Text(L.t("\(store.company.name) Daily"))
                .skinFont(40, relativeTo: .largeTitle)
                .fontWeight(.black)
                .lineLimit(1)
                .minimumScaleFactor(0.5)
                .frame(maxWidth: .infinity)
            Rectangle().fill(p.ink).frame(height: 2)
            HStack {
                Text(Date(), format: .dateTime.year().month().day().weekday())
                Spacer()
                Text(L.t("Today") + " +" + L.coins(store.today))
                Spacer()
                Text(L.t("Price: ¥\(L.coins(store.wallet))"))
            }
            .skinFont(11)
            .lineLimit(1)
            .minimumScaleFactor(0.6)
            Rectangle().fill(p.ink).frame(height: 1)
            Text(L.t("EXTRA! EXTRA!"))
                .skinFont(22, relativeTo: .title2)
                .tracking(10)
                .foregroundStyle(.white)
                .frame(maxWidth: .infinity, minHeight: 38)
                .background(Color(hex: 0xC8102E))
            Text(L.t("Balance breaks ¥\(L.coins(store.wallet))"))
                .skinFont(28, relativeTo: .title)
                .fontWeight(.black)
                .lineLimit(1)
                .minimumScaleFactor(0.5)
                .contentTransition(.numericText())
            Text(L.t("Boss: “This is only the beginning”"))
                .skinFont(24, relativeTo: .title2)
                .fontWeight(.black)
                .lineLimit(1)
                .minimumScaleFactor(0.5)
        }
    }
}

// MARK: - 15 · weather

/// The burnout index as today's temperature, with the balance as the small print.
struct WeatherWallet: View {
    @EnvironmentObject private var store: OfficeStore
    let actions: HeaderActions

    var body: some View {
        VStack(spacing: 4) {
            HStack {
                Spacer()
                HeaderButtons(actions: actions)
            }
            Text(verbatim: store.company.name).skinFont(24, relativeTo: .title2)
            Text(verbatim: "\(burnoutIndex(store))°")
                .font(.system(size: 88, weight: .thin))
                .contentTransition(.numericText())
            Text(L.t("Heavy burnout · overtime showers likely")).skinFont(17)
            HStack(spacing: 4) {
                Text(L.t("Balance") + " ¥")
                WalletNumber(size: 16)
                Text(verbatim: " · " + L.t("Today") + " +" + L.coins(store.today))
            }
            .skinFont(15)
        }
        .foregroundStyle(.white)
        .frame(maxWidth: .infinity)
    }
}

// MARK: - 16 · staff badge

/// A staff badge hanging from a lanyard: photo, name, staff number, the balance on the card, a chip and a QR code.
struct BadgeWallet: View {
    @EnvironmentObject private var store: OfficeStore
    let actions: HeaderActions

    var body: some View {
        let first = store.coworker(atDesk: 0)
        VStack(spacing: 0) {
            HStack {
                Spacer()
                HeaderButtons(actions: actions)
            }
            ZStack(alignment: .bottom) {
                HStack(spacing: 0) {
                    Color(hex: 0xC62828)
                    Color(hex: 0xE53935)
                }
                .frame(width: 34, height: 70)
                RoundedRectangle(cornerRadius: 4).fill(Color(hex: 0xB0B6BE)).frame(width: 46, height: 22).offset(y: 10)
            }
            .zIndex(1)
            VStack(spacing: 6) {
                VStack(alignment: .leading, spacing: 2) {
                    Text(L.t("\(store.company.name) · Staff badge")).skinFont(15)
                    Text(verbatim: "STAFF · NO. 0007").skinFont(11).opacity(0.85)
                }
                .foregroundStyle(.white)
                .frame(maxWidth: .infinity, alignment: .leading)
                .padding(.horizontal, 16)
                .padding(.top, 22)
                .padding(.bottom, 60)
                .background(LinearGradient(colors: [Color(hex: 0xFF6A2B), Color(hex: 0xFF9A3D)], startPoint: .leading, endPoint: .trailing))
                .overlay(alignment: .top) { Capsule().fill(Color(hex: 0x2B3440)).frame(width: 46, height: 8).padding(.top, 8) }
                Group {
                    if let first {
                        SpriteView(coworker: first, frame: .happy, size: 96)
                    } else {
                        Color.clear.frame(width: 96, height: 96)
                    }
                }
                .padding(6)
                .background(RoundedRectangle(cornerRadius: 8).fill(.white).shadow(color: .black.opacity(0.15), radius: 4))
                .padding(.top, -70)
                Text(verbatim: first?.name ?? "Petie").skinFont(24, relativeTo: .title2).foregroundStyle(Color(hex: 0x2B2B2B))
                Text(verbatim: (first?.job ?? "") + " · NM-1219").skinFont(12).foregroundStyle(Color(hex: 0x888888))
                Text(L.t("Card balance")).skinFont(12).foregroundStyle(Color(hex: 0x888888)).padding(.top, 4)
                HStack(spacing: 2) {
                    Text(verbatim: "¥").skinNumber(26)
                    WalletNumber(size: 32)
                }
                .foregroundStyle(Color(hex: 0xE53935))
                Text(L.t("Today +\(L.coins(store.today)) · \(rateLabel(store))")).skinFont(12).foregroundStyle(Color(hex: 0x2FB65A))
                HStack {
                    RoundedRectangle(cornerRadius: 6)
                        .fill(LinearGradient(colors: [Color(hex: 0xE9C46A), Color(hex: 0xC9A227)], startPoint: .topLeading, endPoint: .bottomTrailing))
                        .frame(width: 46, height: 34)
                    Spacer()
                    QRCode(seed: store.company.index).frame(width: 62, height: 62)
                }
                .padding(.horizontal, 16)
                .padding(.bottom, 14)
                .accessibilityHidden(true)
            }
            .background(RoundedRectangle(cornerRadius: 14).fill(.white))
            .clipShape(RoundedRectangle(cornerRadius: 14))
            .shadow(color: .black.opacity(0.3), radius: 10, y: 6)
            .padding(.horizontal, 24)
        }
    }
}

/// A QR-looking square of seeded black modules with the three corner finders.
private struct QRCode: View {
    let seed: Int

    var body: some View {
        Canvas { ctx, size in
            let n = 21
            let cell = size.width / CGFloat(n)
            var rng = SplitMix(seed: UInt64(seed + 99))
            for y in 0..<n {
                for x in 0..<n {
                    let inFinder = (x < 8 && y < 8) || (x > n - 9 && y < 8) || (x < 8 && y > n - 9)
                    if !inFinder && rng.next() % 2 == 0 {
                        ctx.fill(Path(CGRect(x: CGFloat(x) * cell, y: CGFloat(y) * cell, width: cell, height: cell)), with: .color(.black))
                    }
                }
            }
            for (x, y) in [(0, 0), (n - 7, 0), (0, n - 7)] {
                for (inset, color) in [(0, Color.black), (1, Color.white), (2, Color.black)] {
                    let side = cell * CGFloat(7 - inset * 2)
                    let rect = CGRect(x: CGFloat(x + inset) * cell, y: CGFloat(y + inset) * cell, width: side, height: side)
                    ctx.fill(Path(rect), with: .color(color))
                }
            }
        }
    }
}
