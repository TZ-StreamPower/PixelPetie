import SwiftUI

// Desk layouts for the fourth batch: exam questions, newspaper columns, weather cards and a badge row.

/// Picks the fourth-batch desk layout.
struct SkinDesks4: View {
    @Environment(\.skin) private var skin
    let select: (Int) -> Void

    var body: some View {
        switch skin.theme.desks {
        case .multipleChoice: ExamDesks(select: select)
        case .columns: NewspaperDesks(select: select)
        case .forecast: ForecastDesks(select: select)
        case .badgeRow: BadgeRowDesks(select: select)
        default: EmptyView()
        }
    }
}

// MARK: - 13 · exam

/// One single-choice question per coworker, their answer filled in, and the teacher's red "98".
private struct ExamDesks: View {
    @EnvironmentObject private var store: OfficeStore
    let select: (Int) -> Void
    private let red = AnswerSheetWallet.red

    var body: some View {
        let rate = (0..<store.deskCount).compactMap { store.coworker(atDesk: $0) }.first
            .map { L.coins(store.rate(of: $0, focus: store.focusing)) } ?? "0"
        VStack(alignment: .leading, spacing: 10) {
            Text(L.t("I. Single choice (each colleague \(rate)/min)")).skinFont(14).foregroundStyle(red)
            ForEach(0..<store.deskCount, id: \.self) { desk in
                DeskSlot(desk: desk, bubbleAlignment: .topTrailing, bubbleOffset: -6, select: select) { c, frame in
                    HStack(spacing: 10) {
                        if let c {
                            SpriteView(coworker: c, frame: frame, size: 38)
                            Text(c.name).skinFont(14).lineLimit(1).frame(width: 64, alignment: .leading)
                            ForEach(0..<4, id: \.self) { option in
                                let picked = option == Self.answer(c, focusing: store.focusing)
                                Capsule()
                                    .fill(picked ? Color(hex: 0x222222) : .clear)
                                    .overlay(Capsule().strokeBorder(red, lineWidth: 1.2))
                                    .overlay(Text(verbatim: ["A", "B", "C", "D"][option]).font(.system(size: 9))
                                        .foregroundStyle(picked ? .clear : red))
                                    .frame(width: 32, height: 14)
                            }
                        } else {
                            Text(L.t("(question left blank)")).skinFont(13).foregroundStyle(Color(hex: 0x999999))
                        }
                        Spacer(minLength: 0)
                    }
                    .frame(height: 40)
                }
            }
            Text(L.t("II. Bonus: may the new hire get a raise? ⬤ Yes ◯ No")).skinFont(13).foregroundStyle(red)
        }
        .padding(12)
        .background(Color.white)
        .overlay(Rectangle().strokeBorder(red, lineWidth: 2))
        .overlay(alignment: .topTrailing) {
            Text(verbatim: "98")
                .font(.system(size: 30, weight: .medium, design: .serif).italic())
                .foregroundStyle(red)
                .frame(width: 70, height: 70)
                .overlay(Circle().stroke(red, lineWidth: 2.5))
                .rotationEffect(.degrees(-10))
                .offset(x: -6, y: -20)
                .accessibilityHidden(true)
        }
        .foregroundStyle(Color(hex: 0x222222))
    }

    /// Hard workers pick A, slackers pick D while you're away; everyone else picks by job.
    static func answer(_ c: Coworker, focusing: Bool) -> Int {
        if c.style == .slacker { return focusing ? 2 : 3 }
        return Int(c.index) % 3
    }
}

// MARK: - 14 · newspaper

/// A grey news photo of the first coworker, two short articles, and the rest of the staff as a photo strip.
private struct NewspaperDesks: View {
    @EnvironmentObject private var store: OfficeStore
    @Environment(\.skin) private var skin
    let select: (Int) -> Void

    var body: some View {
        let p = skin.palette
        let rate = L.coins(store.focusing ? store.focusRate : store.idleRate)
        let lead = store.coworker(atDesk: 0)
        let slacker = (0..<store.deskCount).compactMap { store.coworker(atDesk: $0) }.first { $0.style == .slacker }
        VStack(alignment: .leading, spacing: 10) {
            HStack(alignment: .top, spacing: 10) {
                VStack(alignment: .leading, spacing: 4) {
                    DeskSlot(desk: 0, bubbleOffset: -8, select: select) { c, frame in
                        Group {
                            if let c {
                                SpriteView(coworker: c, frame: frame, grey: true, size: 120)
                            } else {
                                Color.clear.frame(height: 120)
                            }
                        }
                        .frame(maxWidth: .infinity)
                        .background(Color(hex: 0xDAD3C2))
                        .overlay(Rectangle().strokeBorder(p.ink, lineWidth: 1))
                    }
                    Text(L.t("▲ \(lead?.name ?? "—") at their desk, insisting “it works on my machine”."))
                        .skinFont(11)
                }
                .frame(width: 160)
                VStack(alignment: .leading, spacing: 8) {
                    Text(L.t("Our reporter: as of press time, \(store.company.name) earns \(rate) a minute. Intern \(lead?.name ?? "Petie") says “I'm here to learn”."))
                        .skinFont(13)
                    if let slacker {
                        Text(L.t("Also: \(slacker.name) has not been seen working for three days. HR: “That's normal.”"))
                            .skinFont(13)
                    }
                    Text(L.t("Weather: heavy burnout, scattered requirement changes.")).skinFont(13)
                }
            }
            HStack(spacing: 4) {
                ForEach(1..<max(2, store.deskCount), id: \.self) { desk in
                    DeskSlot(desk: desk, bubbleOffset: -10, select: select) { c, frame in
                        Group {
                            if let c {
                                SpriteView(coworker: c, frame: frame, grey: true, size: 44)
                            } else {
                                Color.clear.frame(width: 44, height: 44)
                            }
                        }
                        .frame(maxWidth: .infinity)
                    }
                }
            }
            .padding(.vertical, 4)
            .overlay(alignment: .top) { Rectangle().fill(p.ink).frame(height: 1) }
        }
    }
}

// MARK: - 15 · weather

/// Weather cards: the burnout forecast by the hour, each desk's "feels like", and the week ahead.
private struct ForecastDesks: View {
    @EnvironmentObject private var store: OfficeStore
    let select: (Int) -> Void

    private func card<Content: View>(_ title: String, @ViewBuilder _ content: () -> Content) -> some View {
        VStack(alignment: .leading, spacing: 10) {
            Text(verbatim: title).skinFont(12).opacity(0.8)
            content()
        }
        .padding(12)
        .frame(maxWidth: .infinity, alignment: .leading)
        .background(RoundedRectangle(cornerRadius: 16).fill(.white.opacity(0.18)))
        .overlay(RoundedRectangle(cornerRadius: 16).strokeBorder(.white.opacity(0.25), lineWidth: 1))
    }

    /// Feels-like weather for a coworker right now.
    private func feels(_ c: Coworker) -> String {
        if c.style == .slacker { return store.focusing ? L.t("Fog") : L.t("Sunny") }
        if store.focusing { return c.index % 2 == 0 ? L.t("Thunder") : L.t("Showers") }
        return L.t("Cloudy")
    }

    var body: some View {
        let hour = Calendar.current.component(.hour, from: Date())
        let hourly: [(String, String, Int)] = [(L.t("Now"), "🔥", burnoutIndex(store)), ("\(hour + 1)", "📊", 95), ("\(hour + 2)", "🍱", 40),
                                               ("\(hour + 3)", "😪", 99), ("\(hour + 4)", "📞", 97), ("\(hour + 5)", "🏃", 12)]
        VStack(spacing: 12) {
            card(L.t("☁︎ Hourly burnout forecast")) {
                HStack {
                    ForEach(hourly.indices, id: \.self) { i in
                        let slot = hourly[i]
                        VStack(spacing: 6) {
                            Text(verbatim: slot.0).skinFont(12)
                            Text(verbatim: slot.1).font(.system(size: 20))
                            Text(verbatim: "\(slot.2)°").skinFont(13)
                        }
                        .frame(maxWidth: .infinity)
                    }
                }
                .accessibilityElement(children: .combine)
            }
            card(L.t("👥 How each desk feels")) {
                LazyVGrid(columns: Array(repeating: GridItem(.flexible(), spacing: 4), count: 5), spacing: 8) {
                    ForEach(0..<store.deskCount, id: \.self) { desk in
                        DeskSlot(desk: desk, bubbleOffset: -10, select: select) { c, frame in
                            VStack(spacing: 4) {
                                if let c {
                                    SpriteView(coworker: c, frame: frame, size: 52)
                                    Text(verbatim: feels(c)).skinFont(12)
                                } else {
                                    Color.clear.frame(height: 52)
                                    Text(verbatim: "—").skinFont(12)
                                }
                            }
                            .frame(maxWidth: .infinity)
                        }
                    }
                }
            }
            card(L.t("📅 This week")) {
                let week: [(String, String, Double)] = [(L.t("Mon"), "😫", 95), (L.t("Wed"), "😐", 60), (L.t("Fri"), "🥳", 15)]
                ForEach(week.indices, id: \.self) { i in
                    let day = week[i]
                    HStack(spacing: 10) {
                        Text(verbatim: day.0).skinFont(13).frame(width: 40, alignment: .leading)
                        Text(verbatim: day.1)
                        GeometryReader { g in
                            Capsule().fill(.white.opacity(0.25))
                                .overlay(alignment: .leading) {
                                    Capsule().fill(LinearGradient(colors: [Color(hex: 0xFFD23F), Color(hex: 0xFF6A2B)],
                                                                  startPoint: .leading, endPoint: .trailing))
                                        .frame(width: g.size.width * day.2 / 100)
                                }
                        }
                        .frame(height: 6)
                        Text(verbatim: "\(Int(day.2))°").skinFont(13).frame(width: 36, alignment: .trailing)
                    }
                }
            }
        }
        .foregroundStyle(.white)
    }
}

// MARK: - 16 · badge row

/// The rest of the staff in a row under the badge, with a "+ hire" slot.
private struct BadgeRowDesks: View {
    @EnvironmentObject private var store: OfficeStore
    @Environment(\.skin) private var skin
    let select: (Int) -> Void

    var body: some View {
        let p = skin.palette
        LazyVGrid(columns: Array(repeating: GridItem(.flexible(), spacing: 4), count: 5), spacing: 10) {
            ForEach(1..<max(2, store.deskCount), id: \.self) { desk in
                DeskSlot(desk: desk, bubbleOffset: -10, select: select) { c, frame in
                    VStack(spacing: 4) {
                        if let c {
                            SpriteView(coworker: c, frame: frame, size: 54)
                            Text(c.name).skinFont(11).lineLimit(1).minimumScaleFactor(0.6)
                        } else {
                            Text(verbatim: "+").skinFont(20).frame(height: 54)
                            Text(L.t("Hire")).skinFont(11)
                        }
                    }
                    .foregroundStyle(p.muted)
                    .frame(maxWidth: .infinity)
                }
            }
        }
        .padding(.top, 4)
    }
}
