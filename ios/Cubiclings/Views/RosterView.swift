import SwiftUI

/// Everyone you could ever hire (PRD 4.8): full colour once hired, a silhouette until then.
/// Tap anyone for their card.
struct RosterView: View {
    @EnvironmentObject private var store: OfficeStore
    @Environment(\.dismiss) private var dismiss
    @State private var selected: Coworker?

    var body: some View {
        let met = Coworker.all.filter { store.level(of: $0) > 0 }.count
        NavigationStack {
            ScrollView {
                Text(L.t("\(met) of \(Coworker.all.count) met", "已認識 \(met) / \(Coworker.all.count) 位"))
                    .font(.footnote.monospaced()).opacity(0.7)
                LazyVGrid(columns: Array(repeating: GridItem(.flexible(), spacing: 10), count: 3), spacing: 14) {
                    ForEach(Coworker.all) { c in
                        let level = store.level(of: c)
                        Button { selected = c } label: {
                            VStack(spacing: 3) {
                                SpriteView(coworker: c, frame: level > 0 ? .happy : .idle, grey: level == 0, size: 64)
                                Text(level > 0 ? c.name : "???").font(.caption.weight(.semibold)).lineLimit(1)
                                HStack(spacing: 4) {
                                    RarityBadge(rarity: c.rarity)
                                    if level > 0 { Text("Lv \(level)").font(.caption2.monospaced()) }
                                }
                                Text(level > 0 ? c.job : " ").font(.caption2).opacity(0.7).lineLimit(1)
                            }
                            .padding(.vertical, 8)
                            .frame(maxWidth: .infinity)
                            .background(RoundedRectangle(cornerRadius: 10).fill(.white.opacity(level > 0 ? 0.7 : 0.35)))
                        }
                        .buttonStyle(.plain)
                    }
                }
                .padding(16)
            }
            .background(Theme.paper.ignoresSafeArea())
            .foregroundStyle(Theme.ink)
            .navigationTitle(L.t("Roster", "同事名冊"))
            .navigationBarTitleDisplayMode(.inline)
            .toolbar {
                ToolbarItem(placement: .confirmationAction) { Button(L.t("Done", "完成")) { dismiss() } }
            }
            .sheet(item: $selected) { RosterCard(coworker: $0).presentationDetents([.medium]) }
        }
    }
}

struct RarityBadge: View {
    let rarity: Rarity

    var body: some View {
        Text(rarity.label)
            .font(.caption2.bold()).foregroundStyle(.white)
            .padding(.horizontal, 4)
            .background(Capsule().fill(Theme.rarity(rarity)))
    }
}

/// One coworker's card. Unmet coworkers keep their name secret but say where to find them.
struct RosterCard: View {
    @EnvironmentObject private var store: OfficeStore
    let coworker: Coworker

    private var whereToFind: String {
        if coworker.pack == 2 && !store.available(coworker) {
            return L.t("Comes with the Remote Crew coworker pack.", "購買「遠端小組」同事包後加入。")
        }
        if coworker.inPack && !store.available(coworker) {
            return L.t("Comes with the Pantry Pals coworker pack.", "購買「茶水間夥伴」同事包後加入。")
        }
        if !coworker.isFree && !coworker.inPack && !store.fullGame {
            return L.t("Walks past the job market in the full game.", "完整版的人才市場才會出現。")
        }
        if coworker.rarity == .ssr {
            return L.t("Only shows up once you run your own firm.", "要等你自己開公司才會出現。")
        }
        return L.t("Keep an eye on the job market.", "留意人才市場，總會走過來的。")
    }

    var body: some View {
        let level = store.level(of: coworker)
        let met = level > 0
        VStack(spacing: 10) {
            if met {
                SignatureSprite(coworker: coworker, size: 104)
            } else {
                SpriteView(coworker: coworker, frame: .idle, grey: true, size: 104)
            }
            Text(met ? coworker.name : "???").font(Theme.pixelFont(20))
            HStack(spacing: 6) {
                RarityBadge(rarity: coworker.rarity)
                Text(met ? "\(coworker.job) · \(coworker.style.label)" : coworker.style.label).font(.subheadline)
            }
            if met {
                Text(coworker.intro).font(.callout.italic()).multilineTextAlignment(.center)
                Text(L.t("Signature move: \(coworker.signature.name)", "招牌動作：\(coworker.signature.name)"))
                    .font(.caption.weight(.semibold))
                Text(L.t("Level \(level)", "等級 \(level)")).font(.footnote.monospaced())
            } else {
                Text(whereToFind).font(.callout).multilineTextAlignment(.center)
            }
            Text(coworker.style.explanation).font(.footnote).opacity(0.7).multilineTextAlignment(.center)
        }
        .padding(24)
        .frame(maxWidth: .infinity, maxHeight: .infinity)
        .background(Theme.paper.ignoresSafeArea())
        .foregroundStyle(Theme.ink)
    }
}
