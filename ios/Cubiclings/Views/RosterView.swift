import SwiftUI

/// Everyone you could ever hire (PRD 4.8): full colour once hired, a silhouette until then.
struct RosterView: View {
    @EnvironmentObject private var store: OfficeStore
    @Environment(\.dismiss) private var dismiss

    var body: some View {
        let met = Coworker.all.filter { store.level(of: $0) > 0 }.count
        NavigationStack {
            ScrollView {
                Text(L.t("\(met) of \(Coworker.all.count) met", "已認識 \(met) / \(Coworker.all.count) 位"))
                    .font(.footnote.monospaced()).opacity(0.7)
                LazyVGrid(columns: Array(repeating: GridItem(.flexible(), spacing: 10), count: 3), spacing: 14) {
                    ForEach(Coworker.all) { c in
                        let level = store.level(of: c)
                        VStack(spacing: 3) {
                            SpriteView(coworker: c, frame: level > 0 ? .happy : .idle, grey: level == 0, size: 64)
                            Text(level > 0 ? c.name : "???").font(.caption.weight(.semibold)).lineLimit(1)
                            HStack(spacing: 4) {
                                Text(c.rarity.label)
                                    .font(.caption2.bold()).foregroundStyle(.white)
                                    .padding(.horizontal, 4)
                                    .background(Capsule().fill(Theme.rarity(c.rarity)))
                                if level > 0 { Text(L.t("Lv \(level)", "Lv \(level)")).font(.caption2.monospaced()) }
                            }
                            if level > 0 {
                                Text("\(c.job) · \(c.style.label)").font(.caption2).opacity(0.7).lineLimit(1)
                            }
                        }
                        .padding(.vertical, 8)
                        .frame(maxWidth: .infinity)
                        .background(RoundedRectangle(cornerRadius: 10).fill(.white.opacity(level > 0 ? 0.7 : 0.35)))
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
        }
    }
}
