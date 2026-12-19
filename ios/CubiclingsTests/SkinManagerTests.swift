import XCTest
@testable import Cubiclings

@MainActor
final class SkinManagerTests: XCTestCase {
    private var defaults: UserDefaults!
    private var now = Date(timeIntervalSince1970: 1_000_000)

    override func setUp() {
        super.setUp()
        defaults = UserDefaults(suiteName: "SkinManagerTests")
        defaults.removePersistentDomain(forName: "SkinManagerTests")
    }

    private func makeManager() -> SkinManager {
        SkinManager(defaults: defaults, clock: { [unowned self] in self.now })
    }

    func testFreeSkinIsTheDefaultAndPaidSkinsNeedBuying() {
        let skins = makeManager()
        XCTAssertEqual(skins.current, .arcade)
        XCTAssertTrue(skins.owns(.arcade))
        XCTAssertFalse(skins.owns(.neon))
        skins.select(.neon)
        XCTAssertEqual(skins.current, .arcade)
    }

    func testTrialWearsTheSkinUntilItRunsOut() {
        let skins = makeManager()
        skins.startTrial(.intranet)
        XCTAssertEqual(skins.current, .intranet)
        XCTAssertEqual(skins.trialSecondsLeft(at: now), Int(SkinManager.trialLength))
        now += SkinManager.trialLength + 1
        XCTAssertEqual(skins.current, .arcade)
        XCTAssertNil(skins.trialSecondsLeft(at: now))
    }

    func testBuyingTheTriedSkinKeepsItOnAndRemembersIt() {
        let skins = makeManager()
        skins.startTrial(.neon)
        skins.setOwned(productIDs: [Skin.neon.productID!, "com.pixelpetie.cubiclings.full"])
        XCTAssertNil(skins.trial)
        XCTAssertEqual(skins.current, .neon)
        let again = makeManager()
        XCTAssertTrue(again.owns(.neon))
        XCTAssertEqual(again.current, .neon)
    }

    func testEverySkinProductIsSoldAndMapsBack() {
        for skin in Skin.allCases {
            guard let id = skin.productID else { continue }
            XCTAssertTrue(Purchases.ID.all.contains(id))
            XCTAssertEqual(Skin.forProduct(id), skin)
        }
    }

    func testLaunchArgumentPicksASkin() {
        XCTAssertEqual(SkinManager.launchSkin(["app", "-skin", "neon"]), .neon)
        XCTAssertNil(SkinManager.launchSkin(["app", "-skin", "nope"]))
    }
}
