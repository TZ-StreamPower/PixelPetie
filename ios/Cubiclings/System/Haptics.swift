import UIKit

/// Taptic feedback for the key moments (clock in, payday, hire, job hop, closing an order).
/// Every sound effect brings its haptic along (see `Sound.play`), so the two never drift apart;
/// haptics have their own switch in Settings and still play when sound is off or the phone is silent.
/// Devices without a Taptic Engine ignore the generators.
@MainActor
enum Haptics {
    enum Pulse: Equatable {
        case impact(UIImpactFeedbackGenerator.FeedbackStyle)
        case success, warning
        case selection
    }

    /// Extra moments that have no sound of their own.
    enum Event {
        /// An order closed after today's paid ones are used up.
        case orderClosed
        /// A hire that didn't go through (they left, or no free desk).
        case denied
    }

    static let settingKey = "hapticsOn"

    static var enabled: Bool { UserDefaults.standard.object(forKey: settingKey) as? Bool ?? true }

    /// (pulse, delay in seconds) for each sound effect, echoing the rhythm of its notes.
    nonisolated static func pattern(_ effect: Sound.Effect) -> [(Pulse, Double)] {
        switch effect {
        case .clockIn: return [(.impact(.rigid), 0), (.impact(.rigid), 0.06)]  // the punch-card double beep
        case .coins: return [(.success, 0)]
        case .hire: return [(.impact(.light), 0), (.impact(.medium), 0.14), (.impact(.heavy), 0.21)]
        case .hop: return [(.impact(.heavy), 0), (.impact(.medium), 0.36), (.success, 0.48)]
        }
    }

    nonisolated static func pattern(_ event: Event) -> [(Pulse, Double)] {
        switch event {
        case .orderClosed: return [(.selection, 0)]
        case .denied: return [(.warning, 0)]
        }
    }

    static func play(_ effect: Sound.Effect) { run(pattern(effect)) }
    static func play(_ event: Event) { run(pattern(event)) }

    private static func run(_ pulses: [(Pulse, Double)]) {
        guard enabled else { return }
        for (pulse, delay) in pulses {
            if delay == 0 {
                fire(pulse)
            } else {
                DispatchQueue.main.asyncAfter(deadline: .now() + delay) { MainActor.assumeIsolated { fire(pulse) } }
            }
        }
    }

    private static func fire(_ pulse: Pulse) {
        switch pulse {
        case .impact(let style): UIImpactFeedbackGenerator(style: style).impactOccurred()
        case .success: UINotificationFeedbackGenerator().notificationOccurred(.success)
        case .warning: UINotificationFeedbackGenerator().notificationOccurred(.warning)
        case .selection: UISelectionFeedbackGenerator().selectionChanged()
        }
    }
}
