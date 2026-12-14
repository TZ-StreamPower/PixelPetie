import XCTest
@testable import Cubiclings

/// Purchase → entitlement logic with a fake list of owned products, so it runs in CI.
/// The real StoreKit flow is in CubiclingsStoreKitTests (run from Xcode).
@MainActor
final class EntitlementTests: XCTestCase {
    private var url: URL!
    private var defaults: UserDefaults!
    private var owned: Set<String> = []
    private var synced = 0

    override func setUp() async throws {
        url = FileManager.default.temporaryDirectory
            .appendingPathComponent(UUID().uuidString).appendingPathComponent("office.txt")
        defaults = UserDefaults(suiteName: UUID().uuidString)
        owned = []
        synced = 0
    }

    private func makeStore() -> OfficeStore { OfficeStore(saveURL: url, defaults: defaults) }

    private func makePurchases(_ store: OfficeStore) -> Purchases {
        let purchases = Purchases()
        purchases.use(store)
        purchases.ownedProducts = { [unowned self] in self.owned }
        purchases.syncWithAppStore = { [unowned self] in self.synced += 1 }
        return purchases
    }

    func testOwnedFullGameUnlocksAndSurvivesOfflineRestart() async {
        let store = makeStore()
        let purchases = makePurchases(store)
        owned = [Purchases.ID.fullGame]
        await purchases.refreshEntitlements()
        XCTAssertTrue(store.fullGame)
        XCTAssertFalse(store.supporter)
        XCTAssertNotEqual(store.hopStatus, .locked)
        // No StoreKit at all on the next launch: the save still says full game.
        XCTAssertTrue(makeStore().fullGame)
    }

    func testRestoreSyncsThenUnlocksPurchaseFromAnotherDevice() async {
        let store = makeStore()
        let purchases = makePurchases(store)
        owned = [Purchases.ID.supporter]
        await purchases.restore()
        XCTAssertEqual(synced, 1)
        XCTAssertTrue(store.supporter)
        XCTAssertFalse(store.fullGame)
        XCTAssertEqual(purchases.message, L.t("Purchases restored.", "已恢復購買。"))
    }

    func testRefundTakesTheUnlockBack() async {
        let store = makeStore()
        let purchases = makePurchases(store)
        owned = Set(Purchases.ID.all)
        await purchases.refreshEntitlements()
        XCTAssertTrue(store.fullGame && store.supporter)
        owned = [Purchases.ID.supporter]  // full game refunded
        await purchases.refreshEntitlements()
        XCTAssertFalse(store.fullGame)
        XCTAssertTrue(store.supporter)
        XCTAssertEqual(store.hopStatus, .locked)
    }

    func testNothingOwnedStaysFree() async {
        let store = makeStore()
        let purchases = makePurchases(store)
        await purchases.restore()
        XCTAssertFalse(store.fullGame)
        XCTAssertEqual(purchases.message, L.t("No purchases found for this Apple ID.", "這個 Apple ID 沒有購買紀錄。"))
    }

    func testBuyWithoutStoreShowsMessage() async {
        let purchases = makePurchases(makeStore())
        await purchases.buy(Purchases.ID.fullGame)  // products never loaded
        XCTAssertEqual(purchases.message, L.t("The App Store isn't reachable right now.", "暫時連不上 App Store。"))
    }
}
