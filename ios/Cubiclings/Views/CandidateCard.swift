import SwiftUI

/// The conveyor: a job seeker walks past every 90 seconds.
struct CandidateCard: View {
    @EnvironmentObject private var store: OfficeStore
    @EnvironmentObject private var purchases: Purchases
    @Environment(\.skin) private var skin

    var body: some View {
        let c = store.candidate
        VStack(alignment: .leading, spacing: 8) {
            if let who = c.coworker {
                HStack(spacing: 12) {
                    SpriteView(coworker: who, frame: c.locked ? .idle : (c.secondsLeft % 2 == 0 ? .wave : .idle),
                               grey: c.locked, size: 72)
                        .offset(x: walkOffset(c.secondsLeft))
                    VStack(alignment: .leading, spacing: 4) {
                        HStack(spacing: 6) {
                            Text(c.locked ? "???" : who.name).skinFont(17, relativeTo: .headline)
                            PixelTag(text: who.rarity.label, fill: Theme.rarity(who.rarity), size: 11)
                        }
                        Group {
                            if !c.locked {
                                Text(verbatim: "\(who.job) · \(who.style.label)")
                            }
                            if c.atDesk {
                                Text(L.t("Already on your team: hiring again levels them up"))
                            } else if c.rehire {
                                Text(L.t("Old colleague: comes back at their old level"))
                            }
                        }
                        .skinFont(12, relativeTo: .caption)
                        .foregroundStyle(skin.palette.muted)
                    }
                    Spacer(minLength: 0)
                }
                hireButton(c)
                if let hired = store.lastHired, store.lastHire == .hired || store.lastHire == .rehired {
                    HStack(alignment: .top, spacing: 6) {
                        SpriteView(coworker: hired, frame: .happy, size: 24)
                        Text(verbatim: "\(hired.name): \u{201C}\(hired.hireLine)\u{201D}")
                            .skinFont(12, relativeTo: .caption)
                    }
                }
                if let outcome = store.lastHire, !outcome.succeeded {
                    Text(message(outcome)).skinFont(12, relativeTo: .caption).foregroundStyle(skin.palette.cta)
                }
            } else {
                Text(L.t("Nobody here right now."))
            }
        }
        .skinPanel(title: skin.theme.words.jobMarket ?? L.t("Job market"), trailing: L.t("next in \(c.secondsLeft)s"),
                   icon: "📇", fill: skin.theme.button == .chunky ? .white : nil)
    }

    private func walkOffset(_ secondsLeft: Int) -> CGFloat {
        // Walk in from the left over the first few seconds of each slot.
        let interval = 90
        let elapsed = interval - secondsLeft
        return elapsed < 4 ? CGFloat(elapsed - 4) * 20 : 0
    }

    @ViewBuilder
    private func hireButton(_ c: CandidateInfo) -> some View {
        Button {
            if c.locked {
                purchases.showingUnlock = true
            } else if store.hire().succeeded {
                Sound.play(.hire)
            } else {
                Haptics.play(.denied)
            }
        } label: {
            HStack {
                if c.locked && c.coworker?.pack == 2 {
                    Text(L.t("Get the Remote Crew pack to hire"))
                } else if c.locked && c.coworker?.inPack == true {
                    Text(L.t("Get the Pantry Pals pack to hire"))
                } else if c.locked {
                    Text(L.t("Unlock the full game to hire"))
                } else if c.price == 0 {
                    Text(L.t("Hire for free"))
                } else {
                    Text((c.atDesk ? L.t("Level up") : L.t("Hire")) + "  🪙 " + L.coins(c.price))
                }
            }
            .lineLimit(1)
            .minimumScaleFactor(0.7)
            .padding(.horizontal, 8)
        }
        .buttonStyle(SkinButtonStyle(role: c.locked ? .accent : .primary))
        .disabled(!c.locked && c.price > store.wallet)
        .accessibilityIdentifier("hire")
    }

    private func message(_ outcome: HireOutcome) -> String {
        switch outcome {
        case .gone: return L.t("They already left.")
        case .locked: return L.t("Needs the full game.")
        case .noDesk: return L.t("No free desk. Send someone home first.")
        case .tooPoor: return L.t("Not enough coins yet.")
        case .maxLevel: return L.t("Already at the top level.")
        default: return ""
        }
    }
}

struct HopCard: View {
    @EnvironmentObject private var store: OfficeStore
    @EnvironmentObject private var purchases: Purchases
    @Environment(\.skin) private var skin

    var body: some View {
        let company = store.company
        let status = store.hopStatus
        if status != .lastCompany {
            let next = Company.at(company.index + 1)
            VStack(alignment: .leading, spacing: 6) {
                Text(L.t("Needs 🪙 \(L.coins(company.hopCost)) and \(company.requiredCount)× \(company.requiredRarity.label)+ at a desk. Wages ×\(next.multiplier), \(next.desks) desks. Your wallet and desks start over; levels stay."))
                    .skinFont(12, relativeTo: .caption)
                    .foregroundStyle(skin.palette.muted)
                Button(status == .locked ? L.t("Unlock the full game to job hop")
                                         : L.t("Job hop")) {
                    if status == .locked { purchases.showingUnlock = true } else if store.hop() { Sound.play(.hop) }
                }
                .buttonStyle(SkinButtonStyle(role: .accent, height: 40, fontSize: 16))
                .disabled(status != .ready && status != .locked)
            }
            .skinPanel(title: L.t("Job hop to \(next.name)"), icon: "🚚")
        }
    }
}
