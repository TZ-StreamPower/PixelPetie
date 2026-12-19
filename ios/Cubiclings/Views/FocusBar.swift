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
                            .foregroundStyle(kind == .neon ? p.gold : barText(kind, p))
                            .accessibilityIdentifier("focusTimer")
                        Text(L.t("This session 🪙 \(L.coins(store.sessionCoins))"))
                            .skinFont(12, relativeTo: .caption)
                            .foregroundStyle(barText(kind, p))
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
                        Text(skin.theme.words.clockOut ?? L.t("Clock out"))
                            .lineLimit(1)
                            .minimumScaleFactor(0.6)
                    }
                    .accessibilityIdentifier("clockOut")
                    .buttonStyle(SkinButtonStyle(role: kind == .trading ? .accent : .dark, height: 42, fontSize: 15))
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
                        .foregroundStyle(barText(kind, p))
                }
                switch kind {
                case .taskbar:
                    taskbar
                case .gamepad:
                    gamepad
                case .fingerprint:
                    if store.tutorial != .welcome { MinutePicker(choices: Self.choices, minutes: $minutes) }
                    Button(action: clockIn) {
                        Text(store.tutorial == .welcome ? L.t("Clock in · 1 min") : (skin.theme.words.clockIn ?? L.t("Clock in")))
                    }
                    .buttonStyle(FingerprintStyle())
                    .accessibilityIdentifier("clockIn")
                default:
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

    private func clockIn() {
        if store.tutorial == .welcome { store.startTrialShift() } else { store.startFocus(minutes: minutes) }
        Sound.play(.clockIn)
    }

    /// Text on the bar itself (not on a button).
    private func barText(_ kind: FocusBarKind, _ p: SkinPalette) -> Color {
        switch kind {
        case .taskbar: return .black
        case .round: return Color(hex: 0x7A4A17)
        case .keys: return .white
        default: return p.body
        }
    }

    private var clockInButton: some View {
        Button(action: clockIn) {
            Text(store.tutorial == .welcome ? L.t("Clock in · 1 min") : (skin.theme.words.clockIn ?? L.t("Clock in")))
                .lineLimit(1)
                .minimumScaleFactor(0.6)
                .padding(.horizontal, 8)
        }
        .accessibilityIdentifier("clockIn")
    }

    /// A handheld's controls: the D-pad and B change the shift length, A clocks in.
    private var gamepad: some View {
        let choices = Self.choices
        let index = choices.firstIndex(of: minutes) ?? 1
        let step = { (by: Int) in minutes = choices[(index + by + choices.count) % choices.count] }
        return HStack(alignment: .center) {
            if store.tutorial != .welcome {
                ZStack {
                    RoundedRectangle(cornerRadius: 4).fill(Color(hex: 0x2B2B2B)).frame(width: 96, height: 32)
                    RoundedRectangle(cornerRadius: 4).fill(Color(hex: 0x2B2B2B)).frame(width: 32, height: 96)
                    HStack(spacing: 32) {
                        Button { step(-1) } label: { Color.clear.frame(width: 32, height: 32).contentShape(Rectangle()) }
                            .accessibilityLabel(L.t("Shorter shift"))
                        Button { step(1) } label: { Color.clear.frame(width: 32, height: 32).contentShape(Rectangle()) }
                            .accessibilityLabel(L.t("Longer shift"))
                    }
                    .buttonStyle(.plain)
                }
                .frame(width: 100, height: 100)
            }
            Spacer()
            VStack(spacing: 4) {
                if store.tutorial != .welcome {
                    Button { step(1) } label: { Text(verbatim: "B") }
                        .buttonStyle(GamepadStyle(size: 52))
                        .accessibilityLabel(L.t("Change minutes"))
                    Text(verbatim: "\(minutes)MIN").skinNumber(9).foregroundStyle(Color(hex: 0x2B2A8C))
                }
            }
            .offset(y: 20)
            VStack(spacing: 4) {
                Button(action: clockIn) {
                    Text(verbatim: "A")
                }
                .buttonStyle(GamepadStyle(size: 60))
                .accessibilityLabel(store.tutorial == .welcome ? L.t("Clock in · 1 min") : (skin.theme.words.clockIn ?? L.t("Clock in")))
                .accessibilityIdentifier("clockIn")
                Text(store.tutorial == .welcome ? L.t("Clock in · 1 min") : (skin.theme.words.clockIn ?? L.t("Clock in")))
                    .skinFont(11).foregroundStyle(Color(hex: 0x2B2A8C))
            }
            .offset(y: -10)
        }
        .padding(.horizontal, 10)
        .padding(.vertical, 8)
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
        case .pills:
            p.paper.ignoresSafeArea(edges: .bottom)
        case .neon:
            LinearGradient(colors: [p.paper.opacity(0), p.paper, p.paper], startPoint: .top, endPoint: .bottom)
                .ignoresSafeArea(edges: .bottom)
        case .round:
            Color(hex: 0xE9C98B)
                .overlay(alignment: .top) { Rectangle().fill(Color(hex: 0xC9A464)).frame(height: 4) }
                .ignoresSafeArea(edges: .bottom)
        case .trading:
            p.paper
                .overlay(alignment: .top) { Rectangle().fill(p.muted.opacity(0.25)).frame(height: 1) }
                .ignoresSafeArea(edges: .bottom)
        case .fingerprint, .keys, .circled, .incense:
            p.paper.ignoresSafeArea(edges: .bottom)
        case .gamepad:
            Color(hex: 0xC9C6BF).ignoresSafeArea(edges: .bottom)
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

/// A handheld's round magenta A/B button.
private struct GamepadStyle: ButtonStyle {
    let size: CGFloat

    func makeBody(configuration: Configuration) -> some View {
        configuration.label
            .font(.system(size: size * 0.32, weight: .heavy, design: .rounded))
            .foregroundStyle(.white)
            .frame(width: size, height: size)
            .background(Circle().fill(Color(hex: 0x9B2257)))
            .background(Circle().fill(Color(hex: 0x5E1434)).offset(y: configuration.isPressed ? 1 : 4))
            .offset(y: configuration.isPressed ? 3 : 0)
    }
}

/// The time clock's big round fingerprint button.
private struct FingerprintStyle: ButtonStyle {
    func makeBody(configuration: Configuration) -> some View {
        VStack(spacing: 2) {
            Image(systemName: "touchid").font(.system(size: 26, weight: .regular))
            configuration.label
                .skinFont(15, relativeTo: .headline)
                .multilineTextAlignment(.center)
                .lineLimit(2)
                .minimumScaleFactor(0.6)
        }
        .foregroundStyle(.white)
        .padding(14)
        .frame(width: 118, height: 118)
        .background(Circle().fill(RadialGradient(colors: [Color(hex: 0x4BA3FF), Color(hex: 0x1458B8)], center: .center,
                                                 startRadius: 0, endRadius: 60)))
        .overlay(Circle().strokeBorder(Color(hex: 0x8F8875), lineWidth: 6))
        .shadow(color: Color(hex: 0x4BA3FF).opacity(configuration.isPressed ? 0.9 : 0.5), radius: configuration.isPressed ? 18 : 10)
        .scaleEffect(configuration.isPressed ? 0.96 : 1)
        .frame(maxWidth: .infinity)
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
            case .round:
                HStack {
                    ForEach(choices, id: \.self) { m in
                        Button { minutes = m } label: {
                            Text(verbatim: "\(m)").skinFont(17)
                                .foregroundStyle(m == minutes ? Color(hex: 0x0E5A86) : Color(hex: 0x7A4A17))
                                .frame(width: 50, height: 50)
                                .background(Circle().fill(.white.opacity(m == minutes ? 1 : 0.35)))
                                .overlay(Circle().strokeBorder(.white, lineWidth: 3))
                        }
                        .frame(maxWidth: .infinity)
                        .buttonStyle(.plain)
                        .accessibilityLabel(L.t("\(m) min"))
                        .accessibilityAddTraits(m == minutes ? .isSelected : [])
                    }
                }
            case .circled:
                HStack {
                    ForEach(choices, id: \.self) { m in
                        Button { minutes = m } label: {
                            Text(verbatim: "\(m)").skinFont(20)
                                .foregroundStyle(Color(hex: 0x2B2B2B))
                                .frame(maxWidth: .infinity, minHeight: 40)
                                .overlay { if m == minutes { Ellipse().stroke(Color(hex: 0xD32F2F), lineWidth: 2.5).padding(.horizontal, 10) } }
                        }
                        .buttonStyle(.plain)
                        .accessibilityLabel(L.t("\(m) min"))
                        .accessibilityAddTraits(m == minutes ? .isSelected : [])
                    }
                    Text(L.t("min")).skinFont(14).foregroundStyle(Color(hex: 0x555555))
                }
                .padding(.horizontal, 10)
                .background(Rectangle().fill(.white).shadow(color: .black.opacity(0.25), radius: 2, y: 2))
                .overlay(alignment: .top) { Rectangle().fill(.white.opacity(0.6)).frame(width: 60, height: 12).offset(y: -6) }
                .rotationEffect(.degrees(-1))
            case .incense:
                HStack {
                    ForEach(Array(choices.enumerated()), id: \.element) { i, m in
                        Button { minutes = m } label: {
                            Text(Self.incense[min(i, Self.incense.count - 1)])
                                .skinFont(15)
                                .foregroundStyle(m == minutes ? Color(hex: 0xC62828) : p.body)
                                .frame(maxWidth: .infinity, minHeight: 34)
                                .overlay(alignment: .bottom) {
                                    if m == minutes { Rectangle().fill(Color(hex: 0xC62828)).frame(height: 2).padding(.horizontal, 6) }
                                }
                        }
                        .buttonStyle(.plain)
                        .accessibilityLabel(L.t("\(m) min"))
                        .accessibilityAddTraits(m == minutes ? .isSelected : [])
                    }
                }
            case .trading, .keys, .fingerprint, .pills:
                HStack(spacing: 8) {
                    ForEach(choices, id: \.self) { m in
                        Button { minutes = m } label: { key(m, kind: skin.theme.focusBar, p) }
                            .buttonStyle(.plain)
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

    /// Shift lengths as incense sticks.
    static var incense: [String] { [L.t("One stick"), L.t("Two sticks"), L.t("Three sticks"), L.t("An hour's retreat")] }

    /// One minute key: flat (trading), plastic (keys, time clock) or a capsule (night market).
    @ViewBuilder
    private func key(_ m: Int, kind: FocusBarKind, _ p: SkinPalette) -> some View {
        let on = m == minutes
        let label = Text(L.t("\(m) min")).skinFont(14, relativeTo: .subheadline).frame(maxWidth: .infinity, minHeight: 36)
        switch kind {
        case .trading:
            label
                .foregroundStyle(on ? p.ctaText : p.body)
                .background(RoundedRectangle(cornerRadius: 4).fill(on ? p.cta : p.muted.opacity(0.18)))
        case .pills:
            label
                .foregroundStyle(on ? p.ink : p.gold)
                .background(Capsule().fill(on ? p.gold : .clear))
                .overlay(Capsule().strokeBorder(p.gold, lineWidth: 2))
        default:
            label
                .foregroundStyle(on ? (kind == .keys ? p.tickerText : p.ink) : Color(hex: 0x333333))
                .background(RoundedRectangle(cornerRadius: 6).fill(on ? (kind == .keys ? p.ink : p.gold) : Color(hex: 0xF2F2F2)))
                .background(RoundedRectangle(cornerRadius: 6).fill(Color(hex: 0x888888)).offset(y: 3))
                .padding(.bottom, 3)
        }
    }
}
