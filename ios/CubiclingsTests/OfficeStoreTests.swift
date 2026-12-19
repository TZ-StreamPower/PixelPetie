import XCTest
@testable import Cubiclings

@MainActor
final class OfficeStoreTests: XCTestCase {
    private var url: URL!
    private var date = Date(timeIntervalSince1970: 1_765_296_000)

    private var defaults: UserDefaults!

    override func setUp() async throws {
        defaults = UserDefaults(suiteName: UUID().uuidString)
        url = FileManager.default.temporaryDirectory
            .appendingPathComponent(UUID().uuidString)
            .appendingPathComponent("office.txt")
    }

    private func makeStore() -> OfficeStore {
        OfficeStore(saveURL: url, clock: { [unowned self] in self.date }, defaults: defaults)
    }

    func testNewOfficeStartsWithPetieAndAFreeHire() {
        let store = makeStore()
        XCTAssertEqual(store.deskCount, 3)
        XCTAssertEqual(store.coworker(atDesk: 0)?.key, "mochi")
        XCTAssertTrue(store.tutorialPending)
        let candidate = store.candidate
        XCTAssertEqual(candidate.coworker?.key, "office_cat")
        XCTAssertEqual(candidate.price, 0)
        XCTAssertEqual(store.hire(), .hired)
        XCTAssertEqual(store.lastHired?.key, "office_cat")
        XCTAssertEqual(store.coworker(atDesk: 1)?.key, "office_cat")
        XCTAssertFalse(store.tutorialPending)
    }

    func testTutorialWalksThroughTrialShiftAndFreeHire() {
        let store = makeStore()
        XCTAssertEqual(store.tutorial, .welcome)
        store.startTrialShift()
        XCTAssertEqual(store.tutorial, .trial)
        XCTAssertEqual(store.focusPlanned, 60)
        date += 61
        store.tick()
        XCTAssertFalse(store.focusing)
        XCTAssertEqual(store.tutorial, .meetCat)
        XCTAssertNotNil(store.lastSession)
        XCTAssertGreaterThan(store.lastSession ?? 0, 0)
        XCTAssertEqual(store.candidate.coworker?.key, "office_cat")
        XCTAssertEqual(store.hire(), .hired)
        XCTAssertEqual(store.tutorial, .payslipHint)
        store.setTutorial(.done)
        // The step survives a restart.
        XCTAssertEqual(makeStore().tutorial, .done)
    }

    func testFocusPaysAndSurvivesReload() {
        let store = makeStore()
        store.hire()
        store.startFocus(minutes: 10)
        date += 600
        store.tick()
        XCTAssertFalse(store.focusing)  // finished sessions close themselves
        XCTAssertTrue(store.celebrating)  // ran to the end: full-attendance celebration
        XCTAssertEqual(store.wallet, 27.5, accuracy: 0.001)  // 10 min × 2.5 + 10% bonus
        XCTAssertTrue(store.save())

        let reloaded = makeStore()
        XCTAssertEqual(reloaded.wallet, 27.5, accuracy: 0.001)
        XCTAssertEqual(reloaded.coworker(atDesk: 1)?.key, "office_cat")
    }

    func testSpritesRender() {
        for coworker in Coworker.all {
            XCTAssertNotNil(PixelSprite.image(coworker, frame: .idle), coworker.key)
            XCTAssertFalse(coworker.name.isEmpty)
        }
        XCTAssertEqual(Coworker.all.filter(\.isFree).count, 3)
    }

    func testWidgetSnapshotProjectsFocusThenIdlePay() {
        let store = makeStore()
        store.hire()
        store.startFocus(minutes: 10)
        let snap = store.widgetSnapshot()
        XCTAssertEqual(snap.desks, [0, 11])
        XCTAssertNotNil(snap.focusEnd)
        XCTAssertEqual(snap.featured, 11)
        // Ten focused minutes, then twenty idle ones.
        let later = snap.savedAt.addingTimeInterval(30 * 60)
        var utc = Calendar(identifier: .gregorian)
        utc.timeZone = TimeZone(identifier: "UTC")!
        let est = snap.estimate(at: later, calendar: utc)
        let expected = snap.wallet + 10 * snap.focusPerMin + 20 * snap.idlePerMin
        XCTAssertEqual(est.wallet, expected, accuracy: 0.001)
        XCTAssertTrue(snap.isFocusing(at: snap.savedAt.addingTimeInterval(60)))
        XCTAssertFalse(snap.isFocusing(at: later))
        // The Live Activity's pay estimate covers the whole session plus the bonus.
        XCTAssertEqual(store.activityState().estimatedPay, 10 * store.focusRate * 1.1, accuracy: 0.01)
    }

    func testPurchasesMapToEntitlementsAndPersist() {
        XCTAssertEqual(Purchases.bits(for: []), 0)
        XCTAssertEqual(Purchases.bits(for: [Purchases.ID.fullGame]), UInt8(PPO_ENT_FULL_GAME))
        XCTAssertEqual(Purchases.bits(for: Set(Purchases.ID.all)), UInt8(PPO_ENT_FULL_GAME | PPO_ENT_SUPPORTER | PPO_ENT_PACK1 | PPO_ENT_PACK2))
        XCTAssertEqual(Purchases.bits(for: [Purchases.ID.pantryPack]), UInt8(PPO_ENT_PACK1))

        let store = makeStore()
        XCTAssertFalse(store.fullGame)
        XCTAssertEqual(store.hopStatus, .locked)
        store.setEntitlements(Purchases.bits(for: [Purchases.ID.fullGame]))
        XCTAssertTrue(store.fullGame)
        XCTAssertFalse(store.supporter)
        XCTAssertNotEqual(store.hopStatus, .locked)
        // Survives a restart with no network (read back from the save).
        XCTAssertTrue(makeStore().fullGame)
    }

    func testRoastLibraryCoversEveryDayAndIsStable() {
        XCTAssertGreaterThanOrEqual(Roasts.lines.count, 60)
        for when in Roasts.When.allCases {
            XCTAssertFalse(Roasts.lines.filter { $0.when == when }.isEmpty, "no lines for \(when)")
        }
        for line in Roasts.lines {
            let en = L.t(line.text, language: "en"), zh = L.t(line.text, language: "zh-Hant")
            XCTAssertFalse(en.isEmpty)
            XCTAssertNotEqual(zh, en, "no zh-Hant translation for \(en)")
            XCTAssertEqual(en.contains("{name}"), zh.contains("{name}"), en)
        }
        var utc = Calendar(identifier: .gregorian)
        utc.timeZone = TimeZone(identifier: "UTC")!
        // 2025-12-09 was a Tuesday; 22:00 counts as working late.
        let late = Roasts.Day(focusMinutes: 40, sessions: 2, date: Date(timeIntervalSince1970: 1_765_317_600), calendar: utc)
        XCTAssertEqual(Roasts.conditions(for: late), [.lateNight, .any])
        let none = Roasts.Day(focusMinutes: 0, sessions: 0, date: date, calendar: utc)
        XCTAssertTrue(Roasts.conditions(for: none).contains(.zeroFocus))
        let a = Roasts.line(for: late, bestName: "Kitty")
        XCTAssertEqual(a, Roasts.line(for: late, bestName: "Kitty"))
        XCTAssertFalse(a.contains("{name}"))
    }

    func testPayslipAndSounds() {
        let store = makeStore()
        store.hire()
        store.startFocus(minutes: 10)
        date += 600
        store.tick()
        let slip = store.payslipData()
        XCTAssertEqual(slip.focusMinutes, 10)
        XCTAssertEqual(slip.sessions, 1)
        XCTAssertGreaterThan(slip.earned, 0)
        XCTAssertEqual(slip.crew.map(\.key), ["mochi", "office_cat"])
        XCTAssertFalse(slip.roast.isEmpty)

        let wav = Sound.wav(Sound.notes(.hire))
        XCTAssertEqual(String(decoding: wav.prefix(4), as: UTF8.self), "RIFF")
        XCTAssertGreaterThan(wav.count, 44)
    }

    func testEveryKeyMomentHasAHaptic() {
        for effect in Sound.Effect.allCases {
            let pattern = Haptics.pattern(effect)
            XCTAssertFalse(pattern.isEmpty, "\(effect)")
            XCTAssertEqual(pattern.first?.1, 0, "\(effect) should start on the tap")
            XCTAssertEqual(pattern.map { $0.1 }, pattern.map { $0.1 }.sorted(), "\(effect)")
            XCTAssertLessThan(pattern.last!.1, 1, "\(effect) should finish within a second")
        }
        XCTAssertEqual(Haptics.pattern(.coins).map { $0.0 }, [.success])
        XCTAssertEqual(Haptics.pattern(.denied).map { $0.0 }, [.warning])
    }

    func testWorkOrdersPayACappedDailyBonusAndPersist() {
        let store = makeStore()
        XCTAssertFalse(store.addOrder("   "))
        for title in ["Inbox zero", "Expenses", "Slides", "Call the bank"] { XCTAssertTrue(store.addOrder(title)) }
        XCTAssertEqual(store.orders.open.count, 4)
        XCTAssertEqual(store.ordersLeftToday, 3)
        let bonus = store.orderBonus
        XCTAssertGreaterThan(bonus, 0)
        let wallet = store.wallet
        let ids = store.orders.open.map(\.id)
        XCTAssertEqual(store.closeOrder(ids[0]), bonus)
        XCTAssertNil(store.closeOrder(ids[0]))  // closing twice pays once
        XCTAssertEqual(store.wallet, wallet + bonus, accuracy: 0.001)
        store.closeOrder(ids[1])
        store.closeOrder(ids[2])
        XCTAssertEqual(store.ordersLeftToday, 0)
        XCTAssertEqual(store.closeOrder(ids[3]), 0)  // the fourth closes without pay
        XCTAssertEqual(store.payslipData().orders, 3)
        XCTAssertEqual(store.orders.closedToday(now: date).count, 4)

        // A relaunch keeps the board; tomorrow yesterday's closed orders are gone and bonuses are back.
        XCTAssertTrue(store.addOrder("Tomorrow's thing"))
        date += 86_400
        let next = makeStore()
        XCTAssertEqual(next.orders.items.map(\.title), ["Tomorrow's thing"])
        XCTAssertEqual(next.ordersLeftToday, 3)
    }

    func testCoachTipsComeOneAtATimeInOrder() {
        var c = CoachTip.Context(tutorialDone: false, focusing: false, hopReady: false, shiftEnded: false)
        XCTAssertNil(CoachTip.next(c, seen: []))  // the first-run guide comes first
        c.tutorialDone = true
        XCTAssertEqual(CoachTip.next(c, seen: []), .conveyor)
        XCTAssertEqual(CoachTip.next(c, seen: [.conveyor]), .workOrders)
        XCTAssertNil(CoachTip.next(c, seen: [.conveyor, .workOrders]))  // payslip waits for a real shift
        c.focusing = true
        XCTAssertEqual(CoachTip.next(c, seen: [.conveyor, .workOrders]), .lockScreen)
        c.focusing = false
        c.shiftEnded = true
        XCTAssertEqual(CoachTip.next(c, seen: [.conveyor, .workOrders, .lockScreen]), .payslip)
        XCTAssertEqual(CoachTip.next(c, seen: [.conveyor, .workOrders, .lockScreen, .payslip]), .widget)
        c.hopReady = true
        XCTAssertEqual(CoachTip.next(c, seen: [.conveyor]), .hop)  // a ready hop jumps the queue
        XCTAssertNil(CoachTip.next(c, seen: Set(CoachTip.allCases)))
    }

    func testTipsPersistAndResetAndTrialCanBeSkipped() {
        let store = makeStore()
        XCTAssertNil(store.currentTip)
        store.skipTrial()
        XCTAssertEqual(store.tutorial, .meetCat)
        XCTAssertEqual(store.candidate.coworker?.key, "office_cat")  // the free first hire is still there
        XCTAssertEqual(store.hire(), .hired)
        XCTAssertEqual(store.tutorial, .payslipHint)
        store.setTutorial(.done)
        XCTAssertEqual(store.currentTip, .conveyor)
        store.dismissTip(.conveyor)
        XCTAssertEqual(store.currentTip, .workOrders)
        XCTAssertEqual(makeStore().tipsSeen, [.conveyor])
        store.startFocus(minutes: 25)
        XCTAssertEqual(store.currentTip, .lockScreen)
        store.endFocus()
        XCTAssertTrue(store.shiftEndedSinceLaunch)
        store.resetTips()
        XCTAssertEqual(store.currentTip, .conveyor)
        XCTAssertTrue(makeStore().tipsSeen.isEmpty)
    }

    func testEveryCoworkerHasNamesIntroAndWorkClothes() {
        XCTAssertEqual(Coworker.all.count, 24)
        for c in Coworker.all {
            XCTAssertNotNil(Coworker.names[c.key], c.key)
            for table in [Coworker.names, Coworker.intros, Coworker.hireLines, Coworker.boasts] {
                guard let text = table[c.key] else { XCTFail(c.key); continue }
                let en = L.t(text, language: "en")
                XCTAssertFalse(en.isEmpty, c.key)
                XCTAssertNotEqual(L.t(text, language: "zh-Hant"), en, "no zh-Hant translation for \(en)")
            }
            XCTAssertNotNil(PixelSprite.image(c, frame: .idle), c.key)
            XCTAssertFalse(c.hireLine.isEmpty, c.key)
            XCTAssertFalse(c.boast.isEmpty, c.key)
        }
    }

    func testEveryCoworkerHasItsOwnSignatureMove() {
        XCTAssertEqual(SpriteFrame.allCases.count, 32)
        XCTAssertEqual(SpriteFrame.sleepy.rawValue, 31)
        var names = Set<String>()
        for c in Coworker.all {
            let move = c.signature
            XCTAssertGreaterThanOrEqual(move.frames.count, 3, c.key)
            let en = L.t(move.name, language: "en")
            XCTAssertFalse(en.isEmpty, c.key)
            XCTAssertNotEqual(L.t(move.name, language: "zh-Hant"), en, c.key)
            XCTAssertNotEqual(en, "Friendly wave", "\(c.key) has no signature of its own")
            names.insert(en)
            for f in move.frames { XCTAssertNotNil(PixelSprite.image(c, frame: f), "\(c.key) \(f)") }
        }
        XCTAssertEqual(names.count, Coworker.all.count)
    }

    func testSignatureMovePlaysOncePerCycle() {
        guard let frog = Coworker.all.first(where: { $0.key == "frog" }) else { return XCTFail("no frog") }
        let period = DeskView.signatureEvery
        let shown = (0..<period).compactMap { DeskView.signatureFrame(for: frog, beat: $0, focusing: false) }
        XCTAssertEqual(shown, frog.signature.frames)
        let focused = (0..<period * 2).compactMap { DeskView.signatureFrame(for: frog, beat: $0, focusing: true) }
        XCTAssertEqual(focused, frog.signature.frames)
    }

    func testPantryPalsPackUnlocksItsThreeCoworkers() {
        let store = makeStore()
        let pack = Coworker.all.filter { $0.pack == 1 }
        XCTAssertEqual(pack.map(\.key), ["barista", "friday_cat", "onsen_capybara"])
        XCTAssertTrue(pack.allSatisfy { !$0.isFree && $0.pack == 1 })
        store.setEntitlements(Purchases.bits(for: [Purchases.ID.fullGame]))
        XCTAssertFalse(store.pantryPack)
        XCTAssertTrue(pack.allSatisfy { !store.available($0) })
        store.setEntitlements(Purchases.bits(for: [Purchases.ID.pantryPack]))
        XCTAssertTrue(store.pantryPack && !store.fullGame)
        XCTAssertTrue(pack.allSatisfy { store.available($0) })
        for c in pack { XCTAssertFalse(c.signature.frames.isEmpty, c.key) }
    }

    func testRemoteCrewPackUnlocksOnlyItsOwnCoworkers() {
        let store = makeStore()
        let crew = Coworker.all.filter { $0.pack == 2 }
        XCTAssertEqual(crew.map(\.key), ["nomad_husky", "timezone_ghost", "pajama_bear"])
        XCTAssertEqual(Purchases.bits(for: [Purchases.ID.remoteCrewPack]), UInt8(PPO_ENT_PACK2))
        store.setEntitlements(Purchases.bits(for: [Purchases.ID.fullGame, Purchases.ID.pantryPack]))
        XCTAssertFalse(store.remoteCrewPack)
        XCTAssertTrue(crew.allSatisfy { !store.available($0) })
        store.setEntitlements(Purchases.bits(for: [Purchases.ID.remoteCrewPack]))
        XCTAssertTrue(store.remoteCrewPack && !store.pantryPack && !store.fullGame)
        XCTAssertTrue(crew.allSatisfy { store.available($0) })
        XCTAssertTrue(Coworker.all.filter { $0.pack == 1 }.allSatisfy { !store.available($0) })
        for c in crew {
            XCTAssertNotNil(Coworker.hireLines[c.key], c.key)
            XCTAssertNotNil(Coworker.boasts[c.key], c.key)
            XCTAssertNotEqual(L.t(c.signature.name, language: "en"), "Friendly wave", c.key)
        }
    }

    func testEveryCompanyTierHasItsOwnOffice() {
        XCTAssertEqual(OfficeTier.allCases.count, Int(PPO_COMPANIES))
        XCTAssertEqual(OfficeTier(company: 0), .workshop)
        XCTAssertEqual(OfficeTier(company: 4), .penthouse)
        XCTAssertEqual(OfficeTier(company: -1), .workshop)
        XCTAssertEqual(OfficeTier(company: 9), .penthouse)
        for tier in 0..<Int(PPO_COMPANIES) {
            let store = OfficeStore.demo(company: tier)
            XCTAssertEqual(store.company.index, tier)
            XCTAssertEqual(OfficeBackdrop(company: store.company.index).tier.rawValue, tier)
            XCTAssertEqual(store.widgetSnapshot().company, tier)
        }
    }

    func testJobHopStartsMovingDayWithTheOldTeam() throws {
        // A full-game workshop with enough coins and an R (cat) at a desk: ready to hop.
        let none = Int(PPO_NONE)
        let desks = [0, 3, 11] + [Int](repeating: none, count: Int(PPO_MAX_DESKS) - 3)
        let now = Int(date.timeIntervalSince1970)
        try FileManager.default.createDirectory(at: url.deletingLastPathComponent(), withIntermediateDirectories: true)
        try """
        company=0
        entitlements=1
        tutorialHireUsed=1
        wallet=700000
        lastSettle=\(now)
        desks=\(desks.map(String.init).joined(separator: ","))

        """.write(to: url, atomically: true, encoding: .utf8)
        let store = makeStore()
        XCTAssertEqual(store.hopStatus, .ready)
        XCTAssertNil(store.moving)
        XCTAssertTrue(store.hop())
        let move = try XCTUnwrap(store.moving)
        XCTAssertEqual(move.from, 0)
        XCTAssertEqual(move.to, 1)
        XCTAssertEqual(move.to, store.company.index)
        XCTAssertEqual(move.crew.map(\.key), ["mochi", "cat", "office_cat"])
        XCTAssertNil(move.frozenAt)
        // Only Petie comes along to the new office.
        XCTAssertEqual(store.coworker(atDesk: 0)?.key, "mochi")
        XCTAssertNil(store.coworker(atDesk: 1))
    }

    func testFailedHopShowsNoMovingDay() {
        let store = makeStore()  // free version, first company
        XCTAssertFalse(store.hop())
        XCTAssertNil(store.moving)
    }
}
