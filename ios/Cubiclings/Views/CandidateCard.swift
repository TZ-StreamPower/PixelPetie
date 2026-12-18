import SwiftUI

/// The conveyor: a job seeker walks past every 90 seconds.
struct CandidateCard: View {
    @EnvironmentObject private var store: OfficeStore
    @EnvironmentObject private var purchases: Purchases

    var body: some View {
        let c = store.candidate
        VStack(alignment: .leading, spacing: 8) {
            HStack {
                Text(L.t("Job market", "人才市場")).font(Theme.pixelFont(14))
                Spacer()
                Text(L.t("next in \(c.secondsLeft)s", "\(c.secondsLeft) 秒後換人"))
                    .font(.caption.monospaced())
                    .opacity(0.6)
            }
            if let who = c.coworker {
                HStack(spacing: 12) {
                    SpriteView(coworker: who, frame: c.locked ? .idle : (c.secondsLeft % 2 == 0 ? .wave : .idle),
                               grey: c.locked, size: 72)
                        .offset(x: walkOffset(c.secondsLeft))
                    VStack(alignment: .leading, spacing: 4) {
                        HStack(spacing: 6) {
                            Text(c.locked ? "???" : who.name).font(.headline)
                            Text(who.rarity.label)
                                .font(.caption2.bold())
                                .padding(.horizontal, 5)
                                .background(Capsule().fill(Theme.rarity(who.rarity)))
                                .foregroundStyle(.white)
                        }
                        if !c.locked {
                            Text("\(who.job) · \(who.style.label)").font(.caption)
                        }
                        if c.atDesk {
                            Text(L.t("Already on your team: hiring again levels them up",
                                     "已是同事：再次雇用可升級")).font(.caption2)
                        } else if c.rehire {
                            Text(L.t("Old colleague: comes back at their old level", "老同事：回來後保留等級"))
                                .font(.caption2)
                        }
                    }
                    Spacer(minLength: 0)
                }
                hireButton(c)
                if let hired = store.lastHired, store.lastHire == .hired || store.lastHire == .rehired {
                    HStack(alignment: .top, spacing: 6) {
                        SpriteView(coworker: hired, frame: .happy, size: 24)
                        Text("\(hired.name): \u{201C}\(hired.hireLine)\u{201D}").font(.caption.italic())
                    }
                }
                if let outcome = store.lastHire, !outcome.succeeded {
                    Text(message(outcome)).font(.caption).foregroundStyle(Theme.accent)
                }
            } else {
                Text(L.t("Nobody here right now.", "目前沒有人。")).font(.callout)
            }
        }
        .padding(14)
        .background(RoundedRectangle(cornerRadius: 14).fill(.white.opacity(0.75)))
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
            if c.locked { purchases.showingUnlock = true } else if store.hire().succeeded { Sound.play(.hire) }
        } label: {
            HStack {
                if c.locked && c.coworker?.pack == 2 {
                    Text(L.t("Get the Remote Crew pack to hire", "購買遠端小組同事包即可雇用"))
                } else if c.locked && c.coworker?.inPack == true {
                    Text(L.t("Get the Pantry Pals pack to hire", "購買茶水間同事包即可雇用"))
                } else if c.locked {
                    Text(L.t("Unlock the full game to hire", "解鎖完整版即可雇用"))
                } else if c.price == 0 {
                    Text(L.t("Hire for free", "免費雇用"))
                } else {
                    Text((c.atDesk ? L.t("Level up", "升級") : L.t("Hire", "雇用")) + "  🪙 " + L.coins(c.price))
                }
            }
            .frame(maxWidth: .infinity)
        }
        .buttonStyle(.borderedProminent)
        .tint(c.locked ? .gray : Theme.accent)
        .disabled(!c.locked && c.price > store.wallet)
        .accessibilityIdentifier("hire")
    }

    private func message(_ outcome: HireOutcome) -> String {
        switch outcome {
        case .gone: return L.t("They already left.", "他已經走了。")
        case .locked: return L.t("Needs the full game.", "需要完整版。")
        case .noDesk: return L.t("No free desk. Send someone home first.", "沒有空工位，先請一位同事回家。")
        case .tooPoor: return L.t("Not enough coins yet.", "錢還不夠。")
        case .maxLevel: return L.t("Already at the top level.", "已經滿級了。")
        default: return ""
        }
    }
}

struct HopCard: View {
    @EnvironmentObject private var store: OfficeStore
    @EnvironmentObject private var purchases: Purchases

    var body: some View {
        let company = store.company
        let status = store.hopStatus
        if status != .lastCompany {
            let next = Company.at(company.index + 1)
            VStack(alignment: .leading, spacing: 6) {
                Text(L.t("Job hop to \(next.name)", "跳槽到「\(next.name)」")).font(Theme.pixelFont(14))
                Text(L.t("Needs 🪙 \(L.coins(company.hopCost)) and \(company.requiredCount)× \(company.requiredRarity.label)+ at a desk. Wages ×\(next.multiplier), \(next.desks) desks. Your wallet and desks start over; levels stay.",
                         "需要 🪙 \(L.coins(company.hopCost))，且工位上有 \(company.requiredCount) 位 \(company.requiredRarity.label) 以上同事。薪水 ×\(next.multiplier)，\(next.desks) 個工位。錢包與工位重新開始，等級保留。"))
                    .font(.caption)
                Button(status == .locked ? L.t("Unlock the full game to job hop", "解鎖完整版即可跳槽")
                                         : L.t("Job hop", "跳槽")) {
                    if status == .locked { purchases.showingUnlock = true } else if store.hop() { Sound.play(.hop) }
                }
                .buttonStyle(.bordered)
                .disabled(status != .ready && status != .locked)
            }
            .padding(14)
            .frame(maxWidth: .infinity, alignment: .leading)
            .background(RoundedRectangle(cornerRadius: 14).fill(.white.opacity(0.5)))
        }
    }
}
