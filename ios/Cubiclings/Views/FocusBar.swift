import SwiftUI

/// Clock in / clock out. Focus minutes are the only thing that pays full wages.
struct FocusBar: View {
    @EnvironmentObject private var store: OfficeStore
    @AppStorage("focusMinutes") private var minutes = 25

    private let choices = [15, 25, 45, 60]

    var body: some View {
        VStack(spacing: 10) {
            if store.focusing {
                HStack {
                    VStack(alignment: .leading) {
                        Text(L.clock(store.focusRemaining)).font(Theme.pixelFont(32))
                            .accessibilityIdentifier("focusTimer")
                        Text(L.t("This session 🪙 \(L.coins(store.sessionCoins))"))
                            .font(.caption.monospaced())
                    }
                    Spacer()
                    Button(store.paused ? L.t("Resume") : L.t("Pause")) { store.togglePause() }
                        .accessibilityIdentifier("pause")
                        .buttonStyle(.bordered)
                    Button {
                        store.endFocus()
                        Sound.play(.coins)
                        if store.tutorial == .done { store.showingPayslip = true }
                    } label: {
                        // The screen sets ink as its foreground; force white or the label vanishes on the ink tint.
                        Text(L.t("Clock out")).foregroundStyle(.white)
                    }
                    .accessibilityIdentifier("clockOut")
                        .buttonStyle(.borderedProminent)
                        .tint(Theme.ink)
                }
            } else {
                if store.celebrating {
                    Text(L.t("Full shift! +\(L.percent(10)) attendance bonus 🎉"))
                        .font(.callout.weight(.bold))
                        .foregroundStyle(Theme.accent)
                }
                if let earned = store.lastSession {
                    Text(L.t("Session done: +🪙 \(L.coins(earned))"))
                        .font(.callout.monospaced())
                }
                if store.tutorial != .welcome {
                    Picker(L.t("Minutes"), selection: $minutes) {
                        ForEach(choices, id: \.self) { Text(L.t("\($0) min")).tag($0) }
                    }
                    .pickerStyle(.segmented)
                }
                Button {
                    if store.tutorial == .welcome { store.startTrialShift() } else { store.startFocus(minutes: minutes) }
                    Sound.play(.clockIn)
                } label: {
                    Text(store.tutorial == .welcome ? L.t("Clock in · 1 min") : L.t("Clock in"))
                        .font(Theme.pixelFont(20)).frame(maxWidth: .infinity)
                }
                .buttonStyle(.borderedProminent)
                .tint(Theme.accent)
                .controlSize(.large)
                .accessibilityIdentifier("clockIn")
            }
        }
        .padding(16)
        .background(.ultraThinMaterial)
        .clipShape(RoundedRectangle(cornerRadius: 18))
        .padding(.horizontal, 12)
        .padding(.bottom, 8)
    }
}
