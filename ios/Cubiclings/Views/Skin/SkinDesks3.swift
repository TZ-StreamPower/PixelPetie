import SwiftUI

// Desk layouts for the third batch: polaroids on a cork board, a handheld's screen, cultivators with
// auras, a self-knocking wooden fish, a hospital ward and a night-vision camera.

private let columns3 = Array(repeating: GridItem(.flexible(), spacing: 10), count: 3)

/// Picks the third-batch desk layout.
struct SkinDesks3: View {
    @Environment(\.skin) private var skin
    let select: (Int) -> Void

    var body: some View {
        switch skin.theme.desks {
        case .polaroids: PolaroidDesks(select: select)
        case .handheld: HandheldDesks(select: select)
        case .immortals: ImmortalDesks(select: select)
        case .woodenFish: WoodenFishDesks(select: select)
        case .ward: WardDesks(select: select)
        case .cctv: CCTVDesks(select: select)
        default: SkinDesks4(select: select)
        }
    }
}

// MARK: - 07 · polaroids

private struct PolaroidDesks: View {
    @EnvironmentObject private var store: OfficeStore
    let select: (Int) -> Void
    private let tilt: [Double] = [-3, 2, -1.5, 2.5, -2, 1.5, -2.5, 1, -1]

    var body: some View {
        LazyVGrid(columns: columns3, spacing: 14) {
            ForEach(0..<store.deskCount, id: \.self) { desk in
                DeskSlot(desk: desk, bubbleOffset: -10, select: select) { c, frame in
                    Group {
                        if let c {
                            VStack(spacing: 4) {
                                SpriteView(coworker: c, frame: frame, size: 64)
                                    .frame(maxWidth: .infinity)
                                    .background(Color(hex: 0xEDEDED))
                                Text(c.name + (c.style == .slacker && !store.focusing ? " 💤" : ""))
                                    .skinFont(13).lineLimit(1).minimumScaleFactor(0.7)
                            }
                            .padding(6)
                            .padding(.bottom, 4)
                            .background(Rectangle().fill(.white).shadow(color: .black.opacity(0.3), radius: 3, x: 1, y: 3))
                        } else {
                            Text(L.t("Hiring! Tear one off"))
                                .skinFont(13)
                                .multilineTextAlignment(.center)
                                .frame(maxWidth: .infinity, minHeight: 92)
                                .stickyNote(Color(hex: 0xF8BBD0))
                        }
                    }
                    .foregroundStyle(Color(hex: 0x2B2B2B))
                    .rotationEffect(.degrees(tilt[desk % tilt.count]))
                }
            }
        }
        .padding(.vertical, 6)
    }
}

// MARK: - 08 · handheld

private struct HandheldDesks: View {
    @EnvironmentObject private var store: OfficeStore
    let select: (Int) -> Void

    var body: some View {
        VStack(alignment: .leading, spacing: 8) {
            LazyVGrid(columns: columns3, spacing: 10) {
                ForEach(0..<store.deskCount, id: \.self) { desk in
                    DeskSlot(desk: desk, bubbleOffset: -10, select: select) { c, frame in
                        Group {
                            if let c {
                                SpriteView(coworker: c, frame: frame, grey: true, size: 66).colorMultiply(Handheld.screen)
                            } else {
                                Text(verbatim: "· · ·").skinNumber(10).foregroundStyle(Handheld.mid).frame(height: 66)
                            }
                        }
                        .frame(maxWidth: .infinity)
                    }
                }
            }
            .padding(10)
            .background(Handheld.screen)
            Text(verbatim: "CUBICLINGS COLOR")
                .font(.system(size: 13, weight: .heavy).italic())
                .foregroundStyle(Color(hex: 0x2B2A8C))
        }
        .padding(12)
        .background(RoundedRectangle(cornerRadius: 10).fill(Handheld.bezel))
    }
}

// MARK: - 09 · cultivators

private struct ImmortalDesks: View {
    @EnvironmentObject private var store: OfficeStore
    @Environment(\.skin) private var skin
    let select: (Int) -> Void

    private func realm(_ c: Coworker) -> String {
        if c.style == .slacker && !store.focusing { return L.t("In seclusion") }
        let level = store.level(of: c)
        let realm = SectWallet.realm(level >= 5 ? 2 : (level >= 3 ? 1 : 0))
        return L.t("\(realm) stage")
    }

    var body: some View {
        let p = skin.palette
        LazyVGrid(columns: columns3, spacing: 14) {
            ForEach(0..<store.deskCount, id: \.self) { desk in
                DeskSlot(desk: desk, bubbleOffset: -6, select: select) { c, frame in
                    VStack(spacing: 2) {
                        Circle()
                            .fill(RadialGradient(colors: [Color(hex: 0x7FD6A8).opacity(c == nil ? 0.15 : 0.6), .clear],
                                                 center: .center, startRadius: 0, endRadius: 24))
                            .frame(width: 48, height: 30)
                        if let c {
                            SpriteView(coworker: c, frame: frame, size: 64)
                            Text(c.name).skinFont(14).lineLimit(1)
                            Text(verbatim: realm(c)).skinFont(11).foregroundStyle(Color(hex: 0x4F8A65))
                        } else {
                            Text(L.t("Seat awaits")).skinFont(13).foregroundStyle(p.muted).frame(height: 96)
                        }
                    }
                    .frame(maxWidth: .infinity)
                }
            }
        }
    }
}

// MARK: - 10 · wooden fish

/// A big wooden fish whose mallet knocks once a tick ("merit +1"), and the coworkers sitting in a row below.
private struct WoodenFishDesks: View {
    @EnvironmentObject private var store: OfficeStore
    @Environment(\.skin) private var skin
    @Environment(\.accessibilityReduceMotion) private var reduceMotion
    @State private var taps = 0
    let select: (Int) -> Void

    var body: some View {
        let p = skin.palette
        let beat = store.revision + taps
        let down = !reduceMotion && beat % 2 == 0
        VStack(spacing: 14) {
            ZStack {
                Ellipse()
                    .fill(RadialGradient(colors: [Color(hex: 0xC27A3E), Color(hex: 0x7A4418)], center: UnitPoint(x: 0.4, y: 0.35),
                                         startRadius: 4, endRadius: 140))
                    .frame(width: 230, height: 150)
                    .overlay(Capsule().fill(Color(hex: 0x3A1E08)).frame(width: 170, height: 12).offset(y: 30))
                    .shadow(color: Color(hex: 0xFF9D00).opacity(0.25), radius: 20)
                    .scaleEffect(down ? 0.97 : 1)
                Capsule().fill(Color(hex: 0xA0652C)).frame(width: 150, height: 12)
                    .overlay(alignment: .leading) { Circle().fill(Color(hex: 0xB9773A)).frame(width: 26, height: 26).offset(x: -8) }
                    .rotationEffect(.degrees(down ? -28 : -44), anchor: .trailing)
                    .offset(x: 90, y: -66)
                Text(L.t("Merit +1")).skinFont(18).foregroundStyle(p.gold)
                    .opacity(down ? 1 : 0.25)
                    .offset(x: -110, y: -60)
                Text(L.t("Burnout -1")).skinFont(18).foregroundStyle(p.gold)
                    .opacity(down ? 0.25 : 1)
                    .offset(x: 80, y: -112)
                Text(verbatim: "+" + L.coins(store.focusing ? store.focusRate : store.idleRate))
                    .skinFont(18).foregroundStyle(p.muted)
                    .offset(x: 140, y: 10)
            }
            .frame(height: 230)
            .animation(.easeOut(duration: 0.12), value: down)
            .contentShape(Rectangle())
            .onTapGesture { taps += 1; Sound.play(.coins) }
            .accessibilityLabel(L.t("Wooden fish"))
            .accessibilityAddTraits(.isButton)
            Text(L.t("“The pie is empty; the merit is real.”")).skinFont(14).foregroundStyle(p.muted)
            HStack(alignment: .top, spacing: 2) {
                ForEach(0..<store.deskCount, id: \.self) { desk in
                    DeskSlot(desk: desk, bubbleOffset: -10, select: select) { c, frame in
                        VStack(spacing: 2) {
                            if let c {
                                SpriteView(coworker: c, frame: frame, size: 50).opacity(0.85)
                                Text(c.name).skinFont(11).foregroundStyle(p.muted).lineLimit(1).minimumScaleFactor(0.6)
                            } else {
                                Text(verbatim: "○").foregroundStyle(p.muted).frame(height: 50)
                            }
                        }
                        .frame(maxWidth: .infinity)
                    }
                }
            }
        }
    }
}

// MARK: - 11 · ward

private struct WardDesks: View {
    @EnvironmentObject private var store: OfficeStore
    @Environment(\.skin) private var skin
    let select: (Int) -> Void

    var body: some View {
        let p = skin.palette
        VStack(alignment: .leading, spacing: 8) {
            Text(L.t("Colleagues on the ward")).skinFont(12).foregroundStyle(p.muted)
            LazyVGrid(columns: Array(repeating: GridItem(.flexible(), spacing: 4), count: 5), spacing: 10) {
                ForEach(0..<store.deskCount, id: \.self) { desk in
                    DeskSlot(desk: desk, bubbleOffset: -10, select: select) { c, frame in
                        VStack(spacing: 2) {
                            if let c {
                                SpriteView(coworker: c, frame: frame, size: 52)
                                Text(c.name).skinFont(11).lineLimit(1).minimumScaleFactor(0.6)
                            } else {
                                Text(verbatim: "+").skinFont(18).foregroundStyle(p.muted).frame(height: 52)
                                Text(L.t("Free bed")).skinFont(11).foregroundStyle(p.muted)
                            }
                        }
                        .frame(maxWidth: .infinity)
                    }
                }
            }
        }
        .padding(12)
        .background(RoundedRectangle(cornerRadius: 12).fill(.white))
        .shadow(color: .black.opacity(0.08), radius: 6, y: 2)
    }
}

// MARK: - 12 · CCTV

/// The desk camera in night-vision green, with AI boxes on who is really working and who is reasonably
/// slacking, plus two small cameras for the pantry and the door.
private struct CCTVDesks: View {
    @EnvironmentObject private var store: OfficeStore
    @Environment(\.skin) private var skin
    let select: (Int) -> Void

    private static let green = Color(hex: 0x7DFF8A)

    var body: some View {
        let p = skin.palette
        VStack(spacing: 8) {
            VStack(alignment: .leading, spacing: 8) {
                HStack(spacing: 6) {
                    Circle().fill(Color(hex: 0xFF3B30)).frame(width: 9, height: 9)
                    Text(L.t("REC · Meow supervisor on duty")).skinFont(15)
                }
                LazyVGrid(columns: columns3, spacing: 14) {
                    ForEach(0..<store.deskCount, id: \.self) { desk in
                        DeskSlot(desk: desk, bubbleOffset: -12, select: select) { c, frame in
                            Group {
                                if let c {
                                    SpriteView(coworker: c, frame: frame, grey: true, size: 70)
                                        .colorMultiply(Self.green)
                                        .padding(4)
                                        .overlay { box(for: c, desk: desk) }
                                } else {
                                    Text(L.t("No signal")).skinFont(12).foregroundStyle(p.muted).frame(height: 78)
                                }
                            }
                            .frame(maxWidth: .infinity)
                        }
                    }
                }
            }
            .padding(10)
            .frame(maxWidth: .infinity, alignment: .leading)
            .background(Color(hex: 0x0B1F0B))
            .overlay(Rectangle().strokeBorder(Self.green.opacity(0.5), lineWidth: 1.5))
            HStack(spacing: 8) {
                smallCam(L.t("CAM-02 Pantry"), desk: 0, caption: L.t("Refill #\(store.sessionsToday + 1)"))
                smallCam(L.t("CAM-03 Door"), desk: nil, caption: store.candidate.coworker.map { L.t("Visitor: \($0.name)") } ?? L.t("Nobody"))
            }
        }
        .foregroundStyle(Self.green)
    }

    /// The AI box: red while they really work, yellow while they "reasonably" slack.
    @ViewBuilder
    private func box(for c: Coworker, desk: Int) -> some View {
        let slacking = c.style == .slacker && !store.focusing
        if store.focusing || slacking {
            let color = slacking ? Color(hex: 0xFFD23F) : Color(hex: 0xFF3B30)
            let score = slacking ? 87 : 90 + (desk * 7 + store.revision / 10) % 10
            Rectangle().strokeBorder(color, lineWidth: 2)
                .overlay(alignment: .topLeading) {
                    Text(verbatim: (slacking ? L.t("Reasonable slacking") : L.t("Really working")) + " \(score)%")
                        .font(.system(size: 9, weight: .bold, design: .monospaced))
                        .foregroundStyle(.black)
                        .lineLimit(1)
                        .fixedSize()
                        .padding(.horizontal, 2)
                        .background(color)
                        .offset(y: -12)
                }
        }
    }

    private func smallCam(_ title: String, desk: Int?, caption: String) -> some View {
        VStack(alignment: .leading, spacing: 4) {
            Text(verbatim: title).skinFont(12)
            Group {
                if let desk, let c = store.coworker(atDesk: desk) {
                    SpriteView(coworker: c, frame: .idle, grey: true, size: 44).colorMultiply(Self.green)
                } else if desk == nil, let who = store.candidate.coworker {
                    SpriteView(coworker: who, frame: .idle, grey: true, size: 44).colorMultiply(Self.green)
                } else {
                    Color.clear.frame(width: 44, height: 44)
                }
            }
            .frame(maxWidth: .infinity)
            Text(verbatim: caption).skinFont(12).foregroundStyle(Color(hex: 0xFFD23F)).lineLimit(1).minimumScaleFactor(0.7)
        }
        .padding(8)
        .frame(maxWidth: .infinity, alignment: .leading)
        .background(Color(hex: 0x0B1F0B))
        .overlay(Rectangle().strokeBorder(Self.green.opacity(0.5), lineWidth: 1.5))
        .accessibilityElement(children: .combine)
    }
}
