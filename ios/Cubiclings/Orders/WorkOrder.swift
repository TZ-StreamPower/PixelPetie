import Foundation

/// A to-do on the office board (工單). Ticking one off pays a bonus for the first few each day;
/// the core decides how much (`ppo_complete_order`). Titles stay on the phone and never reach the core.
struct WorkOrder: Codable, Identifiable, Equatable {
    var id = UUID()
    var title: String
    var created: Date
    /// When it was closed; nil while open.
    var closed: Date?
    /// Coins it paid when closed (0 once the day's paid orders were used up).
    var bonus: Double = 0

    var isOpen: Bool { closed == nil }
}

/// The board's list, saved as JSON beside the office save.
struct WorkOrderList {
    static let maxOpen = 30
    static let maxTitle = 80

    private(set) var items: [WorkOrder] = []
    let url: URL

    init(url: URL) {
        self.url = url
        if let data = try? Data(contentsOf: url),
           let saved = try? JSONDecoder().decode([WorkOrder].self, from: data) {
            items = saved
        }
    }

    var open: [WorkOrder] { items.filter(\.isOpen) }

    /// Orders closed on the same local day as `now`, newest first.
    func closedToday(now: Date, calendar: Calendar = .current) -> [WorkOrder] {
        items.filter { $0.closed.map { calendar.isDate($0, inSameDayAs: now) } ?? false }
            .sorted { ($0.closed ?? .distantPast) > ($1.closed ?? .distantPast) }
    }

    /// Trims and caps the title; returns nil when there's nothing to add or the board is full.
    @discardableResult
    mutating func add(_ title: String, now: Date) -> WorkOrder? {
        let text = String(title.trimmingCharacters(in: .whitespacesAndNewlines).prefix(Self.maxTitle))
        guard !text.isEmpty, open.count < Self.maxOpen else { return nil }
        let order = WorkOrder(title: text, created: now)
        items.append(order)
        return order
    }

    /// Marks an open order closed. Returns false if it isn't open (closing pays only once).
    mutating func close(_ id: UUID, now: Date, bonus: Double) -> Bool {
        guard let i = items.firstIndex(where: { $0.id == id && $0.isOpen }) else { return false }
        items[i].closed = now
        items[i].bonus = bonus
        return true
    }

    mutating func remove(_ id: UUID) {
        items.removeAll { $0.id == id }
    }

    /// Closed orders from earlier days leave the board.
    mutating func prune(now: Date, calendar: Calendar = .current) {
        items.removeAll { order in
            guard let closed = order.closed else { return false }
            return !calendar.isDate(closed, inSameDayAs: now)
        }
    }

    func save() {
        guard let data = try? JSONEncoder().encode(items) else { return }
        try? FileManager.default.createDirectory(at: url.deletingLastPathComponent(), withIntermediateDirectories: true)
        try? data.write(to: url, options: [.atomic, .completeFileProtectionUntilFirstUserAuthentication])
    }
}
