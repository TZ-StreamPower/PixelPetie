import SwiftUI

/// What the full game adds and what it costs. No timers, no pressure (PRD 4.9).
struct UnlockView: View {
    @EnvironmentObject private var store: OfficeStore
    @EnvironmentObject private var purchases: Purchases
    @Environment(\.dismiss) private var dismiss

    private let paidCrew: [Coworker] = Coworker.all.filter { !$0.isFree && !$0.inPack }
    private let pantryCrew: [Coworker] = Coworker.all.filter { $0.pack == 1 }
    private let remoteCrew: [Coworker] = Coworker.all.filter { $0.pack == 2 }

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
                        bullet(L.t("All \(paidCrew.count + 3) office regulars walk past the job market", "全部 \(paidCrew.count + 3) 位正職同事都會出現在人才市場"))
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
                        HStack(spacing: 6) {
                            ForEach(pantryCrew) { c in
                                SpriteView(coworker: c, frame: .wave, grey: !store.pantryPack, size: 52)
                            }
                        }
                        Text(L.t("Coworker pack: Pantry Pals", "同事包：茶水間夥伴")).font(Theme.pixelFont(18))
                        bullet(L.t("\(pantryCrew.count) new coworkers from the pantry, each with work clothes and a signature move",
                                   "\(pantryCrew.count) 位茶水間新同事，各有工作服和招牌動作"))
                        bullet(L.t("Works with or without the full game", "有沒有完整版都能用"))
                    }
                    if store.pantryPack {
                        Label(L.t("Pantry Pals joined. Enjoy!", "茶水間夥伴已加入！"), systemImage: "cup.and.saucer.fill")
                            .font(.headline).foregroundStyle(Theme.accent)
                    } else {
                        buyButton(Purchases.ID.pantryPack, label: L.t("Get the pack", "購買同事包"), fallback: "$1.99", prominent: false)
                    }

                    Divider()
                    VStack(alignment: .leading, spacing: 8) {
                        HStack(spacing: 6) {
                            ForEach(remoteCrew) { c in
                                SpriteView(coworker: c, frame: .wave, grey: !store.remoteCrewPack, size: 52)
                            }
                        }
                        Text(L.t("Coworker pack: Remote Crew", "同事包：遠端小組")).font(Theme.pixelFont(18))
                        bullet(L.t("\(remoteCrew.count) coworkers who work from anywhere, each with work clothes and a signature move",
                                   "\(remoteCrew.count) 位在哪都能上班的新同事，各有工作服和招牌動作"))
                        bullet(L.t("Works with or without the full game", "有沒有完整版都能用"))
                    }
                    if store.remoteCrewPack {
                        Label(L.t("Remote Crew joined. Say hi on the call!", "遠端小組已加入，上線打個招呼吧！"), systemImage: "laptopcomputer")
                            .font(.headline).foregroundStyle(Theme.accent)
                    } else {
                        buyButton(Purchases.ID.remoteCrewPack, label: L.t("Get the pack", "購買同事包"), fallback: "$1.99", prominent: false)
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
