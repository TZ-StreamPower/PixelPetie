import SwiftUI

// The desk area for skins that don't sit coworkers at desk cards: a fish tank, a stock portfolio,
// a time clock's LCD, receipt lines, night-market stalls and vending machine slots.

/// Picks the desk layout for the current skin. `select` opens a coworker's sheet.
struct SkinDesks: View {
    @Environment(\.skin) private var skin
    let select: (Int) -> Void

    var body: some View {
        switch skin.theme.desks {
        case .floating: TankDesks(select: select)
        case .holdings: HoldingsDesks(select: select)
        case .lcd: LCDDesks(select: select)
        case .lineItems: ReceiptDesks(select: select)
        case .stalls: StallDesks(select: select)
        case .shelf: ShelfDesks(select: select)
        case .cards, .icons, .glow: EmptyView()
        default: SkinDesks3(select: select)
        }
    }
}

/// One desk's coworker (or nothing), animated like the desk cards, with its speech bubble and a tap target.
struct DeskSlot<Content: View>: View {
    @EnvironmentObject private var store: OfficeStore
    let desk: Int
    var bubbleAlignment: Alignment = .top
    var bubbleOffset: CGFloat = -12
    let select: (Int) -> Void
    @ViewBuilder let content: (Coworker?, SpriteFrame) -> Content

    var body: some View {
        let c = store.coworker(atDesk: desk)
        content(c, c.map { DeskView.frame(for: $0, desk: desk, store: store) } ?? .idle)
            .overlay(alignment: bubbleAlignment) {
                if let c, let line = Memes.bubble(for: c, desk: desk, tick: store.revision, focusing: store.focusing) {
                    SpeechBubble(text: line)
                        .offset(y: bubbleOffset)
                        .transition(.scale(scale: 0.6).combined(with: .opacity))
                        .accessibilityHidden(true)
                }
            }
            .animation(.spring(duration: 0.25), value: c.flatMap {
                Memes.bubble(for: $0, desk: desk, tick: store.revision, focusing: store.focusing)
            })
            .contentShape(Rectangle())
            .onTapGesture { if c != nil { select(desk) } }
            .zIndex(Double(desk))
            .accessibilityElement(children: .ignore)
            .accessibilityLabel(DeskView.accessibilityText(c, store: store))
            .accessibilityAddTraits(c == nil ? [] : .isButton)
    }
}

private let threeColumns = Array(repeating: GridItem(.flexible(), spacing: 10), count: 3)

// MARK: - 01 · fish tank

/// Coworkers swim loose in the tank: staggered up and down, slackers face the other way, each trailing a bubble.
private struct TankDesks: View {
    @EnvironmentObject private var store: OfficeStore
    let select: (Int) -> Void

    var body: some View {
        LazyVGrid(columns: threeColumns, spacing: 18) {
            ForEach(0..<store.deskCount, id: \.self) { desk in
                DeskSlot(desk: desk, bubbleOffset: -8, select: select) { c, frame in
                    VStack(spacing: 2) {
                        if let c {
                            SpriteView(coworker: c, frame: frame, size: 70)
                                .scaleEffect(x: desk % 2 == 1 ? -1 : 1, y: 1)
                                .overlay(alignment: desk % 2 == 1 ? .leading : .trailing) {
                                    Circle().strokeBorder(.white.opacity(0.8), lineWidth: 2).frame(width: 8, height: 8)
                                        .offset(x: desk % 2 == 1 ? -6 : 6, y: -10)
                                }
                            Text(c.name + (c.style == .slacker && !store.focusing ? " 💤" : ""))
                                .skinFont(12, relativeTo: .caption2)
                                .lineLimit(1)
                                .minimumScaleFactor(0.7)
                                .padding(.horizontal, 6)
                                .background(Capsule().fill(Color(hex: 0x002846).opacity(0.55)))
                        } else {
                            Circle().strokeBorder(.white.opacity(0.5), style: StrokeStyle(lineWidth: 2, dash: [4, 4]))
                                .frame(width: 54, height: 54)
                                .overlay(Text(verbatim: "🫧").font(.system(size: 20)))
                            Text(L.t("Empty tank spot")).skinFont(11, relativeTo: .caption2).opacity(0.7)
                        }
                    }
                    .frame(maxWidth: .infinity)
                    .padding(.top, desk % 3 == 1 ? 0 : 18)
                }
            }
        }
        .foregroundStyle(.white)
        .padding(.vertical, 6)
    }
}

// MARK: - 02 · stock portfolio

/// One row per coworker: name, today's move (red up, green down, as Chinese markets show it) and their rate.
private struct HoldingsDesks: View {
    @EnvironmentObject private var store: OfficeStore
    @Environment(\.skin) private var skin
    let select: (Int) -> Void

    var body: some View {
        let p = skin.palette
        VStack(alignment: .leading, spacing: 0) {
            Text(L.t("My holdings (desks)")).skinFont(13).foregroundStyle(p.muted).padding(.bottom, 6)
            ForEach(0..<store.deskCount, id: \.self) { desk in
                DeskSlot(desk: desk, bubbleAlignment: .topTrailing, bubbleOffset: -2, select: select) { c, frame in
                    HStack(spacing: 10) {
                        if let c {
                            SpriteView(coworker: c, frame: frame, size: 40)
                            Text(c.name).skinFont(15).lineLimit(1)
                            if move(c) >= 10 { PixelTag(text: L.t("Limit up"), fill: p.cta, size: 10) }
                            Spacer(minLength: 4)
                            Text(verbatim: Self.percent(move(c)))
                                .skinNumber(11)
                                .foregroundStyle(move(c) >= 0 ? p.cta : p.good)
                            Text(L.coins(store.rate(of: c, focus: store.focusing)) + L.t("/min"))
                                .skinFont(12)
                                .foregroundStyle(p.muted)
                                .frame(width: 64, alignment: .trailing)
                        } else {
                            Text(verbatim: "—").frame(width: 40)
                            Text(L.t("Empty desk")).skinFont(14).foregroundStyle(p.muted)
                            Spacer()
                        }
                    }
                    .frame(height: 50)
                    .overlay(alignment: .bottom) { Rectangle().fill(p.muted.opacity(0.2)).frame(height: 1) }
                }
            }
        }
    }

    /// A coworker's move today: how their rate compares with the office average, capped at ±10% like a daily limit.
    private func move(_ c: Coworker) -> Double {
        let rates = (0..<store.deskCount).compactMap { store.coworker(atDesk: $0) }.map { store.rate(of: $0, focus: store.focusing) }
        let average = rates.isEmpty ? 0 : rates.reduce(0, +) / Double(rates.count)
        guard average > 0 else { return 0 }
        return min(10, max(-10, (store.rate(of: c, focus: store.focusing) / average - 1) * 10))
    }

    static func percent(_ value: Double) -> String { String(format: "%+.1f%%", value) }
}

// MARK: - 03 · time clock

/// Green-tinted figures on the time clock's LCD, with an attendance line underneath.
private struct LCDDesks: View {
    @EnvironmentObject private var store: OfficeStore
    let select: (Int) -> Void

    var body: some View {
        let staff = (0..<store.deskCount).filter { store.coworker(atDesk: $0) != nil }.count
        let slackers = (0..<store.deskCount).compactMap { store.coworker(atDesk: $0) }.filter { $0.style == .slacker }.count
        VStack(spacing: 6) {
            LazyVGrid(columns: Array(repeating: GridItem(.flexible(), spacing: 6), count: 4), spacing: 8) {
                ForEach(0..<store.deskCount, id: \.self) { desk in
                    DeskSlot(desk: desk, bubbleOffset: -10, select: select) { c, frame in
                        Group {
                            if let c {
                                SpriteView(coworker: c, frame: frame, grey: true, size: 56)
                                    .colorMultiply(Color(hex: 0x9BBC0F))
                            } else {
                                Text(verbatim: "--").skinNumber(12).frame(height: 56)
                            }
                        }
                        .frame(maxWidth: .infinity)
                    }
                }
            }
            Text(L.t("Staff \(staff)/\(store.deskCount) · Late 0 · Left early \(store.focusing ? 0 : slackers)"))
                .skinFont(14)
        }
        .foregroundStyle(LCD.ink)
        .padding(10)
        .background(LCD.screen())
        .padding(10)
        .background(RoundedRectangle(cornerRadius: 14).fill(Color(hex: 0xC9C2AE)))
        .overlay(RoundedRectangle(cornerRadius: 14).strokeBorder(Color(hex: 0x8F8875), lineWidth: 2))
        .shadow(color: .black.opacity(0.25), radius: 0, x: 0, y: 4)
    }
}

/// The time clock's LCD colours.
enum LCD {
    static let ink = Color(hex: 0x1F2A10)
    static let glass = Color(hex: 0x9DB26A)

    static func screen() -> some View {
        RoundedRectangle(cornerRadius: 6)
            .fill(LinearGradient(colors: [Color(hex: 0xA9BE76), glass], startPoint: .top, endPoint: .bottom))
            .overlay(RoundedRectangle(cornerRadius: 6).strokeBorder(Color(hex: 0x55603A), lineWidth: 3))
    }
}

// MARK: - 04 · till receipt

/// Receipt line items: one coworker per line, with their job and rate, on a strip of till paper.
private struct ReceiptDesks: View {
    @EnvironmentObject private var store: OfficeStore
    let select: (Int) -> Void

    var body: some View {
        VStack(spacing: 0) {
            ForEach(0..<store.deskCount, id: \.self) { desk in
                DeskSlot(desk: desk, bubbleAlignment: .topTrailing, bubbleOffset: -4, select: select) { c, frame in
                    HStack(spacing: 8) {
                        if let c {
                            SpriteView(coworker: c, frame: frame, size: 34)
                            Text(verbatim: c.name + "  " + c.job + (desk == 0 ? " ×1" : " Lv\(store.level(of: c))"))
                                .lineLimit(1)
                                .minimumScaleFactor(0.7)
                            Spacer(minLength: 4)
                            Text(verbatim: L.coins(store.rate(of: c, focus: store.focusing)) + L.t("/min"))
                        } else {
                            Text(verbatim: "  ").frame(width: 34)
                            Text(L.t("Empty desk")).opacity(0.5)
                            Spacer()
                            Text(verbatim: "0.0")
                        }
                    }
                    .skinFont(14)
                    .frame(height: 40)
                }
            }
            ReceiptRule()
        }
        .foregroundStyle(Color(hex: 0x222222))
        .padding(.horizontal, 16)
        .padding(.top, 10)
        .padding(.bottom, 14)
        .paperSlip()
    }
}

/// A dashed rule across a receipt.
struct ReceiptRule: View {
    var body: some View {
        Rectangle().fill(.clear).frame(height: 1)
            .overlay(Line().stroke(Color(hex: 0x999999), style: StrokeStyle(lineWidth: 1.5, dash: [5, 4])))
            .padding(.vertical, 6)
    }

    private struct Line: Shape {
        func path(in r: CGRect) -> Path { Path { p in p.move(to: CGPoint(x: r.minX, y: r.midY)); p.addLine(to: CGPoint(x: r.maxX, y: r.midY)) } }
    }
}

// MARK: - 05 · night market

/// Night-market stalls: a striped awning over each coworker, with what they sell (their job).
private struct StallDesks: View {
    @EnvironmentObject private var store: OfficeStore
    @Environment(\.skin) private var skin
    let select: (Int) -> Void

    var body: some View {
        let p = skin.palette
        LazyVGrid(columns: Array(repeating: GridItem(.flexible(), spacing: 8), count: 3), spacing: 10) {
            ForEach(0..<store.deskCount, id: \.self) { desk in
                DeskSlot(desk: desk, bubbleOffset: -10, select: select) { c, frame in
                    VStack(spacing: 2) {
                        Awning().frame(height: 14)
                        if let c {
                            SpriteView(coworker: c, frame: frame, size: 62)
                            Text(verbatim: c.name + " · " + (c.style == .slacker && !store.focusing ? L.t("Closed up") : c.job))
                                .skinFont(11, relativeTo: .caption2)
                                .lineLimit(1)
                                .minimumScaleFactor(0.6)
                                .padding(.horizontal, 4)
                        } else {
                            Text(L.t("Stall for rent"))
                                .skinFont(12, relativeTo: .caption2)
                                .foregroundStyle(p.muted)
                                .frame(height: 78)
                        }
                    }
                    .padding(.bottom, 5)
                    .frame(maxWidth: .infinity)
                    .background(RoundedRectangle(cornerRadius: 8).fill(p.card))
                    .overlay(RoundedRectangle(cornerRadius: 8).strokeBorder(Color(hex: 0x6B3F86), lineWidth: 2))
                    .clipShape(RoundedRectangle(cornerRadius: 8))
                }
            }
        }
    }
}

/// Red and cream awning stripes with a scalloped bottom.
private struct Awning: View {
    var body: some View {
        Canvas { ctx, size in
            var x: CGFloat = 0
            var red = true
            while x < size.width {
                let stripe = Path(roundedRect: CGRect(x: x, y: -6, width: 14, height: size.height + 6), cornerRadius: 6)
                ctx.fill(stripe, with: .color(red ? Color(hex: 0xE8473D) : Color(hex: 0xFFF1D6)))
                x += 14
                red.toggle()
            }
        }
        .accessibilityHidden(true)
    }
}

// MARK: - 06 · vending machine

/// Vending machine slots behind glass: each coworker on a coil with a slot code and their rate as the price.
private struct ShelfDesks: View {
    @EnvironmentObject private var store: OfficeStore
    let select: (Int) -> Void

    var body: some View {
        LazyVGrid(columns: threeColumns, spacing: 0) {
            ForEach(0..<store.deskCount, id: \.self) { desk in
                DeskSlot(desk: desk, bubbleOffset: -6, select: select) { c, frame in
                    VStack(spacing: 2) {
                        if let c {
                            SpriteView(coworker: c, frame: frame, size: 64)
                        } else {
                            Text(L.t("Restocking")).skinFont(12).foregroundStyle(Color(hex: 0x9A8A8A)).frame(height: 64)
                        }
                        Rectangle().fill(.clear).frame(height: 5)
                            .overlay(Coil().stroke(Color(hex: 0x9AA7B0), lineWidth: 2))
                            .padding(.horizontal, 10)
                        Text(verbatim: Self.code(desk) + " · " + (c.map { L.coins(store.rate(of: $0, focus: store.focusing)) } ?? "--") + L.t("/min"))
                            .font(.system(size: 11, weight: .semibold, design: .monospaced))
                            .foregroundStyle(Color(hex: 0x7DFF6B))
                            .lineLimit(1)
                            .minimumScaleFactor(0.7)
                            .padding(.horizontal, 4)
                            .background(RoundedRectangle(cornerRadius: 2).fill(Color(hex: 0x222222)))
                    }
                    .padding(.top, 6)
                    .padding(.bottom, 10)
                    .frame(maxWidth: .infinity)
                    .overlay(alignment: .bottom) { Rectangle().fill(Color(hex: 0x9AA7B0)).frame(height: 5).padding(.horizontal, -6) }
                }
            }
        }
        .padding(8)
        .background {
            ZStack {
                Color(hex: 0xF4C9C6)
                LinearGradient(colors: [.white.opacity(0.55), Color(hex: 0xBEE1F5).opacity(0.4), .white.opacity(0.2)],
                               startPoint: .topLeading, endPoint: .bottomTrailing)
            }
        }
        .clipShape(RoundedRectangle(cornerRadius: 8))
        .overlay(RoundedRectangle(cornerRadius: 8).strokeBorder(Color(hex: 0x8F1814), lineWidth: 4))
    }

    /// "A1", "A2", "A3", "B1"…
    static func code(_ desk: Int) -> String {
        ["A", "B", "C", "D", "E", "F"][min(5, desk / 3)] + "\(desk % 3 + 1)"
    }
}

/// The spiral coil a vending machine pushes snacks off.
private struct Coil: Shape {
    func path(in r: CGRect) -> Path {
        Path { p in
            var x = r.minX
            while x < r.maxX {
                p.move(to: CGPoint(x: x, y: r.maxY))
                p.addLine(to: CGPoint(x: x + 3, y: r.minY))
                x += 7
            }
        }
    }
}
