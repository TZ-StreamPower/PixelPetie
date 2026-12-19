import SwiftUI

// Wallets for the second batch of skins: a stock quote, a time clock, a till receipt, a lucky jar and a
// vending machine display. Each shows the balance, today's pay, the current rate and the header buttons.

/// "+13.8/min" for whichever rate applies right now.
@MainActor private func currentRate(_ store: OfficeStore) -> String {
    L.coins(store.focusing ? store.focusRate : store.idleRate) + L.t("/min")
}

// MARK: - 02 · stock quote

/// The wallet as a stock quote: the "Hustle index" in big red digits, today's change, and a candlestick chart.
struct StockWallet: View {
    @EnvironmentObject private var store: OfficeStore
    @Environment(\.skin) private var skin
    let actions: HeaderActions

    var body: some View {
        let p = skin.palette
        let opening = max(0, store.wallet - store.today)
        let change = opening > 0 ? store.today / opening * 100 : 0
        VStack(alignment: .leading, spacing: 8) {
            HStack {
                Text(verbatim: L.t("Hustle index") + " · NM.SH · " + store.company.name)
                    .skinFont(13)
                    .foregroundStyle(p.muted)
                    .lineLimit(1)
                    .minimumScaleFactor(0.7)
                Spacer()
                HeaderButtons(actions: actions)
            }
            HStack(alignment: .center, spacing: 10) {
                WalletNumber(size: 32).foregroundStyle(p.cta)
                VStack(alignment: .leading, spacing: 2) {
                    Text(verbatim: "+" + L.coins(store.today))
                    Text(verbatim: String(format: "%+.2f%%", change))
                }
                .skinNumber(10)
                .foregroundStyle(p.cta)
                Spacer(minLength: 0)
            }
            Text(L.t("Open \(L.coins(opening)) · High \(L.coins(store.wallet)) · Rate \(currentRate(store))"))
                .skinFont(12)
                .foregroundStyle(p.muted)
                .lineLimit(1)
                .minimumScaleFactor(0.7)
            HStack(spacing: 16) {
                ForEach([L.t("Intraday"), L.t("Daily"), L.t("Weekly"), L.t("Slack index")], id: \.self) { tab in
                    Text(verbatim: tab)
                        .skinFont(13)
                        .foregroundStyle(tab == L.t("Daily") ? p.ink : p.muted)
                        .overlay(alignment: .bottom) {
                            if tab == L.t("Daily") { Rectangle().fill(p.cta).frame(height: 2).offset(y: 4) }
                        }
                }
            }
            .padding(.vertical, 4)
            Text(L.t("MA5 limit-up alert 🚀")).skinFont(11).foregroundStyle(p.cta)
            CandleChart(seed: store.company.index, last: store.today, up: p.cta, down: p.good)
                .frame(height: 110)
                .accessibilityHidden(true)
        }
        .padding(14)
        .background(RoundedRectangle(cornerRadius: 12).fill(p.card))
        .overlay(RoundedRectangle(cornerRadius: 12).strokeBorder(p.muted.opacity(0.25), lineWidth: 1))
    }
}

/// A row of candlesticks that wanders upward. The same company always draws the same chart; the last
/// candle grows with today's pay.
private struct CandleChart: View {
    let seed: Int
    let last: Double
    let up: Color
    let down: Color

    var body: some View {
        Canvas { ctx, size in
            let count = 24
            var rng = SplitMix(seed: UInt64(seed + 1) &* 0x9E37_79B9)
            var closes: [Double] = []
            var value = 0.0
            for i in 0..<count {
                value += Double(rng.next() % 100) / 100 * 2 - 0.75
                if i == count - 1 { value += min(3, last / 200) }
                closes.append(value)
            }
            let lows = closes.map { $0 - 1.2 }, highs = closes.map { $0 + 1.2 }
            let minV = lows.min() ?? 0, maxV = highs.max() ?? 1
            let y = { (v: Double) in size.height - 6 - CGFloat((v - minV) / max(0.01, maxV - minV)) * (size.height - 12) }
            let step = size.width / CGFloat(count)
            for i in 0..<count {
                let opening = i == 0 ? closes[0] - 0.5 : closes[i - 1]
                let close = closes[i]
                let rising = close >= opening
                let color = rising ? up : down
                let x = step * (CGFloat(i) + 0.5)
                let wickTop = y(max(opening, close) + Double(rng.next() % 60) / 100)
                let wickBottom = y(min(opening, close) - Double(rng.next() % 60) / 100)
                ctx.fill(Path(CGRect(x: x - 0.75, y: wickTop, width: 1.5, height: wickBottom - wickTop)), with: .color(color))
                let top = y(max(opening, close)), bottom = y(min(opening, close))
                let body = CGRect(x: x - step * 0.3, y: top, width: step * 0.6, height: max(2, bottom - top))
                if rising {
                    ctx.stroke(Path(body), with: .color(color), lineWidth: 1.5)
                } else {
                    ctx.fill(Path(body), with: .color(color))
                }
            }
        }
    }
}

/// A tiny seeded random number generator, so a chart looks the same every time.
struct SplitMix: RandomNumberGenerator {
    private var state: UInt64
    init(seed: UInt64) { state = seed }
    mutating func next() -> UInt64 {
        state &+= 0x9E37_79B9_7F4A_7C15
        var z = state
        z = (z ^ (z >> 30)) &* 0xBF58_476D_1CE4_E5B9
        z = (z ^ (z >> 27)) &* 0x94D0_49BB_1331_11EB
        return z ^ (z >> 31)
    }
}

// MARK: - 03 · time clock

/// The wallet as a time clock: a beige device with a green LCD showing the company, the time and the balance.
struct TimeClockWallet: View {
    @EnvironmentObject private var store: OfficeStore
    let actions: HeaderActions

    var body: some View {
        VStack(alignment: .leading, spacing: 8) {
            HStack(spacing: 8) {
                Text(verbatim: "CUBICLINGS · " + L.t("Time clock"))
                    .skinFont(12)
                    .lineLimit(1)
                    .minimumScaleFactor(0.6)
                    .foregroundStyle(Color(hex: 0x6B6553))
                Spacer()
                Text(verbatim: "● REC").skinFont(11).foregroundStyle(Color(hex: 0x6B6553))
                HeaderButtons(actions: actions)
            }
            VStack(alignment: .leading, spacing: 6) {
                HStack {
                    Text(verbatim: store.company.name).skinFont(17).lineLimit(1)
                    Spacer()
                    TimelineView(.periodic(from: .now, by: 30)) { context in
                        Text(context.date, format: .dateTime.hour(.twoDigits(amPM: .omitted)).minute()).skinNumber(11)
                    }
                    .accessibilityHidden(true)
                }
                HStack(alignment: .firstTextBaseline, spacing: 4) {
                    Text(verbatim: "¥").skinNumber(26)
                    WalletNumber(size: 30)
                    RateFloater(tick: store.revision, size: 10)
                }
                HStack {
                    Text(L.t("Today") + " +" + L.coins(store.today))
                    Spacer()
                    Text(verbatim: (store.focusing ? L.t("Grinding") : L.t("Slacking")) + " " + currentRate(store))
                }
                .skinFont(15)
            }
            .foregroundStyle(LCD.ink)
            .padding(12)
            .background(LCD.screen())
        }
        .padding(12)
        .background(RoundedRectangle(cornerRadius: 14).fill(Color(hex: 0xC9C2AE)))
        .overlay(RoundedRectangle(cornerRadius: 14).strokeBorder(Color(hex: 0x8F8875), lineWidth: 2))
        .shadow(color: .black.opacity(0.25), radius: 0, x: 0, y: 4)
    }
}

// MARK: - 04 · till receipt

/// The wallet as a till receipt: the company as a corner shop, today's takings, the boss's pie, the balance
/// as the total and a barcode.
struct ReceiptWallet: View {
    @EnvironmentObject private var store: OfficeStore
    let actions: HeaderActions

    private var cashier: String { store.coworker(atDesk: 0)?.name ?? "Petie" }

    var body: some View {
        VStack(spacing: 4) {
            HStack {
                Spacer()
                HeaderButtons(actions: actions)
            }
            Text(L.t("\(store.company.name) Corner Shop")).skinFont(20, relativeTo: .headline)
            Text(L.t("Cashier: \(cashier) · Till 007")).skinFont(12).opacity(0.7)
            Text(Date(), format: .dateTime.year().month(.twoDigits).day(.twoDigits).hour().minute())
                .skinFont(12).opacity(0.7)
            ReceiptRule()
            line(L.t("Received today"), "+" + L.coins(store.today))
            line(L.t("Overtime surcharge"), "-0.0")
            line(L.t("The boss's pie"), "∞")
            ReceiptRule()
            HStack(alignment: .firstTextBaseline) {
                Text(L.t("Balance")).skinFont(15)
                Spacer()
                Text(verbatim: "¥").skinNumber(20)
                WalletNumber(size: 24)
            }
            Barcode(seed: store.company.index)
                .frame(height: 44)
                .padding(.top, 6)
                .accessibilityHidden(true)
            Text(L.t("* Thank you. Clock in again soon *")).skinFont(11).opacity(0.7)
        }
        .foregroundStyle(Color(hex: 0x222222))
        .padding(.horizontal, 16)
        .padding(.top, 6)
        .padding(.bottom, 18)
        .paperSlip()
    }

    private func line(_ label: String, _ value: String) -> some View {
        HStack {
            Text(verbatim: label)
            Spacer()
            Text(verbatim: value)
        }
        .skinFont(14)
    }
}

/// Black bars of seeded widths.
private struct Barcode: View {
    let seed: Int

    var body: some View {
        Canvas { ctx, size in
            var rng = SplitMix(seed: UInt64(seed + 7))
            var x: CGFloat = 0
            while x < size.width {
                let w = CGFloat(rng.next() % 3 + 1)
                ctx.fill(Path(CGRect(x: x, y: 0, width: w, height: size.height)), with: .color(.black))
                x += w + CGFloat(rng.next() % 3 + 1)
            }
        }
    }
}

// MARK: - 05 · night market

/// The wallet as a night-market sign and a gold lucky jar, under a string of bulbs.
struct JarWallet: View {
    @EnvironmentObject private var store: OfficeStore
    @Environment(\.skin) private var skin
    let actions: HeaderActions

    var body: some View {
        let p = skin.palette
        let brown = Color(hex: 0x6B3A0F)
        VStack(spacing: 10) {
            ZStack(alignment: .topTrailing) {
                BulbString().padding(.top, 2)
                HeaderButtons(actions: actions).offset(y: 22)
            }
            Text(L.t("🏮 \(store.company.name) Night Market · Open for business 🏮"))
                .skinFont(18, relativeTo: .headline)
                .lineLimit(1)
                .minimumScaleFactor(0.6)
                .foregroundStyle(Color(hex: 0xFFE6A8))
                .padding(.vertical, 6)
                .padding(.horizontal, 10)
                .frame(maxWidth: .infinity)
                .background(RoundedRectangle(cornerRadius: 10).fill(Color(hex: 0xC8312B)))
                .overlay(RoundedRectangle(cornerRadius: 10).strokeBorder(p.gold, lineWidth: 3))
                .shadow(color: Color(hex: 0xFF783C).opacity(0.5), radius: 12)
                .padding(.top, 8)
            VStack(spacing: 4) {
                Text(L.t("Lucky jar")).skinFont(14)
                HStack(spacing: 6) {
                    WalletNumber(size: 28)
                    RateFloater(tick: store.revision, size: 10)
                }
                Text(L.t("Today +\(L.coins(store.today)) · Trading \(currentRate(store))")).skinFont(12)
            }
            .foregroundStyle(brown)
            .padding(.vertical, 10)
            .frame(maxWidth: 260)
            .background(RoundedRectangle(cornerRadius: 22).fill(LinearGradient(colors: [Color(hex: 0xFFD75E), Color(hex: 0xF0A91E)],
                                                                              startPoint: .top, endPoint: .bottom)))
            .overlay(RoundedRectangle(cornerRadius: 22).strokeBorder(brown, lineWidth: 3))
            .overlay(alignment: .top) { RoundedRectangle(cornerRadius: 4).fill(brown).frame(width: 90, height: 10).offset(y: -10) }
        }
    }
}

// MARK: - 06 · vending machine

/// The wallet as a vending machine's top: its name in white, and the balance on a green LED display.
struct VendingWallet: View {
    @EnvironmentObject private var store: OfficeStore
    let actions: HeaderActions

    var body: some View {
        let led = Color(hex: 0x7DFF6B)
        VStack(alignment: .leading, spacing: 10) {
            HStack {
                Text(L.t("\(store.company.name) Vending")).skinFont(20, relativeTo: .headline).foregroundStyle(.white)
                    .lineLimit(1)
                    .minimumScaleFactor(0.7)
                Spacer()
                HeaderButtons(actions: actions)
            }
            HStack(alignment: .bottom) {
                VStack(alignment: .leading, spacing: 2) {
                    Text(L.t("Balance")).skinFont(12)
                    HStack(spacing: 4) {
                        Text(verbatim: "¥").skinNumber(18)
                        WalletNumber(size: 24)
                    }
                }
                Spacer()
                VStack(alignment: .trailing, spacing: 2) {
                    Text(L.t("Today") + " +" + L.coins(store.today))
                    Text(verbatim: currentRate(store))
                }
                .skinFont(12)
            }
            .foregroundStyle(led)
            .shadow(color: led.opacity(0.6), radius: 4)
            .padding(10)
            .background(RoundedRectangle(cornerRadius: 4).fill(Color(hex: 0x0E1A12)))
            .overlay(RoundedRectangle(cornerRadius: 4).strokeBorder(Color(hex: 0x444444), lineWidth: 3))
        }
    }
}
