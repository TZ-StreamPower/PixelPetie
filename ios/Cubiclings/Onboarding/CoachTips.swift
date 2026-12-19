import SwiftUI

/// One-time tips that pick up where the first-run guide stops. The guide (TutorialStep) gets you
/// through the first minute; these explain the rest of the office the first time it matters,
/// one at a time, each dismissed with "Got it" and never shown again (Settings can bring them back).
enum CoachTip: String, CaseIterable {
    case lockScreen, hop, conveyor, workOrders, payslip, widget

    /// What the office looks like right now, as far as the tips care.
    struct Context: Equatable {
        var tutorialDone: Bool
        var focusing: Bool
        var hopReady: Bool
        /// A shift has ended since launch (there's a payslip worth opening).
        var shiftEnded: Bool
    }

    /// The tip to show now: the first one, in this order, that is unseen and fits the moment.
    static func next(_ c: Context, seen: Set<CoachTip>) -> CoachTip? {
        guard c.tutorialDone else { return nil }
        return allCases.first { tip in
            guard !seen.contains(tip) else { return false }
            switch tip {
            case .lockScreen: return c.focusing
            case .hop: return c.hopReady && !c.focusing
            case .conveyor: return !c.focusing
            case .workOrders: return !c.focusing && seen.contains(.conveyor)
            case .payslip: return !c.focusing && c.shiftEnded && seen.contains(.workOrders)
            case .widget: return !c.focusing && seen.contains(.payslip) && seen.contains(.lockScreen)
            }
        }
    }

    var text: String {
        switch self {
        case .lockScreen:
            return L.t("You can lock your phone now. The countdown stays on your Lock Screen and in the Dynamic Island, and the shift keeps paying.")
        case .hop:
            return L.t("Your team is ready to job hop! A bigger company multiplies everyone's wages. Your wallet and desks start over; levels stay.")
        case .conveyor:
            return L.t("A new job seeker walks by every 90 seconds. Hire them with wages. Hiring someone you already have levels them up.")
        case .workOrders:
            return L.t("Got to-dos today? Add them as work orders. The first 3 you close each day pay a bonus.")
        case .payslip:
            return L.t("Nice shift! Tap the payslip at the top to see today's pay and what your coworkers think of it.")
        case .widget:
            return L.t("Add a Cubiclings widget to your Home Screen to see today's pay and clock in with one tap. Touch and hold the Home Screen, then find Cubiclings in the widget gallery.")
        }
    }

    var frame: SpriteFrame {
        switch self {
        case .lockScreen: return .workLeft
        case .hop: return .celebrate
        default: return .happy
        }
    }
}

/// Petie's speech bubble for the current tip.
struct CoachBanner: View {
    @EnvironmentObject private var store: OfficeStore
    @Environment(\.skin) private var skin
    let tip: CoachTip

    var body: some View {
        HStack(alignment: .top, spacing: 12) {
            if let petie = Coworker(index: 0) {
                SpriteView(coworker: petie, frame: tip.frame, size: 40).accessibilityHidden(true)
            }
            VStack(alignment: .leading, spacing: 8) {
                Text(tip.text).skinFont(15, relativeTo: .callout)
                Button(L.t("Got it")) { withAnimation { store.dismissTip(tip) } }
                    .buttonStyle(SkinButtonStyle(role: .secondary, height: 32, fontSize: 14))
                    .frame(maxWidth: 120)
                    .accessibilityIdentifier("dismissTip")
            }
            Spacer(minLength: 0)
        }
        .skinPanel(title: skin.theme.panel.isWindow ? L.t("Petie") : nil, icon: "💬", padding: 12)
    }
}
