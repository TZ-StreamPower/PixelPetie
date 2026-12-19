import SwiftUI

/// Clock in / clock out. Focus minutes are the only thing that pays full wages.
struct FocusBar: View {
    @EnvironmentObject private var store: OfficeStore
    @Environment(\.skin) private var skin
    @AppStorage("focusMinutes") private var minutes = 25

    static let choices = [15, 25, 45, 60]

    var body: some View {
        let p = skin.palette
        let kind = skin.theme.focusBar
        VStack(spacing: 10) {
            if store.focusing {
                HStack(spacing: 10) {
                    VStack(alignment: .leading, spacing: 4) {
                        Text(L.clock(store.focusRemaining)).skinNumber(28)
                            .foregroundStyle(kind == .neon ? p.gold : (kind == .taskbar ? .black : p.body))
                            .accessibilityIdentifier("focusTimer")
                        Text(L.t("This session 🪙 \(L.coins(store.sessionCoins))"))
                            .skinFont(12, relativeTo: .caption)
                            .foregroundStyle(kind == .taskbar ? .black : p.body)
                    }
                    Spacer()
                    Button(store.paused ? L.t("Resume") : L.t("Pause")) { store.togglePause() }
                        .accessibilityIdentifier("pause")
                        .buttonStyle(SkinButtonStyle(role: .secondary, height: 42, fontSize: 15))
                        .frame(width: 96)
                    Button {
                        store.endFocus()
                        Sound.play(.coins)
                        if store.tutorial == .done { store.showingPayslip = true }
                    } label: {
                        Text(L.t("Clock out"))
                    }
                    .accessibilityIdentifier("clockOut")
                    .buttonStyle(SkinButtonStyle(role: .dark, height: 42, fontSize: 15))
                    .frame(width: 96)
                }
            } else {
                if store.celebrating {
                    Text(L.t("Full shift! +\(L.percent(10)) attendance bonus 🎉"))
                        .skinFont(15, relativeTo: .callout)
                        .foregroundStyle(kind == .taskbar ? Color(hex: 0xC00000) : p.cta)
                }
                if let earned = store.lastSession {
                    Text(L.t("Session done: +🪙 \(L.coins(earned))"))
                        .skinFont(14, relativeTo: .callout)
                        .foregroundStyle(kind == .taskbar ? .black : p.body)
                }
                if kind == .taskbar {
                    taskbar
                } else {
                    if store.tutorial != .welcome { MinutePicker(choices: Self.choices, minutes: $minutes) }
                    clockInButton
                        .buttonStyle(SkinButtonStyle(role: .primary, height: 58, fontSize: 22))
                }
            }
        }
        .padding(.horizontal, kind == .taskbar ? 6 : 14)
        .padding(.top, kind == .taskbar ? 6 : 12)
        .padding(.bottom, 6)
        .background { background(kind, p) }
    }

    private var clockInButton: some View {
        Button {
            if store.tutorial == .welcome { store.startTrialShift() } else { store.startFocus(minutes: minutes) }
            Sound.play(.clockIn)
        } label: {
            Text(store.tutorial == .welcome ? L.t("Clock in · 1 min") : (skin.theme.words.clockIn ?? L.t("Clock in")))
                .lineLimit(1)
                .minimumScaleFactor(0.6)
                .padding(.horizontal, 8)
        }
        .accessibilityIdentifier("clockIn")
    }

    /// A taskbar: the clock-in button where Start would be, the minute buttons, and a tray clock.
    private var taskbar: some View {
        HStack(spacing: 6) {
            clockInButton
                .buttonStyle(TaskbarStartStyle())
                .layoutPriority(1)
            if store.tutorial != .welcome {
                ForEach(Self.choices, id: \.self) { m in
                    Button { minutes = m } label: {
                        Text(verbatim: "\(m)").skinFont(15).foregroundStyle(.black)
                            .frame(width: 34, height: 38)
                            .bevel(raised: m != minutes, fill: m == minutes ? Color(hex: 0xD8D8D8) : Color(hex: 0xC3C3C3))
                    }
                    .buttonStyle(.plain)
                    .accessibilityLabel(L.t("\(m) min"))
                    .accessibilityAddTraits(m == minutes ? .isSelected : [])
                }
            }
            Spacer(minLength: 0)
            TimelineView(.periodic(from: .now, by: 30)) { context in
                Text(context.date, format: .dateTime.hour().minute()).skinFont(13).foregroundStyle(.black)
                    .padding(.horizontal, 8)
                    .frame(height: 38)
                    .bevel(raised: false)
            }
            .accessibilityHidden(true)
        }
    }

    @ViewBuilder
    private func background(_ kind: FocusBarKind, _ p: SkinPalette) -> some View {
        switch kind {
        case .chunky:
            p.paper
                .overlay(alignment: .top) { Rectangle().fill(p.ink).frame(height: 3) }
                .ignoresSafeArea(edges: .bottom)
        case .taskbar:
            Color(hex: 0xC3C3C3)
                .overlay(alignment: .top) { Rectangle().fill(.white).frame(height: 2) }
                .ignoresSafeArea(edges: .bottom)
        case .neon:
            LinearGradient(colors: [p.paper.opacity(0), p.paper, p.paper], startPoint: .top, endPoint: .bottom)
                .ignoresSafeArea(edges: .bottom)
        }
    }
}

/// The taskbar's Start-style button: bold, bevelled, with a red ▶.
private struct TaskbarStartStyle: ButtonStyle {
    func makeBody(configuration: Configuration) -> some View {
        HStack(spacing: 6) {
            Text(verbatim: "▶").font(.system(size: 13, weight: .black)).foregroundStyle(Color(hex: 0xC00000))
            configuration.label.skinFont(17, relativeTo: .headline).foregroundStyle(.black)
        }
        .padding(.horizontal, 10)
        .frame(height: 42)
        .bevel(raised: !configuration.isPressed)
    }
}

/// Shift length: a row of segments in the current skin's style.
struct MinutePicker: View {
    @Environment(\.skin) private var skin
    let choices: [Int]
    @Binding var minutes: Int

    var body: some View {
        let p = skin.palette
        Group {
            switch skin.theme.focusBar {
            case .neon:
                HStack(spacing: 8) {
                    ForEach(choices, id: \.self) { m in
                        Button { minutes = m } label: {
                            Text(verbatim: "\(m)").skinNumber(12)
                                .frame(maxWidth: .infinity, minHeight: 36)
                                .foregroundStyle(m == minutes ? p.blue : p.muted)
                                .background(RoundedRectangle(cornerRadius: 6)
                                    .strokeBorder(m == minutes ? p.blue : Color(hex: 0x4A3A7A), lineWidth: 2))
                                .shadow(color: m == minutes ? p.blue : .clear, radius: 6)
                        }
                        .buttonStyle(.plain)
                        .accessibilityLabel(L.t("\(m) min"))
                        .accessibilityAddTraits(m == minutes ? .isSelected : [])
                    }
                }
            default:
                HStack(spacing: 0) {
                    ForEach(Array(choices.enumerated()), id: \.element) { i, m in
                        Button { minutes = m } label: {
                            Text(L.t("\(m) min"))
                                .skinFont(14, relativeTo: .subheadline)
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
            }
        }
        .fixedSize(horizontal: false, vertical: true)
        .accessibilityElement(children: .contain)
        .accessibilityLabel(L.t("Minutes"))
    }
}
