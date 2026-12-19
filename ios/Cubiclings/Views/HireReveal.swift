import SwiftUI

/// The gacha moment after a hire: the screen dims, rays spin behind the new coworker, confetti falls and a
/// crooked banner shouts the rarity. It plays for a couple of seconds and never takes a tap, so the
/// screen underneath stays usable.
struct HireReveal: View {
    @EnvironmentObject private var store: OfficeStore
    @Environment(\.skin) private var skin
    @Environment(\.accessibilityReduceMotion) private var reduceMotion
    @State private var showing: Coworker?
    @State private var shown = false

    static let duration: TimeInterval = 2.4

    var body: some View {
        ZStack {
            if let who = showing {
                card(who)
                    .transition(.opacity)
            }
        }
        .allowsHitTesting(false)
        .accessibilityHidden(true)
        .onChange(of: store.lastHireStamp) { _, _ in
            guard let who = store.lastHired, store.lastHire == .hired || store.lastHire == .rehired else { return }
            withAnimation(.easeOut(duration: 0.2)) { showing = who }
            shown = false
            withAnimation(.spring(duration: 0.45, bounce: 0.45)) { shown = true }
            DispatchQueue.main.asyncAfter(deadline: .now() + Self.duration) {
                if showing == who { withAnimation(.easeIn(duration: 0.3)) { showing = nil } }
            }
        }
    }

    private func card(_ who: Coworker) -> some View {
        let p = skin.palette
        let tint = Theme.rarity(who.rarity)
        return ZStack {
            p.ink.opacity(0.7).ignoresSafeArea()
            if !reduceMotion {
                TimelineView(.animation) { context in
                    Rays(color: tint == Theme.rarity(.n) ? p.gold : tint)
                        .rotationEffect(.degrees(context.date.timeIntervalSinceReferenceDate * 20))
                }
                .frame(width: 900, height: 900)
                .frame(width: 0, height: 0)  // draw past the screen without making the overlay 900 points wide
                Confetti(seed: Int(store.lastHireStamp))
            }
            VStack(spacing: 8) {
                SpriteView(coworker: who, frame: .celebrate, size: 150)
                Text(who.name).skinFont(24, relativeTo: .title2)
                Text(verbatim: "\(who.job) · \(who.style.label)")
                    .skinFont(13, relativeTo: .caption).foregroundStyle(p.muted)
                Text(verbatim: "\u{201C}\(who.hireLine)\u{201D}")
                    .skinFont(14, relativeTo: .callout)
                    .multilineTextAlignment(.center)
                    .padding(10)
                    .frame(maxWidth: .infinity)
                    .background(RoundedRectangle(cornerRadius: 8).fill(skin.theme.panel.isWindow || skin.theme.button == .chunky ? Color.white : p.card))
                    .overlay(RoundedRectangle(cornerRadius: 8)
                        .strokeBorder(p.ink, style: StrokeStyle(lineWidth: 2.5, dash: [6, 4])))
            }
            .padding(.horizontal, 16)
            .padding(.top, 34)
            .padding(.bottom, 18)
            .skinPanel(title: skin.theme.panel.isWindow ? L.t("Onboarding wizard") : nil, icon: "🎉", padding: 0)
            .overlay(alignment: .top) {
                Text(verbatim: "\(who.rarity.label) · \(Memes.reveal(who.rarity))")
                    .skinFont(24, relativeTo: .title2)
                    .foregroundStyle(.white)
                    .shadow(color: p.ink, radius: 0, x: 2, y: 2)
                    .frame(maxWidth: .infinity)
                    .padding(.vertical, 6)
                    .background(who.rarity == .n ? p.cta : tint)
                    .overlay(Rectangle().strokeBorder(p.ink, lineWidth: 3))
                    .background(Rectangle().fill(p.ink).offset(x: 4, y: 4))
                    .padding(.horizontal, -14)
                    .rotationEffect(.degrees(-4))
                    .offset(y: -22)
            }
            .padding(.horizontal, 40)
            .scaleEffect(shown ? 1 : 0.6)
        }
        .foregroundStyle(p.ink)
    }
}

/// Sun rays behind the reveal card, fading out from the centre.
private struct Rays: View {
    let color: Color

    var body: some View {
        Canvas { ctx, size in
            let c = CGPoint(x: size.width / 2, y: size.height / 2)
            let r = size.width / 2
            for i in 0..<18 {
                let a0 = Double(i) * .pi * 2 / 18
                let a1 = a0 + .pi * 2 / 18 * 0.42
                var path = Path()
                path.move(to: c)
                path.addLine(to: CGPoint(x: c.x + r * cos(a0), y: c.y + r * sin(a0)))
                path.addLine(to: CGPoint(x: c.x + r * cos(a1), y: c.y + r * sin(a1)))
                path.closeSubpath()
                ctx.fill(path, with: .color(color.opacity(0.55)))
            }
        }
        .mask(RadialGradient(colors: [.black, .clear], center: .center, startRadius: 40, endRadius: 330))
    }
}

/// Square pixel confetti drifting down.
private struct Confetti: View {
    let seed: Int
    private static let colors: [Color] = [Color(hex: 0xFF4D3D), Color(hex: 0xFFD23F), Color(hex: 0x3A7BFF),
                                          Color(hex: 0x1A9B4B), Color(hex: 0xA45BFF), .white]
    @State private var start = Date()

    var body: some View {
        TimelineView(.animation) { context in
            Canvas { ctx, size in
                let t = context.date.timeIntervalSince(start)
                var rng = SplitMix(seed: UInt64(truncatingIfNeeded: seed) &+ 0x9E37)
                for i in 0..<60 {
                    let x = Double(rng.next() % 1000) / 1000 * size.width
                    let speed = 120 + Double(rng.next() % 160)
                    let y0 = -Double(rng.next() % 400)
                    let sway = sin(t * 3 + Double(i)) * 10
                    let s = 5 + Double(rng.next() % 6)
                    let y = y0 + t * speed
                    guard y < size.height + 10 else { continue }
                    let rect = CGRect(x: x + sway, y: y, width: s, height: s * 0.7)
                    ctx.fill(Path(rect), with: .color(Self.colors[i % Self.colors.count]))
                }
            }
        }
        .ignoresSafeArea()
    }
}

/// A tiny deterministic random generator, so each reveal's confetti is laid out once.
private struct SplitMix {
    var state: UInt64
    init(seed: UInt64) { state = seed }
    mutating func next() -> UInt64 {
        state &+= 0x9E37_79B9_7F4A_7C15
        var z = state
        z = (z ^ (z >> 30)) &* 0xBF58_476D_1CE4_E5B9
        z = (z ^ (z >> 27)) &* 0x94D0_49BB_1331_11EB
        return z ^ (z >> 31)
    }
}
