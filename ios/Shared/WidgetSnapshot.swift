import Foundation

/// What the widgets know about the office: written by the app whenever something changes,
/// then projected forward on the widget's timeline with the same wage rules (wall clock, 8 h cap).
struct WidgetSnapshot: Codable, Equatable {
    var savedAt: Date
    var wallet: Double
    var today: Double
    var idlePerMin: Double
    var focusPerMin: Double
    var companyEn: String
    var companyZh: String
    var desks: [Int]
    /// Set while a session is running and not paused.
    var focusStart: Date?
    var focusEnd: Date?
    var pausedRemaining: Int?
    /// Company tier index (0…4) for the office backdrop; nil in snapshots written before tiers had rooms.
    var company: Int?

    static let offlineCapSeconds: TimeInterval = 8 * 3600

    var companyName: String { L.pick(companyEn, companyZh) }

    /// The coworker the widgets show: the rarest one at a desk other than Petie, else Petie.
    var featured: Int { Self.featured(desks: desks) }

    static func featured(desks: [Int]) -> Int {
        let hires = desks.filter { $0 != 0 }.compactMap { Coworker(index: UInt8(clamping: $0)) }
        return Int(hires.max { $0.rarity.rawValue < $1.rarity.rawValue }?.index ?? 0)
    }

    func isFocusing(at date: Date) -> Bool {
        guard let end = focusEnd else { return false }
        return date < end
    }

    /// Wallet and today's pay as they would read at `date` if nothing else happened.
    func estimate(at date: Date, calendar: Calendar = .current) -> (wallet: Double, today: Double) {
        guard date > savedAt else { return (wallet, today) }
        var focusSec: TimeInterval = 0
        var idleFrom = savedAt
        if let end = focusEnd {
            focusSec = max(0, min(date, end).timeIntervalSince(savedAt))
            idleFrom = max(savedAt, end)
        }
        let idleSec = min(max(0, date.timeIntervalSince(idleFrom)), Self.offlineCapSeconds)
        let gain = focusSec / 60 * focusPerMin + idleSec / 60 * idlePerMin
        if calendar.isDate(date, inSameDayAs: savedAt) {
            return (wallet + gain, today + gain)
        }
        // A new day started: only what was earned since midnight counts as today.
        let midnight = calendar.startOfDay(for: date)
        let idleToday = min(max(0, date.timeIntervalSince(max(midnight, idleFrom))), idleSec)
        return (wallet + gain, idleToday / 60 * idlePerMin)
    }

    // MARK: - Storage

    static var fileURL: URL? { AppGroup.container?.appendingPathComponent("widget.json") }

    static func load() -> WidgetSnapshot? {
        guard let url = fileURL, let data = try? Data(contentsOf: url) else { return nil }
        return try? JSONDecoder().decode(WidgetSnapshot.self, from: data)
    }

    func write() {
        guard let url = Self.fileURL, let data = try? JSONEncoder().encode(self) else { return }
        try? data.write(to: url, options: .atomic)
    }

    static let preview = WidgetSnapshot(
        savedAt: Date(), wallet: 1846.5, today: 312, idlePerMin: 1.9, focusPerMin: 20.8,
        companyEn: "Startup", companyZh: "新創公司", desks: [0, 11, 12, 3, 4],
        focusStart: nil, focusEnd: nil, pausedRemaining: nil, company: 1)
}
