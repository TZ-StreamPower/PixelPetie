import SwiftUI

/// Clock in / clock out. Focus minutes are the only thing that pays full wages.
struct FocusBar: View {
    @EnvironmentObject private var store: OfficeStore
    @Environment(\.skin) private var skin
    @AppStorage("focusMinutes") private var minutes = 25

    private let choices = [15, 25, 45, 60]

    var body: some View {
        let p = skin.palette
        VStack(spacing: 10) {
            if store.focusing {
                HStack(spacing: 10) {
                    VStack(alignment: .leading, spacing: 4) {
                        Text(L.clock(store.focusRemaining)).font(Pixel.digits(26))
                            .accessibilityIdentifier("focusTimer")
                        Text(L.t("This session 🪙 \(L.coins(store.sessionCoins))"))
                            .font(Pixel.text(12, relativeTo: .caption))
                    }
                    Spacer()
                    Button(store.paused ? L.t("Resume") : L.t("Pause")) { store.togglePause() }
                        .accessibilityIdentifier("pause")
                        .buttonStyle(ChunkyButtonStyle(fill: .white, text: p.ink, depth: 4, height: 42,
                                                       font: Pixel.text(15)))
                        .frame(width: 96)
                    Button {
                        store.endFocus()
                        Sound.play(.coins)
                        if store.tutorial == .done { store.showingPayslip = true }
                    } label: {
                        Text(L.t("Clock out"))
                    }
                    .accessibilityIdentifier("clockOut")
                    .buttonStyle(ChunkyButtonStyle(fill: p.ink, text: p.tickerText, depth: 4, height: 42,
                                                   font: Pixel.text(15)))
                    .frame(width: 96)
                }
            } else {
                if store.celebrating {
                    Text(L.t("Full shift! +\(L.percent(10)) attendance bonus 🎉"))
                        .font(Pixel.text(15, relativeTo: .callout))
                        .foregroundStyle(p.cta)
                }
                if let earned = store.lastSession {
                    Text(L.t("Session done: +🪙 \(L.coins(earned))"))
                        .font(Pixel.text(14, relativeTo: .callout))
                }
                if store.tutorial != .welcome {
                    MinutePicker(choices: choices, minutes: $minutes)
                }
                Button {
                    if store.tutorial == .welcome { store.startTrialShift() } else { store.startFocus(minutes: minutes) }
                    Sound.play(.clockIn)
                } label: {
                    Text(store.tutorial == .welcome ? L.t("Clock in · 1 min") : L.t("Clock in"))
                }
                .buttonStyle(ChunkyButtonStyle(depth: 6, height: 58, font: Pixel.text(24, relativeTo: .title2)))
                .accessibilityIdentifier("clockIn")
            }
        }
        .padding(.horizontal, 14)
        .padding(.top, 12)
        .padding(.bottom, 6)
        .background {
            p.paper
                .overlay(alignment: .top) { Rectangle().fill(p.ink).frame(height: 3) }
                .ignoresSafeArea(edges: .bottom)
        }
    }
}

/// Shift length: a row of chunky segments; the chosen one is inked.
private struct MinutePicker: View {
    @Environment(\.skin) private var skin
    let choices: [Int]
    @Binding var minutes: Int

    var body: some View {
        let p = skin.palette
        HStack(spacing: 0) {
            ForEach(Array(choices.enumerated()), id: \.element) { i, m in
                Button { minutes = m } label: {
                    Text(L.t("\(m) min"))
                        .font(Pixel.text(14, relativeTo: .subheadline))
                        .foregroundStyle(m == minutes ? p.tickerText : p.ink)
                        .frame(maxWidth: .infinity, minHeight: 34)
                        .background(m == minutes ? p.ink : .white)
                }
                .buttonStyle(.plain)
                .accessibilityAddTraits(m == minutes ? .isSelected : [])
                if i < choices.count - 1 { Rectangle().fill(p.ink).frame(width: 3) }
            }
        }
        .clipShape(RoundedRectangle(cornerRadius: 8))
        .overlay(RoundedRectangle(cornerRadius: 8).strokeBorder(p.ink, lineWidth: 3))
        .fixedSize(horizontal: false, vertical: true)
        .accessibilityElement(children: .contain)
        .accessibilityLabel(L.t("Minutes"))
    }
}
