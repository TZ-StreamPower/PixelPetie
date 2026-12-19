import Foundation
import SwiftUI

/// Which skin the home screen wears: the one you picked (if you own it), or one you're trying.
/// Any skin can be tried for `trialLength`; afterwards the screen goes back to your own pick.
@MainActor
final class SkinManager: ObservableObject {
    static let trialLength: TimeInterval = 180
    static let selectedKey = "skin"
    static let ownedKey = "ownedSkins"

    @Published private(set) var selected: Skin
    /// Skins this Apple ID owns, cached so the right skin shows before the App Store answers.
    @Published private(set) var owned: Set<Skin>
    @Published private(set) var trial: Skin?
    @Published private(set) var trialEnds: Date?
    /// Set for a few seconds after a trial runs out, so the home screen can say so.
    @Published private(set) var trialEnded: Skin?
    @Published var showingShop = false

    /// `-skin id` (screenshots): wear that skin and own everything.
    private let forced: Skin?
    private let defaults: UserDefaults
    private let clock: () -> Date
    private var trialTask: Task<Void, Never>?

    init(defaults: UserDefaults = .standard, forced: Skin? = nil, clock: @escaping () -> Date = Date.init) {
        self.defaults = defaults
        self.forced = forced
        self.clock = clock
        selected = Skin(rawValue: defaults.string(forKey: Self.selectedKey) ?? "") ?? .arcade
        owned = Set((defaults.stringArray(forKey: Self.ownedKey) ?? []).compactMap(Skin.init(rawValue:)))
        // `-skinshop` (screenshots): open the shop on launch.
        showingShop = ProcessInfo.processInfo.arguments.contains("-skinshop")
    }

    /// `-skin id` on launch.
    static func launchSkin(_ args: [String] = ProcessInfo.processInfo.arguments) -> Skin? {
        guard let i = args.firstIndex(of: "-skin"), i + 1 < args.count else { return nil }
        return Skin(rawValue: args[i + 1])
    }

    /// The skin on screen now.
    var current: Skin {
        if let forced { return forced }
        if let trial, let trialEnds, trialEnds > clock() { return trial }
        return owns(selected) ? selected : .arcade
    }

    func owns(_ skin: Skin) -> Bool { skin.productID == nil || forced != nil || owned.contains(skin) }

    /// Seconds left in the current trial, or nil when nothing is being tried.
    func trialSecondsLeft(at date: Date) -> Int? {
        guard trial != nil, let trialEnds, trialEnds > date else { return nil }
        return Int(trialEnds.timeIntervalSince(date).rounded(.up))
    }

    /// Wear a skin you own. Ends any trial.
    func select(_ skin: Skin) {
        guard owns(skin) else { return }
        selected = skin
        defaults.set(skin.rawValue, forKey: Self.selectedKey)
        stopTrial()
    }

    /// Try a skin for `trialLength`, then go back.
    func startTrial(_ skin: Skin) {
        guard !owns(skin) else { select(skin); return }
        trial = skin
        trialEnded = nil
        let ends = clock().addingTimeInterval(Self.trialLength)
        trialEnds = ends
        trialTask?.cancel()
        trialTask = Task { [weak self] in
            try? await Task.sleep(for: .seconds(Self.trialLength))
            guard !Task.isCancelled else { return }
            self?.trialRanOut()
        }
    }

    func stopTrial() {
        trialTask?.cancel()
        trial = nil
        trialEnds = nil
    }

    private func trialRanOut() {
        let skin = trial
        stopTrial()
        trialEnded = skin
        Task { [weak self] in
            try? await Task.sleep(for: .seconds(5))
            if self?.trialEnded == skin { self?.trialEnded = nil }
        }
    }

    /// From the App Store: the product ids this Apple ID owns.
    func setOwned(productIDs: Set<String>) {
        let skins = Set(productIDs.compactMap(Skin.forProduct))
        guard skins != owned else { return }
        owned = skins
        defaults.set(skins.map(\.rawValue).sorted(), forKey: Self.ownedKey)
        // Bought the skin you were trying: keep wearing it.
        if let trial, skins.contains(trial) { select(trial) }
    }
}
