import SwiftUI

struct DeskGridView: View {
    @EnvironmentObject private var store: OfficeStore
    @Environment(\.skin) private var skin
    @State private var selectedDesk: Int?

    private var columns: [GridItem] { Array(repeating: GridItem(.flexible(), spacing: 10), count: 3) }

    var body: some View {
        LazyVGrid(columns: columns, spacing: 12) {
            ForEach(0..<store.deskCount, id: \.self) { desk in
                DeskView(desk: desk, coworker: store.coworker(atDesk: desk))
                    .onTapGesture { if store.coworker(atDesk: desk) != nil { selectedDesk = desk } }
            }
        }
        .padding(.horizontal, 10)
        .padding(.top, OfficeBackdrop.wallHeight + 14)
        .padding(.bottom, 12)
        .background(OfficeBackdrop(company: store.company.index))
        .overlay(alignment: .top) {
            // The wall's skirting line, inked like the rest of the skin.
            Rectangle().fill(skin.palette.ink).frame(height: 3).offset(y: OfficeBackdrop.wallHeight)
        }
        .chunky(radius: 8)
        .sheet(item: Binding(get: { selectedDesk.map { DeskSelection(desk: $0) } },
                             set: { selectedDesk = $0?.desk })) { selection in
            CoworkerSheet(desk: selection.desk)
                .presentationDetents([.medium])
        }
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
        let beat = store.revision + desk
        if store.celebrating { return beat % 2 == 0 ? .celebrate : .happy }
        return DeskView.signatureFrame(for: c, beat: store.revision + desk * 4, focusing: store.focusing)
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
        let shape = RoundedRectangle(cornerRadius: 6, style: .continuous)
        VStack(spacing: 2) {
            ZStack(alignment: .bottom) {
                if let c = coworker {
                    SpriteView(coworker: c, frame: frame, size: 68)
                        .padding(.bottom, 10)
                } else {
                    VStack(spacing: 2) {
                        Text(L.t("Empty desk"))
                        Text(verbatim: Memes.hiring)
                    }
                    .font(Pixel.text(12, relativeTo: .caption2))
                    .foregroundStyle(p.muted)
                    .padding(.bottom, 30)
                }
                Rectangle().fill(Theme.desk).frame(height: 12)
                    .overlay(alignment: .bottom) { Rectangle().fill(Theme.deskDark).frame(height: 3) }
            }
            .frame(height: 88)
            .overlay(alignment: .bottomTrailing) {
                if let c = coworker {
                    PixelTag(text: "Lv\(store.level(of: c))", fill: store.level(of: c) >= 3 ? p.gold : p.blue,
                             textColor: store.level(of: c) >= 3 ? p.ink : .white, size: 10)
                        .padding(.trailing, 4)
                        .padding(.bottom, 16)
                }
            }
            Text(coworker?.name ?? " ")
                .font(Pixel.text(12, relativeTo: .caption2))
                .lineLimit(1)
                .minimumScaleFactor(0.7)
                .padding(.bottom, 4)
        }
        .padding(.top, 6)
        .background {
            if coworker == nil {
                shape.fill(p.card.opacity(0.55))
                    .overlay(shape.strokeBorder(p.muted, style: StrokeStyle(lineWidth: 2.5, dash: [6, 4])))
            } else {
                shape.fill(p.card)
                    .overlay(shape.strokeBorder(p.ink, lineWidth: 3))
                    .background(shape.fill(p.ink).offset(x: 3, y: 3))
            }
        }
        .overlay(alignment: .top) {
            if let c = coworker, let line = Memes.bubble(for: c, desk: desk, tick: store.revision, focusing: store.focusing) {
                SpeechBubble(text: line)
                    .offset(y: -14)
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

    private var accessibilityText: String {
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

