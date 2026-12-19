import StoreKit
import SwiftUI

/// StoreKit 2 purchases (PRD 4.9). Verified on device, no server. The resulting entitlement bits
/// are written into the office save, so purchases keep working offline.
@MainActor
final class Purchases: ObservableObject {
    enum ID {
        static let fullGame = "com.pixelpetie.cubiclings.full"
        static let supporter = "com.pixelpetie.cubiclings.supporter"
        /// Coworker pack 1, "Pantry Pals" (v1.1).
        static let pantryPack = "com.pixelpetie.cubiclings.pack1"
        /// Coworker pack 2, "Remote Crew" (v1.1).
        static let remoteCrewPack = "com.pixelpetie.cubiclings.pack2"
        /// Home-screen skins, one product each (`Skin.productID`).
        static let skins = Skin.allCases.compactMap(\.productID)
        static let all = [fullGame, supporter, pantryPack, remoteCrewPack] + skins
    }

    @Published private(set) var products: [String: Product] = [:]
    @Published private(set) var busy = false
    @Published var message: String?
    @Published var showingUnlock = false

    private weak var store: OfficeStore?
    private weak var skins: SkinManager?
    /// Asks Apple for this Apple ID's purchases (may show a sign-in sheet). Tests replace it,
    /// because the local StoreKit test session has nobody to sign in.
    var syncWithAppStore: () async throws -> Void = { try await AppStore.sync() }
    private var updates: Task<Void, Never>?

    /// Pure mapping from owned product ids to the core's entitlement bits.
    nonisolated static func bits(for owned: Set<String>) -> UInt8 {
        var bits: UInt8 = 0
        if owned.contains(ID.fullGame) { bits |= UInt8(PPO_ENT_FULL_GAME) }
        if owned.contains(ID.supporter) { bits |= UInt8(PPO_ENT_SUPPORTER) }
        if owned.contains(ID.pantryPack) { bits |= UInt8(PPO_ENT_PACK1) }
        if owned.contains(ID.remoteCrewPack) { bits |= UInt8(PPO_ENT_PACK2) }
        return bits
    }

    /// Points purchases at an office without listening for updates (tests call this directly).
    func use(_ store: OfficeStore, skins: SkinManager? = nil) {
        self.store = store
        self.skins = skins
    }

    func attach(_ store: OfficeStore, skins: SkinManager? = nil) {
        use(store, skins: skins)
        updates?.cancel()
        updates = Task { [weak self] in
            for await result in Transaction.updates {
                if case .verified(let transaction) = result { await transaction.finish() }
                await self?.refreshEntitlements()
            }
        }
        Task {
            await loadProducts()
            await refreshEntitlements()
        }
    }

    func loadProducts() async {
        guard let list = try? await Product.products(for: ID.all) else { return }
        products = Dictionary(uniqueKeysWithValues: list.map { ($0.id, $0) })
    }

    /// Product ids this Apple ID currently owns: verified and not refunded. Tests replace it.
    var ownedProducts: () async -> Set<String> = {
        var owned = Set<String>()
        for await result in Transaction.currentEntitlements {
            if case .verified(let t) = result, t.revocationDate == nil { owned.insert(t.productID) }
        }
        return owned
    }

    /// Reads what the Apple ID owns (works offline from StoreKit's cache) into the save.
    @discardableResult
    func refreshEntitlements() async -> Set<String> {
        let owned = await ownedProducts()
        store?.setEntitlements(Self.bits(for: owned))
        skins?.setOwned(productIDs: owned)
        return owned
    }

    func buy(_ id: String) async {
        guard let product = products[id] else {
            message = L.t("The App Store isn't reachable right now.")
            return
        }
        busy = true
        defer { busy = false }
        do {
            switch try await product.purchase() {
            case .success(.verified(let transaction)):
                await transaction.finish()
                await refreshEntitlements()
                message = L.t("Thank you! Unlocked.")
            case .success(.unverified):
                message = L.t("Apple couldn't verify that purchase.")
            case .pending:
                message = L.t("Waiting for approval.")
            case .userCancelled:
                break
            @unknown default:
                break
            }
        } catch {
            message = L.t("Purchase failed. Please try again.")
        }
    }

    func restore() async {
        busy = true
        defer { busy = false }
        try? await syncWithAppStore()
        let owned = await refreshEntitlements()
        message = !owned.intersection(ID.all).isEmpty
            ? L.t("Purchases restored.")
            : L.t("No purchases found for this Apple ID.")
    }

    func price(_ id: String, fallback: String) -> String { products[id]?.displayPrice ?? fallback }
}
