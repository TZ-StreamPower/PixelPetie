import SwiftUI

/// What the full game adds and what it costs. No timers, no pressure (PRD 4.9).
struct UnlockView: View {
    @EnvironmentObject private var store: OfficeStore
    @EnvironmentObject private var purchases: Purchases
    @Environment(\.dismiss) private var dismiss

    private let paidCrew: [Coworker] = Coworker.all.filter { !$0.isFree }

    var body: some View {
        NavigationStack {
            ScrollView {
                VStack(alignment: .leading, spacing: 18) {
                    LazyVGrid(columns: Array(repeating: GridItem(.flexible(), spacing: 4), count: 5), spacing: 4) {
                        ForEach(paidCrew) { c in
                            SpriteView(coworker: c, frame: .wave, grey: !store.fullGame, size: 52)
                        }
                    }
                    VStack(alignment: .leading, spacing: 8) {
                        Text(L.t("Full game", "完整版")).font(Theme.pixelFont(22))
                        bullet(L.t("All 18 coworkers walk past the job market", "全部 18 位同事都會出現在人才市場"))
                        bullet(L.t("Job hop through 4 more companies, up to your own", "再跳槽 4 次，一路做到自己開公司"))
                        bullet(L.t("Every office scene", "所有辦公室場景"))
                        bullet(L.t("One purchase, yours for good. No ads, no loot boxes.", "一次購買，永久擁有。沒有廣告，沒有抽卡。"))
                    }
                    if store.fullGame {
                        Label(L.t("Unlocked. Thank you!", "已解鎖，謝謝支持！"), systemImage: "checkmark.seal.fill")
                            .font(.headline).foregroundStyle(Theme.accent)
                    } else {
                        buyButton(Purchases.ID.fullGame, label: L.t("Unlock", "解鎖"), fallback: "$4.99", prominent: true)
                    }

                    Divider()
                    VStack(alignment: .leading, spacing: 8) {
                        Text(L.t("Supporter pack", "支持者包")).font(Theme.pixelFont(18))
                        bullet(L.t("A supporter badge on your crew", "同事們戴上「支持者工牌」"))
                        bullet(L.t("A thank-you in Settings, plus two payslip styles when payslips arrive",
                                   "設定頁的感謝名單，以及工資條上線後的兩款專屬樣式"))
                        bullet(L.t("Optional. It just helps a tiny studio keep going.", "完全自願，用來支持小團隊繼續做下去。"))
                    }
                    if store.supporter {
                        Label(L.t("You're a supporter ♥", "你是支持者 ♥"), systemImage: "heart.fill")
                            .foregroundStyle(Theme.accent)
                    } else {
                        buyButton(Purchases.ID.supporter, label: L.t("Support", "支持"), fallback: "$2.99", prominent: false)
                    }

                    Button(L.t("Restore purchases", "恢復購買")) { Task { await purchases.restore() } }
                        .font(.footnote)
                        .frame(maxWidth: .infinity)
                    if let message = purchases.message {
                        Text(message).font(.footnote).frame(maxWidth: .infinity)
                    }
                }
                .padding(20)
            }
            .background(Theme.paper.ignoresSafeArea())
            .foregroundStyle(Theme.ink)
            .disabled(purchases.busy)
            .toolbar {
                ToolbarItem(placement: .cancellationAction) {
                    Button(L.t("Close", "關閉")) { dismiss() }
                }
            }
        }
        .task { if purchases.products.isEmpty { await purchases.loadProducts() } }
    }

    private func bullet(_ text: String) -> some View {
        HStack(alignment: .firstTextBaseline, spacing: 8) {
            Text("•")
            Text(text).font(.callout)
        }
    }

    private func buyButton(_ id: String, label: String, fallback: String, prominent: Bool) -> some View {
        Button {
            Task { await purchases.buy(id) }
        } label: {
            Text("\(label) · \(purchases.price(id, fallback: fallback))")
                .font(.headline)
                .foregroundStyle(prominent ? .white : Theme.ink)
                .frame(maxWidth: .infinity)
                .padding(.vertical, 6)
        }
        .buttonStyle(.borderedProminent)
        .tint(prominent ? Theme.accent : Theme.desk.opacity(0.5))
    }
}
