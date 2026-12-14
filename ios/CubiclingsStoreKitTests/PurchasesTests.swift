import StoreKitTest
import XCTest
@testable import Cubiclings

/// PRD 4.9 acceptance against Xcode's local StoreKit environment (Cubiclings.storekit):
/// buy, survive a restart, restore on "another device", refund takes it back.
///
/// Run these from Xcode (scheme "CubiclingsStoreKit", ⌘U). They are not in CI: on the iOS 26.5
/// simulator, `xcodebuild test` doesn't hand the .storekit file to storekitd, so products come back
/// empty (Apple FB22237318, developer.apple.com/forums/thread/826971). CI covers the entitlement
/// logic with a fake transaction source in EntitlementTests instead.
@MainActor
final class PurchasesTests: XCTestCase {
    private var session: SKTestSession!
    private var url: URL!
    private var defaults: UserDefaults!

    override func setUp() async throws {
        session = try SKTestSession(configurationFileNamed: "Cubiclings")
        session.resetToDefaultState()
        session.disableDialogs = true
        session.clearTransactions()
        url = FileManager.default.temporaryDirectory
            .appendingPathComponent(UUID().uuidString).appendingPathComponent("office.txt")
        defaults = UserDefaults(suiteName: UUID().uuidString)
    }

    override func tearDown() async throws {
        session.clearTransactions()
    }

    private func makeStore() -> OfficeStore { OfficeStore(saveURL: url, defaults: defaults) }

    private func makePurchases(_ store: OfficeStore) async -> Purchases {
        let purchases = Purchases()
        purchases.syncWithAppStore = {}
        purchases.use(store)
        await purchases.loadProducts()
        return purchases
    }

    func testProductsLoadWithPrices() async {
        let purchases = await makePurchases(makeStore())
        XCTAssertEqual(Set(purchases.products.keys), Set(Purchases.ID.all))
        XCTAssertEqual(purchases.products[Purchases.ID.fullGame]?.price, 4.99)
        XCTAssertEqual(purchases.products[Purchases.ID.supporter]?.price, 2.99)
    }

    func testBuyingUnlocksAndSurvivesRestart() async {
        let store = makeStore()
        let purchases = await makePurchases(store)
        XCTAssertFalse(store.fullGame)
        await purchases.buy(Purchases.ID.fullGame)
        XCTAssertTrue(store.fullGame)
        XCTAssertFalse(store.supporter)
        XCTAssertEqual(store.hopStatus == .locked, false)
        // Restart with no StoreKit at all (offline): the save still says full game.
        XCTAssertTrue(makeStore().fullGame)
    }

    func testRestoreFindsPurchaseFromAnotherDevice() async throws {
        // Bought elsewhere: the transaction exists, this phone's save knows nothing.
        try await session.buyProduct(identifier: Purchases.ID.supporter)
        let store = makeStore()
        XCTAssertFalse(store.supporter)
        let purchases = await makePurchases(store)
        await purchases.restore()
        XCTAssertTrue(store.supporter)
        XCTAssertFalse(store.fullGame)
    }

    func testRefundTakesTheUnlockBack() async throws {
        let store = makeStore()
        let purchases = await makePurchases(store)
        await purchases.buy(Purchases.ID.fullGame)
        XCTAssertTrue(store.fullGame)
        let transaction = try XCTUnwrap(session.allTransactions().first { $0.productIdentifier == Purchases.ID.fullGame })
        try session.refundTransaction(identifier: transaction.identifier)
        await purchases.refreshEntitlements()
        XCTAssertFalse(store.fullGame)
    }

    func testNoPurchasesMeansFreeTier() async {
        let store = makeStore()
        let purchases = await makePurchases(store)
        await purchases.restore()
        XCTAssertFalse(store.fullGame)
        XCTAssertEqual(store.hopStatus, .locked)
        XCTAssertEqual(purchases.message, L.t("No purchases found for this Apple ID.", "這個 Apple ID 沒有購買紀錄。"))
    }
}
