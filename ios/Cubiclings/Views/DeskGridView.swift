import SwiftUI

struct DeskGridView: View {
    @EnvironmentObject private var store: OfficeStore
    @State private var selectedDesk: Int?

    private var columns: [GridItem] { Array(repeating: GridItem(.flexible(), spacing: 10), count: 3) }

    var body: some View {
        LazyVGrid(columns: columns, spacing: 10) {
            ForEach(0..<store.deskCount, id: \.self) { desk in
                DeskView(desk: desk, coworker: store.coworker(atDesk: desk))
                    .onTapGesture { if store.coworker(atDesk: desk) != nil { selectedDesk = desk } }
            }
        }
        .padding(.horizontal, 10)
        .padding(.top, OfficeBackdrop.wallHeight + 6)
        .padding(.bottom, 10)
        .background(OfficeBackdrop())
        .clipShape(RoundedRectangle(cornerRadius: 14))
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
        VStack(spacing: 2) {
            ZStack(alignment: .bottom) {
                RoundedRectangle(cornerRadius: 6).fill(.white.opacity(0.18))
                if let c = coworker {
                    SpriteView(coworker: c, frame: frame, size: 64)
                        .padding(.bottom, 10)
                } else {
                    Text(L.t("Empty desk", "空工位"))
                        .font(.caption2)
                        .opacity(0.5)
                        .padding(.bottom, 34)
                }
                Rectangle().fill(Theme.desk).frame(height: 12)
                    .overlay(alignment: .bottom) { Rectangle().fill(Theme.deskDark).frame(height: 3) }
            }
            .frame(height: 92)
            Text(coworker?.name ?? " ")
                .font(.caption2.weight(.semibold))
                .lineLimit(1)
        }
        .accessibilityElement(children: .ignore)
        .accessibilityLabel(accessibilityText)
        .accessibilityAddTraits(coworker == nil ? [] : .isButton)
    }

    private var accessibilityText: String {
        guard let c = coworker else { return L.t("Empty desk", "空工位") }
        return L.t("\(c.name), \(c.job), level \(store.level(of: c))", "\(c.name)，\(c.job)，等級 \(store.level(of: c))")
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
                Text(L.t("Signature move: \(c.signature.name)", "招牌動作：\(c.signature.name)"))
                    .font(.caption.weight(.semibold))
                    .opacity(0.75)
                Text("\(c.job) · \(c.style.label) · \(c.rarity.label)")
                    .font(.subheadline)
                Text(c.intro)
                    .font(.callout.italic())
                    .multilineTextAlignment(.center)
                    .padding(.horizontal)
                Text(L.t("Level \(store.level(of: c))", "等級 \(store.level(of: c))"))
                Text(L.t("\(L.coins(store.rate(of: c, focus: true)))/min focused · \(L.coins(store.rate(of: c, focus: false)))/min away",
                         "專注 \(L.coins(store.rate(of: c, focus: true)))/分 · 離開 \(L.coins(store.rate(of: c, focus: false)))/分"))
                    .font(.footnote.monospaced())
                if desk != 0 {
                    Button(L.t("Send home (keeps their level)", "請回家（保留等級）"), role: .destructive) {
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
