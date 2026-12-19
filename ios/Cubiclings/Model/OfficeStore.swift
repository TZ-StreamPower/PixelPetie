import Foundation
import SwiftUI

/// Swift-side view of a conveyor candidate (keeps the C types out of the UI and tests).
struct CandidateInfo: Equatable {
    var slot: UInt32
    var coworker: Coworker?
    var locked: Bool
    var rehire: Bool
    var atDesk: Bool
    var price: Double
    var secondsLeft: Int
}

enum HireOutcome: Equatable {
    case hired, leveledUp, rehired, gone, locked, noDesk, tooPoor, maxLevel

    init(_ raw: Int32) {
        switch Int(raw) {
        case PPO_HIRED: self = .hired
        case PPO_LEVELED_UP: self = .leveledUp
        case PPO_REHIRED: self = .rehired
        case PPO_GONE: self = .gone
        case PPO_LOCKED: self = .locked
        case PPO_NO_DESK: self = .noDesk
        case PPO_TOO_POOR: self = .tooPoor
        default: self = .maxLevel
        }
    }

    var succeeded: Bool { self == .hired || self == .leveledUp || self == .rehired }
}

enum HopStatus: Equatable {
    case ready, lastCompany, locked, tooPoor, missingCoworkers

    init(_ raw: Int32) {
        switch Int(raw) {
        case PPO_HOPPED: self = .ready
        case PPO_LAST_COMPANY: self = .lastCompany
        case PPO_HOP_LOCKED: self = .locked
        case PPO_HOP_TOO_POOR: self = .tooPoor
        default: self = .missingCoworkers
        }
    }
}

struct Company {
    let index: Int
    let desks: Int
    let multiplier: Int
    let hopCost: Double
    let requiredRarity: Rarity
    let requiredCount: Int
    let nameEn: String
    let nameZhHant: String

    var name: String { L.pick(nameEn, nameZhHant) }

    static func at(_ index: Int) -> Company {
        let c = ppo_company_info_at(UInt8(index))
        return Company(index: index, desks: Int(c.desks), multiplier: Int(c.multiplier), hopCost: c.hop_cost,
                       requiredRarity: Rarity(rawValue: Int(c.req_rarity)) ?? .n, requiredCount: Int(c.req_count),
                       nameEn: String(cString: c.name_en), nameZhHant: String(cString: c.name_zh_hant))
    }
}

/// A job hop to show as the moving-day animation (PRD 4.4): who packed up, and the companies
/// (indices into `Company.at`) they moved between.
struct MovingDay: Identifiable {
    let id = UUID()
    let from: Int
    let to: Int
    let crew: [Coworker]
    /// Holds the animation at this many seconds instead of playing it (`-moving T`, for screenshots).
    var frozenAt: Double?
}

/// First-run guide (PRD 4.12): welcome, 1-minute trial shift, free first hire, payslip hint.
enum TutorialStep: Int, Comparable {
    case welcome = 0, trial, meetCat, payslipHint, done

    static func < (a: TutorialStep, b: TutorialStep) -> Bool { a.rawValue < b.rawValue }
}

/// Owns the shared C++ office, keeps it settled against the wall clock and saves it.
@MainActor
final class OfficeStore: ObservableObject {
    /// Bumped on every change so SwiftUI re-reads the computed properties below.
    @Published private(set) var revision = 0
    @Published var lastHire: HireOutcome?
    /// Who joined last, for their first-day line.
    @Published private(set) var lastHired: Coworker?
    /// Counts hires and rehires since launch, so the hire reveal plays once per hire (even the same coworker twice).
    @Published private(set) var lastHireStamp = 0
    /// Coins from the session that just ended (clocked out or ran out), until the next clock-in.
    @Published var lastSession: Double?
    @Published private(set) var tutorial: TutorialStep = .welcome
    /// Coach tips already dismissed (see CoachTip).
    @Published private(set) var tipsSeen: Set<CoachTip> = []
    /// A shift after the first-run guide has ended since launch.
    @Published private(set) var shiftEndedSinceLaunch = false
    @Published var showingPayslip = false
    /// True for a few seconds after a shift runs to the end (full-attendance bonus).
    @Published private(set) var celebrating = false
    /// The work-order board (to-dos). Closing one pays a bonus for the first few each day.
    @Published private(set) var orders: WorkOrderList
    /// Coins the last closed order paid, shown briefly on the board.
    @Published var lastOrderBonus: Double?
    /// The job hop that just happened, while its moving-day animation plays.
    @Published var moving: MovingDay?
    /// Live Activity, notifications and widgets; nil in tests and the demo office.
    weak var hooks: OfficeStoreHooks?

    private let office: OpaquePointer
    private let saveURL: URL
    private var timer: Timer?
    private var dirtyTicks = 0
    private let clock: () -> Date
    private let defaults: UserDefaults
    private static let tutorialKey = "tutorialStep"
    static let tipsKey = "coachTipsSeen"

    /// In the app group when the build has one (so widgets can share it), else Application Support.
    /// A save from before the app group existed is moved across once.
    nonisolated static var defaultSaveURL: URL {
        let legacy = FileManager.default.urls(for: .applicationSupportDirectory, in: .userDomainMask)[0]
            .appendingPathComponent("Cubiclings/office.txt")
        guard let group = AppGroup.container else { return legacy }
        let url = group.appendingPathComponent("office.txt")
        if !FileManager.default.fileExists(atPath: url.path), FileManager.default.fileExists(atPath: legacy.path) {
            try? FileManager.default.moveItem(at: legacy, to: url)
        }
        return url
    }

    init(saveURL: URL = OfficeStore.defaultSaveURL, clock: @escaping () -> Date = Date.init,
         defaults: UserDefaults = .standard) {
        self.office = ppo_create()!
        self.saveURL = saveURL
        self.clock = clock
        self.defaults = defaults
        self.orders = WorkOrderList(url: saveURL.deletingLastPathComponent().appendingPathComponent("orders.json"))
        ppo_set_utc_offset(office, Int32(TimeZone.current.secondsFromGMT()))
        if !load() {
            ppo_start(office, now, UInt32.random(in: 1...UInt32.max))
            save()
        }
        ppo_set_utc_offset(office, Int32(TimeZone.current.secondsFromGMT()))
        ppo_settle(office, now)
        var step = TutorialStep(rawValue: defaults.integer(forKey: Self.tutorialKey)) ?? .welcome
        if ppo_tutorial_pending(office) == 0 && step < .payslipHint { step = .done }  // older saves
        tutorial = step
        tipsSeen = Set((defaults.stringArray(forKey: Self.tipsKey) ?? []).compactMap(CoachTip.init(rawValue:)))
        syncTutorial()
        orders.prune(now: clock())
    }

    /// A filled-in office for screenshots and previews (launch argument `-demo`, plus `-focus`;
    /// `-company N` picks the company tier, 0…4, default 1).
    static func demo(focusing: Bool = false, rich: Bool = false, company: Int = 1) -> OfficeStore {
        let url = FileManager.default.temporaryDirectory.appendingPathComponent("cubiclings-demo/office.txt")
        try? FileManager.default.removeItem(at: url)
        let store = OfficeStore(saveURL: url, defaults: UserDefaults(suiteName: "cubiclings-demo")!)
        let now = store.now
        var levels = [Int](repeating: 0, count: Int(PPO_COWORKERS))
        for (i, lv) in [(0, 2), (11, 3), (12, 1), (3, 2), (4, 1)] { levels[i] = lv }
        let desks = [0, 11, 12, 3, 4] + [Int](repeating: Int(PPO_NONE), count: Int(PPO_MAX_DESKS) - 5)
        let text = """
        company=\(min(max(company, 0), 4))
        entitlements=1
        tutorialHireUsed=1
        wallet=\(rich ? 4_321_000 : 1_846_500)
        lifetime=5230000
        today=312000
        day=\(now / 86400)
        todayFocusMin=95
        todaySessions=3
        hops=\(min(max(company, 0), 4))
        lastSettle=\(now)
        desks=\(desks.map(String.init).joined(separator: ","))
        level=\(levels.map(String.init).joined(separator: ","))

        """
        _ = text.withCString { ppo_load(store.office, $0) }
        store.orders = WorkOrderList(url: url.deletingLastPathComponent().appendingPathComponent("orders.json"))
        for title in [L.t("Reply to the client"), L.t("Expense report"), L.t("Update the slides")] {
            store.orders.add(title, now: store.clock())
        }
        ppo_set_utc_offset(store.office, 0)
        if focusing {
            _ = ppo_start_focus(store.office, now - 7 * 60 - 12, 25)
        }
        store.setTutorial(.done)
        for tip in CoachTip.allCases { store.dismissTip(tip) }  // screenshots show the office, not tips
        store.changed()
        return store
    }

    deinit {
        ppo_destroy(office)
    }

    var now: UInt32 { UInt32(max(0, clock().timeIntervalSince1970)) }

    // MARK: - Lifecycle

    func startTicking() {
        guard timer == nil else { return }
        timer = Timer.scheduledTimer(withTimeInterval: 1, repeats: true) { [weak self] _ in
            Task { @MainActor in self?.tick() }
        }
    }

    func stopTicking() {
        timer?.invalidate()
        timer = nil
        save()
        hooks?.officeChanged(self)
    }

    func tick() {
        let wasFocusing = ppo_focusing(office) != 0
        let coinsBefore = ppo_session_coins(office)
        ppo_settle(office, now)
        if wasFocusing && ppo_focusing(office) == 0 {
            if tutorial == .done { shiftEndedSinceLaunch = true }
            lastSession = max(coinsBefore, ppo_session_coins(office))
            save()
            hooks?.focusChanged(self)
            celebrate()
        }
        syncTutorial()
        dirtyTicks += 1
        if dirtyTicks >= 10 {
            save()
            dirtyTicks = 0
        }
        changed()
    }

    private func changed() { revision &+= 1 }

    private func celebrate() {
        celebrating = true
        Sound.play(.coins)
        Task { @MainActor [weak self] in
            try? await Task.sleep(for: .seconds(4))
            self?.celebrating = false
        }
    }

    // MARK: - Tutorial

    func setTutorial(_ step: TutorialStep) {
        tutorial = step
        defaults.set(step.rawValue, forKey: Self.tutorialKey)
    }

    /// Moves the guide on when the office has moved past the current step.
    private func syncTutorial() {
        if tutorial == .trial && ppo_focusing(office) == 0 { setTutorial(.meetCat) }
        if tutorial < .payslipHint && tutorial != .welcome && ppo_tutorial_pending(office) == 0 {
            setTutorial(.payslipHint)
        }
    }

    /// For people who've played before: straight to the free first hire, no trial shift.
    func skipTrial() {
        guard tutorial == .welcome else { return }
        setTutorial(.meetCat)
        changed()
    }

    // MARK: - Coach tips

    var currentTip: CoachTip? {
        _ = revision
        let context = CoachTip.Context(tutorialDone: tutorial == .done, focusing: ppo_focusing(office) != 0,
                                       hopReady: HopStatus(ppo_can_hop(office)) == .ready,
                                       shiftEnded: shiftEndedSinceLaunch)
        return CoachTip.next(context, seen: tipsSeen)
    }

    func dismissTip(_ tip: CoachTip) {
        tipsSeen.insert(tip)
        defaults.set(tipsSeen.map(\.rawValue).sorted(), forKey: Self.tipsKey)
    }

    /// Settings → Show tips again.
    func resetTips() {
        tipsSeen = []
        defaults.removeObject(forKey: Self.tipsKey)
    }

    /// The trial shift: one minute, first launch only.
    func startTrialShift() {
        guard tutorial == .welcome else { return }
        lastSession = nil
        if ppo_start_focus(office, now, 1) != 0 { save() }
        setTutorial(.trial)
        changed()
        hooks?.focusChanged(self)
    }

    // MARK: - Persistence

    @discardableResult
    func save() -> Bool {
        var buffer = [CChar](repeating: 0, count: ppo_save_size())
        let written = ppo_save(office, &buffer, buffer.count)
        guard written > 0 else { return false }
        let text = String(cString: buffer)
        do {
            try FileManager.default.createDirectory(at: saveURL.deletingLastPathComponent(),
                                                    withIntermediateDirectories: true)
            try text.write(to: saveURL, atomically: true, encoding: .utf8)
            return true
        } catch {
            return false
        }
    }

    private func load() -> Bool {
        guard let text = try? String(contentsOf: saveURL, encoding: .utf8) else { return false }
        return text.withCString { ppo_load(office, $0) } == 1
    }

    // MARK: - Money

    var wallet: Double { _ = revision; return ppo_wallet(office) }
    var today: Double { _ = revision; return ppo_today(office) }
    var lifetime: Double { _ = revision; return ppo_lifetime(office) }
    var focusRate: Double { _ = revision; return ppo_focus_rate(office) }
    var idleRate: Double { _ = revision; return ppo_idle_rate(office) }

    // MARK: - Office

    var company: Company { _ = revision; return Company.at(Int(ppo_company(office))) }
    var deskCount: Int { _ = revision; return Int(ppo_desk_count(office)) }

    func coworker(atDesk desk: Int) -> Coworker? {
        _ = revision
        return Coworker(index: ppo_desk(office, Int32(desk)))
    }

    func level(of coworker: Coworker) -> Int { _ = revision; return Int(ppo_level(office, coworker.index)) }

    func rate(of coworker: Coworker, focus: Bool) -> Double {
        ppo_coworker_rate(office, coworker.index, focus ? 1 : 0)
    }

    var tutorialPending: Bool { _ = revision; return ppo_tutorial_pending(office) != 0 }

    var fullGame: Bool { _ = revision; return ppo_entitlements(office) & UInt8(PPO_ENT_FULL_GAME) != 0 }
    var supporter: Bool { _ = revision; return ppo_entitlements(office) & UInt8(PPO_ENT_SUPPORTER) != 0 }
    var pantryPack: Bool { _ = revision; return ppo_entitlements(office) & UInt8(PPO_ENT_PACK1) != 0 }
    var remoteCrewPack: Bool { _ = revision; return ppo_entitlements(office) & UInt8(PPO_ENT_PACK2) != 0 }
    /// Whether this coworker can be hired with what you own.
    func available(_ coworker: Coworker) -> Bool { _ = revision; return ppo_available(office, coworker.index) != 0 }

    /// Set from verified StoreKit transactions only (see Purchases).
    func setEntitlements(_ bits: UInt8) {
        guard bits != ppo_entitlements(office) else { return }
        ppo_set_entitlements(office, bits)
        save()
        changed()
        hooks?.officeChanged(self)
    }

    // MARK: - Conveyor

    var candidate: CandidateInfo {
        _ = revision
        let c = ppo_get_candidate(office, now)
        return CandidateInfo(slot: c.slot, coworker: Coworker(index: c.coworker), locked: c.locked != 0,
                             rehire: c.rehire != 0, atDesk: c.at_desk != 0, price: c.price,
                             secondsLeft: Int(c.seconds_left))
    }

    @discardableResult
    func hire() -> HireOutcome {
        let who = candidate.coworker  // read before hiring: the slot empties afterwards
        let outcome = HireOutcome(ppo_hire(office, now))
        lastHire = outcome
        if outcome == .hired || outcome == .rehired {
            lastHired = who
            lastHireStamp += 1
        }
        if outcome.succeeded {
            save()
            hooks?.officeChanged(self)
        }
        syncTutorial()
        changed()
        return outcome
    }

    func sendHome(desk: Int) {
        if ppo_dismiss(office, UInt8(desk)) != 0 {
            save()
            hooks?.officeChanged(self)
        }
        changed()
    }

    var hopStatus: HopStatus { _ = revision; return HopStatus(ppo_can_hop(office)) }

    @discardableResult
    func hop() -> Bool {
        let from = company.index
        let crew = (0..<deskCount).compactMap { coworker(atDesk: $0) }  // the hop empties the desks
        let ok = HopStatus(ppo_hop(office)) == .ready
        if ok {
            moving = MovingDay(from: from, to: Int(ppo_company(office)), crew: crew)
            save()
            hooks?.officeChanged(self)
        }
        changed()
        return ok
    }

    /// Shows the moving-day animation from this office to the next one, held at `t` seconds,
    /// without hopping (screenshots: `-demo -moving T`).
    func previewMove(at t: Double) {
        let from = company.index
        let crew = (0..<deskCount).compactMap { coworker(atDesk: $0) }
        moving = MovingDay(from: from, to: min(from + 1, Int(PPO_COMPANIES) - 1), crew: crew, frozenAt: t)
    }

    // MARK: - Focus

    var focusing: Bool { _ = revision; return ppo_focusing(office) != 0 }
    var paused: Bool { _ = revision; return ppo_paused(office) != 0 }
    var focusRemaining: Int { _ = revision; return Int(ppo_focus_remaining(office, now)) }
    var focusPlanned: Int { _ = revision; return Int(ppo_focus_planned(office)) }
    var sessionCoins: Double { _ = revision; return ppo_session_coins(office) }
    /// Focus sessions finished today (the neon skin's combo counter).
    var sessionsToday: Int { _ = revision; return Int(ppo_get_payslip(office).sessions) }

    func startFocus(minutes: Int) {
        lastSession = nil
        if ppo_start_focus(office, now, UInt8(clamping: minutes)) != 0 { save() }
        changed()
        hooks?.focusChanged(self)
    }

    func togglePause() {
        if paused { ppo_resume_focus(office, now) } else { ppo_pause_focus(office, now) }
        save()
        changed()
        hooks?.focusChanged(self)
    }

    @discardableResult
    func endFocus() -> Double {
        let earned = ppo_end_focus(office, now)
        lastSession = earned
        if tutorial == .done { shiftEndedSinceLaunch = true }
        save()
        syncTutorial()
        changed()
        hooks?.focusChanged(self)
        return earned
    }

    // MARK: - Work orders

    /// Coins the next paid order earns (scales with the team and company).
    var orderBonus: Double { _ = revision; return ppo_order_bonus(office) }
    var ordersLeftToday: Int { _ = revision; return Int(ppo_orders_left_today(office, now)) }
    var ordersPerDay: Int { Int(ppo_orders_per_day(office)) }

    @discardableResult
    func addOrder(_ title: String) -> Bool {
        guard orders.add(title, now: clock()) != nil else { return false }
        orders.save()
        return true
    }

    /// Ticks an order off. Returns the bonus it paid (0 once today's paid orders are used up), or nil
    /// if the order was already closed.
    @discardableResult
    func closeOrder(_ id: UUID) -> Double? {
        guard orders.open.contains(where: { $0.id == id }) else { return nil }
        let bonus = ppo_complete_order(office, now)
        _ = orders.close(id, now: clock(), bonus: bonus)
        orders.save()
        lastOrderBonus = bonus
        if bonus > 0 {
            Sound.play(.coins)
            save()
            hooks?.officeChanged(self)
        } else {
            Haptics.play(.orderClosed)
        }
        changed()
        return bonus
    }

    func removeOrder(_ id: UUID) {
        orders.remove(id)
        orders.save()
    }

    // MARK: - Payslip

    func payslipData() -> PayslipData {
        _ = revision
        let p = ppo_get_payslip(office)
        let crew = (0..<deskCount).compactMap { coworker(atDesk: $0) }
        let best = Coworker(index: p.best_month) ?? Coworker(index: p.best_today) ?? crew.first ?? Coworker(index: 0)!
        let date = clock()
        let roast = Roasts.line(for: .init(focusMinutes: Int(p.focus_min), sessions: Int(p.sessions), date: date),
                                best: best)
        return PayslipData(date: date, focusMinutes: Int(p.focus_min), sessions: Int(p.sessions),
                           orders: Int(p.orders), earned: p.earned,
                           lifetime: p.lifetime, best: best, companyName: company.name, crew: crew, roast: roast)
    }

    // MARK: - Widgets and Live Activity

    var deskCoworkers: [Int] {
        (0..<deskCount).compactMap { coworker(atDesk: $0) }.map { Int($0.index) }
    }

    func widgetSnapshot() -> WidgetSnapshot {
        let date = Date(timeIntervalSince1970: TimeInterval(now))
        let running = focusing && !paused
        let c = company
        return WidgetSnapshot(
            savedAt: date, wallet: wallet, today: today, idlePerMin: idleRate, focusPerMin: focusRate,
            companyEn: c.nameEn, companyZh: c.nameZhHant, desks: deskCoworkers,
            focusStart: running ? date : nil,
            focusEnd: running ? date.addingTimeInterval(TimeInterval(focusRemaining)) : nil,
            pausedRemaining: focusing && paused ? focusRemaining : nil,
            company: c.index)
    }

    func activityAttributes() -> FocusActivityAttributes {
        let c = company
        return FocusActivityAttributes(coworker: WidgetSnapshot.featured(desks: deskCoworkers),
                                       companyEn: c.nameEn, companyZh: c.nameZhHant)
    }

    func activityState() -> FocusActivityAttributes.ContentState {
        let date = Date(timeIntervalSince1970: TimeInterval(now))
        let left = focusRemaining
        let pay = (sessionCoins + focusRate * Double(left) / 60) * 1.1  // full-attendance bonus
        return .init(start: date, end: date.addingTimeInterval(TimeInterval(left)),
                     pausedRemaining: paused ? left : nil, estimatedPay: pay)
    }
}
