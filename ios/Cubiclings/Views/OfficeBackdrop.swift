import SwiftUI

/// The office behind the desks: a wall with windows whose sky follows the local hour, a clock,
/// a plant, and a plank floor. Drawn on a coarse pixel grid so it matches the sprites.
struct OfficeBackdrop: View {
    /// Height of the wall band, in points.
    static let wallHeight: CGFloat = 64
    /// Company tier, 0–4 (`store.company.index`). The moving-day animation draws the old and the new office.
    var company: Int = 0
    var hour: Int = OfficeBackdrop.currentHour()

    /// `-hour N` on launch pins the sky for screenshots.
    static func currentHour() -> Int {
        let args = ProcessInfo.processInfo.arguments
        if let i = args.firstIndex(of: "-hour"), i + 1 < args.count, let h = Int(args[i + 1]) { return h % 24 }
        return Calendar.current.component(.hour, from: Date())
    }

    private struct Sky { let top: Color; let bottom: Color; let night: Bool }

    private var sky: Sky {
        switch hour {
        case 6..<8: return Sky(top: rgb(0.98, 0.72, 0.55), bottom: rgb(0.99, 0.88, 0.70), night: false)
        case 8..<17: return Sky(top: rgb(0.47, 0.75, 0.95), bottom: rgb(0.74, 0.89, 0.98), night: false)
        case 17..<20: return Sky(top: rgb(0.55, 0.40, 0.70), bottom: rgb(0.98, 0.62, 0.45), night: false)
        default: return Sky(top: rgb(0.10, 0.12, 0.28), bottom: rgb(0.20, 0.22, 0.42), night: true)
        }
    }

    private func rgb(_ r: Double, _ g: Double, _ b: Double) -> Color { Color(red: r, green: g, blue: b) }

    var body: some View {
        Canvas { ctx, size in
            let px: CGFloat = 4
            func rect(_ x: CGFloat, _ y: CGFloat, _ w: CGFloat, _ h: CGFloat, _ c: Color) {
                ctx.fill(Path(CGRect(x: x, y: y, width: w, height: h)), with: .color(c))
            }
            let wallH = Self.wallHeight
            let wall = rgb(0.93, 0.87, 0.76)
            let trim = rgb(0.80, 0.70, 0.56)

            // Wall and skirting.
            rect(0, 0, size.width, wallH, wall)
            for x in stride(from: 0, to: size.width, by: px * 6) {
                rect(x, 0, 1, wallH - px * 2, trim.opacity(0.25))
            }
            rect(0, wallH - px * 2, size.width, px * 2, trim)

            // Windows.
            let winW = px * 18, winH = px * 9, winY = px * 2
            let s = sky
            for (n, cx) in [size.width * 0.22, size.width * 0.58].enumerated() {
                let x = (cx - winW / 2).rounded(.down)
                rect(x - px, winY - px, winW + px * 2, winH + px * 2, trim)
                rect(x, winY, winW, winH / 2, s.top)
                rect(x, winY + winH / 2, winW, winH / 2, s.bottom)
                if s.night {
                    for (dx, dy) in [(3, 1), (11, 2), (15, 5), (6, 6)] {
                        rect(x + CGFloat(dx + n) * px, winY + CGFloat(dy) * px, px, px, .white.opacity(0.85))
                    }
                    if n == 1 { rect(x + px * 13, winY + px, px * 2, px * 2, rgb(0.98, 0.94, 0.75)) }
                } else {
                    // A cloud and distant rooftops.
                    rect(x + px * CGFloat(3 + n * 6), winY + px * 2, px * 4, px, .white.opacity(0.9))
                    rect(x + px * CGFloat(4 + n * 6), winY + px, px * 2, px, .white.opacity(0.9))
                }
                let roofs = s.night ? rgb(0.08, 0.09, 0.18) : rgb(0.55, 0.60, 0.70)
                for (i, h) in [3, 5, 2, 4, 6, 3].enumerated() {
                    rect(x + CGFloat(i * 3) * px, winY + winH - CGFloat(h) * px, px * 3, CGFloat(h) * px, roofs)
                    if s.night && h > 3 { rect(x + CGFloat(i * 3 + 1) * px, winY + winH - CGFloat(h - 1) * px, px, px, rgb(1, 0.85, 0.4)) }
                }
                rect(x + winW / 2 - px / 2, winY, px, winH, trim)  // mullion
            }

            // Wall clock showing the real hour.
            let clockX = size.width * 0.86, clockY = px * 5, r = px * 3
            ctx.fill(Path(ellipseIn: CGRect(x: clockX - r - px, y: clockY - r - px, width: (r + px) * 2, height: (r + px) * 2)),
                     with: .color(trim))
            ctx.fill(Path(ellipseIn: CGRect(x: clockX - r, y: clockY - r, width: r * 2, height: r * 2)), with: .color(.white))
            let angle = Double(hour % 12) / 12 * 2 * .pi - .pi / 2
            var hand = Path()
            hand.move(to: CGPoint(x: clockX, y: clockY))
            hand.addLine(to: CGPoint(x: clockX + cos(angle) * r * 0.6, y: clockY + sin(angle) * r * 0.6))
            hand.move(to: CGPoint(x: clockX, y: clockY))
            hand.addLine(to: CGPoint(x: clockX, y: clockY - r * 0.85))
            ctx.stroke(hand, with: .color(Theme.ink), lineWidth: 1.5)

            // Plant in the corner.
            let pX = size.width - px * 7, pY = wallH - px * 2
            rect(pX, pY - px * 4, px * 4, px * 4, rgb(0.76, 0.42, 0.30))
            for (dx, dy, w) in [(1, 9, 2), (0, 8, 1), (3, 8, 1), (-1, 7, 2), (3, 7, 2), (1, 6, 2), (0, 5, 4)] {
                rect(pX + CGFloat(dx) * px, pY - CGFloat(dy) * px, CGFloat(w) * px, px, rgb(0.36, 0.62, 0.36))
            }

            // Plank floor.
            let floorA = rgb(0.88, 0.80, 0.68), floorB = rgb(0.85, 0.76, 0.63)
            var row = 0
            for y in stride(from: wallH, to: size.height, by: px * 5) {
                rect(0, y, size.width, px * 5, row % 2 == 0 ? floorA : floorB)
                let offset = CGFloat(row % 3) * px * 9
                for x in stride(from: offset, to: size.width, by: px * 26) { rect(x, y, 1, px * 5, trim.opacity(0.5)) }
                row += 1
            }
        }
        .accessibilityHidden(true)
    }
}
