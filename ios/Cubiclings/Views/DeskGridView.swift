import SwiftUI

struct DeskGridView: View {
    @EnvironmentObject private var store: OfficeStore
    @Environment(\.skin) private var skin
    @State private var selectedDesk: Int?

    private var columns: [GridItem] { Array(repeating: GridItem(.flexible(), spacing: 10), count: 3) }

    var body: some View {
        let grid = LazyVGrid(columns: columns, spacing: 12) {
            ForEach(0..<store.deskCount, id: \.self) { desk in
                DeskView(desk: desk, coworker: store.coworker(atDesk: desk))
                    .onTapGesture { if store.coworker(atDesk: desk) != nil { selectedDesk = desk } }
            }
        }
        .padding(.horizontal, 10)
        Group {
            switch skin.theme.desks {
            case .cards:
                grid
                    .padding(.top, OfficeBackdrop.wallHeight + 14)
                    .padding(.bottom, 12)
                    .background(OfficeBackdrop(company: store.company.index))
                    .overlay(alignment: .top) {
                        // The wall's skirting line, inked like the rest of the skin.
                        Rectangle().fill(skin.palette.ink).frame(height: 3).offset(y: OfficeBackdrop.wallHeight)
                    }
                    .chunky(radius: 8)
            case .icons:
                grid
                    .padding(.vertical, 12)
                    .background(DesktopGrid())
                    .bevel(raised: false, fill: Color(hex: 0xD8D8D8))
                    .padding(3)
                    .skinPanel(title: skin.theme.words.desks, icon: "🖥", padding: 0)
            case .glow:
                grid
                    .padding(.top, OfficeBackdrop.wallHeight + 14)
                    .padding(.bottom, 12)
                    .background {
                        ZStack(alignment: .top) {
                            OfficeBackdrop(company: store.company.index, hour: 23)
                                .overlay(Color(hex: 0x0B0820).opacity(0.55))
                            NeonFloor().padding(.top, OfficeBackdrop.wallHeight)
                        }
                    }
                    .overlay(alignment: .top) {
                        Rectangle().fill(skin.palette.blue).frame(height: 3).offset(y: OfficeBackdrop.wallHeight)
                            .shadow(color: skin.palette.blue, radius: 6)
                    }
                    .clipShape(RoundedRectangle(cornerRadius: 10))
                    .neonFrame(color: skin.palette.blue, fill: .clear)
                    .overlay(alignment: .topTrailing) {
                        Text(L.t("Still working late")).skinFont(14)
                            .padding(.horizontal, 6).padding(.vertical, 2)
                            .neonFrame(color: skin.palette.ink, fill: Color(hex: 0x0B0820).opacity(0.8), radius: 4)
                            .neonText(skin.palette.ink)
                            .padding(10)
                            .accessibilityHidden(true)
                    }
            default:
                SkinDesks { selectedDesk = $0 }
            }
        }
        .sheet(item: Binding(get: { selectedDesk.map { DeskSelection(desk: $0) } },
                             set: { selectedDesk = $0?.desk })) { selection in
            CoworkerSheet(desk: selection.desk)
                .presentationDetents([.medium])
        }
    }
}

/// The grey grid behind desktop icons.
private struct DesktopGrid: View {
    var body: some View {
        Canvas { ctx, size in
            var x: CGFloat = 0
            while x < size.width {
                ctx.fill(Path(CGRect(x: x, y: 0, width: 1, height: size.height)), with: .color(Color(hex: 0xBFBFBF)))
                x += 24
            }
            var y: CGFloat = 0
            while y < size.height {
                ctx.fill(Path(CGRect(x: 0, y: y, width: size.width, height: 1)), with: .color(Color(hex: 0xBFBFBF)))
                y += 24
            }
        }
    }
}

/// A cyan grid on a dark floor, under the neon desks.
private struct NeonFloor: View {
    var body: some View {
        Canvas { ctx, size in
            let line = Color(hex: 0x2EF2FF).opacity(0.13)
            var x: CGFloat = 0
            while x < size.width { ctx.fill(Path(CGRect(x: x, y: 0, width: 1, height: size.height)), with: .color(line)); x += 32 }
            var y: CGFloat = 0
            while y < size.height { ctx.fill(Path(CGRect(x: 0, y: y, width: size.width, height: 1)), with: .color(line)); y += 32 }
        }
        .background(Color(hex: 0x1B1433))
    }
}

private struct DeskSelection: Identifiable {
    let desk: Int
    var id: Int { desk }
}

struct DeskView: View {
    @EnvironmentObject private var store: OfficeStore
    @Environment(\.skin) private var skin
    let desk: Int
    let coworker: Coworker?

    /// How many ticks between signature moves at one desk; desks are staggered.
    static let signatureEvery = 15

    private var frame: SpriteFrame {
        guard let c = coworker else { return .idle }
        return Self.frame(for: c, desk: desk, store: store)
    }

    /// What a coworker at a desk is doing this tick: working, slacking, celebrating or their signature move.
    static func frame(for c: Coworker, desk: Int, store: OfficeStore) -> SpriteFrame {
        let beat = store.revision + desk
        if store.celebrating { return beat % 2 == 0 ? .celebrate : .happy }
        return signatureFrame(for: c, beat: store.revision + desk * 4, focusing: store.focusing)
            ?? (store.focusing ? (c.style == .slacker && beat % 7 == 0 ? .yawn : (beat % 2 == 0 ? .workLeft : .workRight))
                : (c.style == .slacker ? .sleep : (beat % 5 == 0 ? .blink : .idle)))
    }

    /// The signature-move frame for this beat, or nil when the coworker is not performing it.
    /// While you focus they show it less often so the office still looks busy.
    static func signatureFrame(for c: Coworker, beat: Int, focusing: Bool) -> SpriteFrame? {
        let period = focusing ? signatureEvery * 2 : signatureEvery
        let step = ((beat % period) + period) % period
        let frames = c.signature.frames
        return step < frames.count ? frames[step] : nil
    }

    var body: some View {
        let p = skin.palette
        let kind = skin.theme.desks
        VStack(spacing: 2) {
            ZStack(alignment: .bottom) {
                if let c = coworker {
                    SpriteView(coworker: c, frame: frame, size: kind == .icons ? 72 : 68)
                        .opacity(kind == .icons && c.style == .slacker && !store.focusing ? 0.55 : 1)
                        .padding(.bottom, kind == .cards ? 10 : 0)
                } else {
                    VStack(spacing: 2) {
                        Text(kind == .icons ? "📁" : L.t("Empty desk"))
                        Text(verbatim: kind == .icons ? L.t("Empty desk") : Memes.hiring)
                    }
                    .skinFont(12, relativeTo: .caption2)
                    .foregroundStyle(p.muted)
                    .padding(.bottom, kind == .cards ? 30 : 24)
                }
                if kind == .cards {
                    Rectangle().fill(Theme.desk).frame(height: 12)
                        .overlay(alignment: .bottom) { Rectangle().fill(Theme.deskDark).frame(height: 3) }
                }
            }
            .frame(height: kind == .cards ? 88 : 78)
            .overlay(alignment: kind == .glow ? .topTrailing : .bottomTrailing) {
                if let c = coworker { levelTag(c, kind: kind, p) }
            }
            nameLabel(kind: kind, p)
        }
        .padding(.top, 6)
        .background {
            if kind == .cards {
                let shape = RoundedRectangle(cornerRadius: 6, style: .continuous)
                if coworker == nil {
                    shape.fill(p.card.opacity(0.55))
                        .overlay(shape.strokeBorder(p.muted, style: StrokeStyle(lineWidth: 2.5, dash: [6, 4])))
                } else {
                    shape.fill(p.card)
                        .overlay(shape.strokeBorder(p.ink, lineWidth: 3))
                        .background(shape.fill(p.ink).offset(x: 3, y: 3))
                }
            } else if kind == .glow, coworker != nil {
                Ellipse().fill(RadialGradient(colors: [p.blue.opacity(0.35), .clear], center: .center,
                                              startRadius: 0, endRadius: 50))
                    .frame(height: 50).frame(maxHeight: .infinity, alignment: .bottom).padding(.bottom, 14)
            }
        }
        .overlay(alignment: kind == .icons ? .topTrailing : .top) {
            if let c = coworker, let line = Memes.bubble(for: c, desk: desk, tick: store.revision, focusing: store.focusing) {
                SpeechBubble(text: line)
                    .offset(y: kind == .icons ? -4 : -14)
                    .transition(.scale(scale: 0.6, anchor: .bottomLeading).combined(with: .opacity))
                    .accessibilityHidden(true)
            }
        }
        .animation(.spring(duration: 0.25), value: coworker.flatMap {
            Memes.bubble(for: $0, desk: desk, tick: store.revision, focusing: store.focusing)
        })
        .zIndex(Double(desk))
        .accessibilityElement(children: .ignore)
        .accessibilityLabel(accessibilityText)
        .accessibilityAddTraits(coworker == nil ? [] : .isButton)
    }

    @ViewBuilder
    private func levelTag(_ c: Coworker, kind: DeskKind, _ p: SkinPalette) -> some View {
        let level = store.level(of: c)
        switch kind {
        case .cards:
            PixelTag(text: "Lv\(level)", fill: level >= 3 ? p.gold : p.blue, textColor: level >= 3 ? p.ink : .white, size: 10)
                .padding(.trailing, 4)
                .padding(.bottom, 16)
        case .icons:
            EmptyView()
        case .glow:
            Text(verbatim: "LV\(level)").skinNumber(8).neonText(p.gold).padding(4)
        default:
            EmptyView()
        }
    }

    @ViewBuilder
    private func nameLabel(kind: DeskKind, _ p: SkinPalette) -> some View {
        let name = coworker?.name ?? " "
        switch kind {
        case .cards:
            Text(name).skinFont(12, relativeTo: .caption2).lineLimit(1).minimumScaleFactor(0.7).padding(.bottom, 4)
        case .icons:
            Text(coworker == nil ? " " : name + ".exe")
                .skinFont(12, relativeTo: .caption2).lineLimit(1).minimumScaleFactor(0.6)
                .foregroundStyle(desk == 1 && coworker != nil ? .white : .black)
                .padding(.horizontal, 3)
                .background(desk == 1 && coworker != nil ? p.blue : .clear)
                .padding(.bottom, 4)
        case .glow:
            Text(name).skinFont(12, relativeTo: .caption2).lineLimit(1).minimumScaleFactor(0.7)
                .foregroundStyle(Color(hex: 0xCFC7EF)).padding(.bottom, 4)
        default:
            Text(name).skinFont(12, relativeTo: .caption2).lineLimit(1)
        }
    }

    private var accessibilityText: String { Self.accessibilityText(coworker, store: store) }

    static func accessibilityText(_ coworker: Coworker?, store: OfficeStore) -> String {
        guard let c = coworker else { return L.t("Empty desk") }
        return L.t("\(c.name), \(c.job), level \(store.level(of: c))")
    }
}

struct CoworkerSheet: View {
    @EnvironmentObject private var store: OfficeStore
    @Environment(\.dismiss) private var dismiss
    let desk: Int

    var body: some View {
        if let c = store.coworker(atDesk: desk) {
            VStack(spacing: 12) {
                SignatureSprite(coworker: c, size: 96)
                Text(c.name).font(Theme.pixelFont(20))
                Text(L.t("Signature move: \(c.signature.title)"))
                    .font(.caption.weight(.semibold))
                    .opacity(0.75)
                Text(verbatim: "\(c.job) · \(c.style.label) · \(c.rarity.label)")
                    .font(.subheadline)
                Text(c.intro)
                    .font(.callout.italic())
                    .multilineTextAlignment(.center)
                    .padding(.horizontal)
                Text(L.t("Level \(store.level(of: c))"))
                Text(L.t("\(L.coins(store.rate(of: c, focus: true)))/min focused · \(L.coins(store.rate(of: c, focus: false)))/min away"))
                    .font(.footnote.monospaced())
                if desk != 0 {
                    Button(L.t("Send home (keeps their level)"), role: .destructive) {
                        store.sendHome(desk: desk)
                        dismiss()
                    }
                    .buttonStyle(.bordered)
                }
            }
            .padding()
        }
    }
}

