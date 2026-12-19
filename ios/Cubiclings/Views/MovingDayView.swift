import SwiftUI

/// The 3-second moving-day animation after a job hop (PRD 4.4): the team carries their boxes out of
/// the old office, the lights go out, and the new company's office flickers on as Petie walks in.
/// Shown over the whole app; tap to skip. With Reduce Motion it only shows the new office.
struct MovingDayView: View {
    let move: MovingDay
    let onFinish: () -> Void

    @Environment(\.accessibilityReduceMotion) private var reduceMotion
    @State private var start = Date()

    /// Seconds the whole animation runs.
    static let duration: Double = 3.0
    /// The old office goes dark at this point and the new one takes its place.
    static let switchAt: Double = 1.75

    var body: some View {
        let from = Company.at(move.from), to = Company.at(move.to)
        ZStack {
            Theme.paper.ignoresSafeArea()
            TimelineView(.animation(minimumInterval: 1.0 / 30, paused: move.frozenAt != nil)) { context in
                let t = time(at: context.date)
                VStack(spacing: 16) {
                    caption(t, from: from, to: to)
                        .frame(height: 64)
                    MovingStage(move: move, t: t)
                        .frame(height: 260)
                        .clipShape(RoundedRectangle(cornerRadius: 14))
                        .padding(.horizontal, 16)
                    Text(L.t("Tap to skip"))
                        .font(.caption2)
                        .opacity(move.frozenAt == nil ? 0.5 : 0)
                }
            }
        }
        .foregroundStyle(Theme.ink)
        .contentShape(Rectangle())
        .onTapGesture { onFinish() }
        .accessibilityElement(children: .ignore)
        .accessibilityLabel(L.t("Moving day: the team packs up at \(from.name) and moves to \(to.name)."))
        .accessibilityAddTraits(.isButton)
        .accessibilityHint(L.t("Tap to skip"))
        .task(id: move.id) {
            start = Date()
            guard move.frozenAt == nil else { return }
            try? await Task.sleep(for: .seconds(reduceMotion ? 1.6 : Self.duration))
            if !Task.isCancelled { onFinish() }
        }
    }

    /// Animation time in seconds. Reduce Motion holds the final, lit-up frame.
    private func time(at date: Date) -> Double {
        if let frozen = move.frozenAt { return frozen }
        if reduceMotion { return Self.duration - 0.2 }
        return min(Self.duration, max(0, date.timeIntervalSince(start)))
    }

    @ViewBuilder
    private func caption(_ t: Double, from: Company, to: Company) -> some View {
        if t < Self.switchAt {
            Text(L.t("Packing up at \(from.name)…"))
                .font(Theme.pixelFont(16))
                .multilineTextAlignment(.center)
                .opacity(min(1, t / 0.25))
        } else {
            let pop = min(1, max(0, (t - 2.25) / 0.2))
            VStack(spacing: 4) {
                Text(L.t("Welcome to \(to.name)!"))
                    .font(Theme.pixelFont(20))
                    .multilineTextAlignment(.center)
                Text(L.t("Wages ×\(to.multiplier) · \(to.desks) desks"))
                    .font(.footnote.monospaced())
                    .opacity(0.75)
            }
            .scaleEffect(0.6 + 0.4 * pop)
            .opacity(pop)
        }
    }
}

/// The office in the middle of the moving-day animation at time `t`.
struct MovingStage: View {
    let move: MovingDay
    let t: Double

    /// Sprite size on the stage.
    private let size: CGFloat = 56

    var body: some View {
        GeometryReader { geo in
            let w = geo.size.width, h = geo.size.height
            let floorY = h - 36
            let newOffice = t >= MovingDayView.switchAt
            ZStack(alignment: .topLeading) {
                // Same backdrop as the desks, so a per-company office (PRD 4.4 scenes) shows up here too.
                OfficeBackdrop(company: newOffice ? move.to : move.from)
                    .id(newOffice)

                if !newOffice {
                    ForEach(Array(move.crew.enumerated()), id: \.offset) { i, c in
                        let x = leavingX(i, width: w)
                        carrier(c, walking: t > leavingDelay(i), boxOnFloor: false)
                            .position(x: x, y: floorY - size / 2 + bob(i))
                    }
                } else if let petie = Coworker(index: 0) {
                    // Petie always comes along (core: desks[0] stays) and sets the first box down.
                    let arrive = min(1, max(0, (t - 1.95) / 0.6))
                    let x = -size + (w * 0.5 + size) * easeOut(arrive)
                    carrier(petie, walking: arrive < 1, boxOnFloor: arrive >= 1)
                        .position(x: x, y: floorY - size / 2 + (arrive < 1 ? bob(0) : 0))
                }

                Color.black.opacity(darkness).allowsHitTesting(false)
            }
        }
    }

    // MARK: Timing

    /// When coworker `i` starts walking: the one nearest the door goes first.
    private func leavingDelay(_ i: Int) -> Double {
        let n = move.crew.count
        guard n > 1 else { return 0.3 }
        return 0.25 + 0.4 * Double(n - 1 - i) / Double(n - 1)
    }

    private func leavingX(_ i: Int, width w: CGFloat) -> CGFloat {
        let n = CGFloat(max(1, move.crew.count))
        let spacing = min(size * 0.85, w * 0.7 / n)
        let startX = w * 0.15 + CGFloat(i) * spacing
        let speed = w * 1.15 + size  // points per second: everyone is out of the door before the lights go
        return startX + CGFloat(max(0, t - leavingDelay(i))) * speed
    }

    /// Lights out, then a fluorescent flicker as the new office switches on.
    private var darkness: Double {
        let keys: [(Double, Double)] = [
            (1.40, 0), (1.70, 0.9), (1.85, 0.9), (1.90, 0.25), (1.96, 0.85),
            (2.04, 0.3), (2.10, 0.7), (2.20, 0.15), (2.40, 0),
        ]
        guard let first = keys.first, t > first.0 else { return 0 }
        for (a, b) in zip(keys, keys.dropFirst()) where t <= b.0 {
            let f = (t - a.0) / (b.0 - a.0)
            return a.1 + (b.1 - a.1) * f
        }
        return keys.last?.1 ?? 0
    }

    /// A two-step walking bob, a little out of phase per coworker.
    private func bob(_ i: Int) -> CGFloat {
        Int(t * 8 + Double(i) * 0.5) % 2 == 0 ? 0 : -3
    }

    private func easeOut(_ x: Double) -> CGFloat { CGFloat(1 - (1 - x) * (1 - x)) }

    // MARK: Drawing

    @ViewBuilder
    private func carrier(_ c: Coworker, walking: Bool, boxOnFloor: Bool) -> some View {
        let frame: SpriteFrame = boxOnFloor ? .celebrate : (walking ? .idle : .sweat)
        HStack(alignment: .bottom, spacing: -6) {
            ZStack(alignment: .bottom) {
                SpriteView(coworker: c, frame: frame, size: size)
                if !boxOnFloor {
                    CardboardBox().frame(width: size * 0.55, height: size * 0.4).offset(y: -size * 0.02)
                }
            }
            if boxOnFloor {
                CardboardBox().frame(width: size * 0.55, height: size * 0.4)
            }
        }
    }
}

/// A pixel-art moving box: flaps, a tape strip and a scribbled label.
struct CardboardBox: View {
    var body: some View {
        Canvas { ctx, size in
            let px = max(1, (size.width / 14).rounded(.down))
            func rect(_ x: CGFloat, _ y: CGFloat, _ w: CGFloat, _ h: CGFloat, _ c: Color) {
                ctx.fill(Path(CGRect(x: x * px, y: y * px, width: w * px, height: h * px)), with: .color(c))
            }
            let board = Color(red: 0.80, green: 0.60, blue: 0.38)
            let shade = Color(red: 0.64, green: 0.45, blue: 0.27)
            let tape = Color(red: 0.93, green: 0.84, blue: 0.62)
            rect(0, 2, 14, 8, board)       // body
            rect(0, 9, 14, 1, shade)       // bottom edge
            rect(0, 1, 6, 1, shade)        // open flaps
            rect(8, 1, 6, 1, shade)
            rect(6, 1, 2, 9, tape)         // tape
            rect(2, 5, 3, 1, Theme.ink.opacity(0.55))  // label scribble
            rect(9, 6, 3, 1, Theme.ink.opacity(0.35))
        }
        .accessibilityHidden(true)
    }
}
