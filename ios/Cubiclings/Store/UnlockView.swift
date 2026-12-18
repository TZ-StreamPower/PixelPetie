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
                        Text(L.t("Full game")).font(Theme.pixelFont(22))
                        bullet(L.t("All \(paidCrew.count + 3) office regulars walk past the job market"))
                        bullet(L.t("Job hop through 4 more companies, up to your own"))
                        bullet(L.t("Every office scene"))
                        bullet(L.t("One purchase, yours for good. No ads, no loot boxes."))
                    }
                    if store.fullGame {
                        Label(L.t("Unlocked. Thank you!"), systemImage: "checkmark.seal.fill")
                            .font(.headline).foregroundStyle(Theme.accent)
                    } else {
                        buyButton(Purchases.ID.fullGame, label: L.t("Unlock"), fallback: "$4.99", prominent: true)
                    }

                    Divider()
                    VStack(alignment: .leading, spacing: 8) {
                        HStack(spacing: 6) {
                            ForEach(pantryCrew) { c in
                                SpriteView(coworker: c, frame: .wave, grey: !store.pantryPack, size: 52)
                            }
                        }
                        Text(L.t("Coworker pack: Pantry Pals")).font(Theme.pixelFont(18))
                        bullet(L.t("\(pantryCrew.count) new coworkers from the pantry, each with work clothes and a signature move"))
                        bullet(L.t("Works with or without the full game"))
                    }
                    if store.pantryPack {
                        Label(L.t("Pantry Pals joined. Enjoy!"), systemImage: "cup.and.saucer.fill")
                            .font(.headline).foregroundStyle(Theme.accent)
                    } else {
                        buyButton(Purchases.ID.pantryPack, label: L.t("Get the pack"), fallback: "$1.99", prominent: false)
                    }

                    Divider()
                    VStack(alignment: .leading, spacing: 8) {
                        HStack(spacing: 6) {
                            ForEach(remoteCrew) { c in
                                SpriteView(coworker: c, frame: .wave, grey: !store.remoteCrewPack, size: 52)
                            }
                        }
                        Text(L.t("Coworker pack: Remote Crew")).font(Theme.pixelFont(18))
                        bullet(L.t("\(remoteCrew.count) coworkers who work from anywhere, each with work clothes and a signature move"))
                        bullet(L.t("Works with or without the full game"))
                    }
                    if store.remoteCrewPack {
                        Label(L.t("Remote Crew joined. Say hi on the call!"), systemImage: "laptopcomputer")
                            .font(.headline).foregroundStyle(Theme.accent)
                    } else {
                        buyButton(Purchases.ID.remoteCrewPack, label: L.t("Get the pack"), fallback: "$1.99", prominent: false)
                    }

                    Divider()
                    VStack(alignment: .leading, spacing: 8) {
                        Text(L.t("Supporter pack")).font(Theme.pixelFont(18))
                        bullet(L.t("A supporter badge on your crew"))
                        bullet(L.t("A thank-you in Settings, plus two payslip styles when payslips arrive"))
                        bullet(L.t("Optional. It just helps a tiny studio keep going."))
                    }
                    if store.supporter {
                        Label(L.t("You're a supporter ♥"), systemImage: "heart.fill")
                            .foregroundStyle(Theme.accent)
                    } else {
                        buyButton(Purchases.ID.supporter, label: L.t("Support"), fallback: "$2.99", prominent: false)
                    }

                    Button(L.t("Restore purchases")) { Task { await purchases.restore() } }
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
                    Button(L.t("Close")) { dismiss() }
                }
            }
        }
        .task { if purchases.products.isEmpty { await purchases.loadProducts() } }
    }

    private func bullet(_ text: String) -> some View {
        HStack(alignment: .firstTextBaseline, spacing: 8) {
            Text(verbatim: "•")
            Text(text).font(.callout)
        }
    }

    private func buyButton(_ id: String, label: String, fallback: String, prominent: Bool) -> some View {
        Button {
            Task { await purchases.buy(id) }
        } label: {
            Text(verbatim: "\(label) · \(purchases.price(id, fallback: fallback))")
                .font(.headline)
                .foregroundStyle(prominent ? .white : Theme.ink)
                .frame(maxWidth: .infinity)
                .padding(.vertical, 6)
        }
        .buttonStyle(.borderedProminent)
        .tint(prominent ? Theme.accent : Theme.desk.opacity(0.5))
    }
}
