import SwiftUI

/// The five offices of PRD 4.4, one per company tier, in the order of `Company.index`.
enum OfficeTier: Int, CaseIterable {
    /// Garage workshop: cinder blocks, one small window over the rooftops, a pegboard and boxes.
    case workshop
    /// Startup in a shared space: exposed brick, a steel-framed loft window, neon and a cork board.
    case startup
    /// Big tech: a glass curtain wall onto the towers, brand-coloured trim, beanbag and a tall plant.
    case bigTech
    /// Listed company: walnut panels, tall windows high above the skyline, a stock chart on the wall.
    case listed
    /// Your own company: a penthouse above the clouds with columns, a chandelier and a trophy.
    case penthouse

    /// The tier for a company index; out-of-range indices clamp to the nearest tier.
    init(company: Int) {
        self = OfficeTier(rawValue: min(max(company, 0), OfficeTier.allCases.count - 1)) ?? .workshop
    }
}

/// The office behind the desks. Each company tier has its own room (wall, window view and furniture);
/// in every room the sky follows the local hour and a wall clock shows the real hour. Drawn on a
/// coarse pixel grid so it matches the sprites.
///
/// Every tier has the same `wallHeight`, so two backdrops can be stacked and cross-faded, e.g. the
/// job-hop move: `OfficeBackdrop(company: old)` under `OfficeBackdrop(company: new)`.
struct OfficeBackdrop: View {
    /// Height of the wall band, in points (the same for every tier).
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

    var tier: OfficeTier { OfficeTier(company: company) }

    var body: some View {
        Canvas { ctx, size in
            let room = OfficeRoom(ctx: ctx, size: size, hour: hour)
            switch tier {
            case .workshop: room.drawWorkshop()
            case .startup: room.drawStartup()
            case .bigTech: room.drawBigTech()
            case .listed: room.drawListed()
            case .penthouse: room.drawPenthouse()
            }
        }
        .accessibilityHidden(true)
    }
}

// MARK: - Drawing

/// What a window looks out on.
private enum Outlook {
    /// Low rooftops (the workshop).
    case houses
    /// A mid-rise street seen from a few floors up.
    case city
    /// Office towers right across the road.
    case towers
    /// The tops of skyscrapers, seen from high above.
    case skyline
    /// A sea of clouds, with a few spires poking through.
    case clouds
}

private func rgb(_ r: Double, _ g: Double, _ b: Double) -> Color { Color(red: r, green: g, blue: b) }

/// A small deterministic hash, so lit windows and stars stay put between redraws.
private func noise(_ a: Int, _ b: Int) -> Int {
    var x = UInt32(truncatingIfNeeded: (a &* 73_856_093) ^ (b &* 19_349_663) ^ 0x2545_F491)
    x ^= x >> 13
    x = x &* 0x5BD1_E995
    x ^= x >> 15
    return Int(x % 1000)
}

private struct OfficeRoom {
    var ctx: GraphicsContext
    let size: CGSize
    let hour: Int
    /// One art pixel, in points.
    let px: CGFloat = 4

    var wallH: CGFloat { OfficeBackdrop.wallHeight }
    var width: CGFloat { size.width }
    /// Top of the skirting board, where the wall meets the floor.
    var skirtY: CGFloat { wallH - px * 2 }
    /// Small widgets skip the secondary furniture so the room doesn't get crowded.
    var roomy: Bool { size.width >= 240 }

    // MARK: Sky

    private struct Sky {
        let top: Color, mid: Color, bottom: Color, cloud: Color
        let night: Bool
    }

    private var sky: Sky {
        switch hour {
        case 6..<8:
            return Sky(top: rgb(0.98, 0.72, 0.55), mid: rgb(0.99, 0.80, 0.62), bottom: rgb(0.99, 0.88, 0.70),
                       cloud: rgb(1.00, 0.92, 0.86), night: false)
        case 8..<17:
            return Sky(top: rgb(0.47, 0.75, 0.95), mid: rgb(0.60, 0.82, 0.97), bottom: rgb(0.74, 0.89, 0.98),
                       cloud: rgb(0.98, 0.99, 1.00), night: false)
        case 17..<20:
            return Sky(top: rgb(0.55, 0.40, 0.70), mid: rgb(0.77, 0.51, 0.57), bottom: rgb(0.98, 0.62, 0.45),
                       cloud: rgb(0.99, 0.80, 0.72), night: false)
        default:
            return Sky(top: rgb(0.10, 0.12, 0.28), mid: rgb(0.15, 0.17, 0.35), bottom: rgb(0.20, 0.22, 0.42),
                       cloud: rgb(0.30, 0.32, 0.50), night: true)
        }
    }

    private var lamp: Color { rgb(1.00, 0.85, 0.40) }

    // MARK: Primitives

    func rect(_ x: CGFloat, _ y: CGFloat, _ w: CGFloat, _ h: CGFloat, _ c: Color) {
        ctx.fill(Path(CGRect(x: x, y: y, width: w, height: h)), with: .color(c))
    }

    func rect(_ r: CGRect, _ c: Color) {
        ctx.fill(Path(r), with: .color(c))
    }

    /// Snaps a length to whole art pixels.
    func snap(_ v: CGFloat) -> CGFloat { (v / px).rounded(.down) * px }

    /// A rectangle `w`×`h` art pixels whose centre is at `cx` points, `y` art pixels from the top.
    func box(cx: CGFloat, y: CGFloat, w: CGFloat, h: CGFloat) -> CGRect {
        CGRect(x: snap(cx - w * px / 2), y: y * px, width: w * px, height: h * px)
    }

    // MARK: Windows and views

    /// The sky and outlook inside `r` (clipped to it).
    func view(_ r: CGRect, _ outlook: Outlook, seed: Int, moon: Bool = false) {
        var inside = self
        inside.ctx.clip(to: Path(r))
        inside.paintView(r, outlook, seed: seed, moon: moon)
    }

    private func paintView(_ r: CGRect, _ outlook: Outlook, seed: Int, moon: Bool) {
        let s = sky
        let band = snap(r.height / 3)
        rect(r.minX, r.minY, r.width, band, s.top)
        rect(r.minX, r.minY + band, r.width, band, s.mid)
        rect(r.minX, r.minY + band * 2, r.width, r.height - band * 2, s.bottom)

        let cols = max(1, Int(r.width / px))
        if s.night {
            for i in 0..<max(2, cols / 4) {
                let n = noise(i, seed)
                let sx = r.minX + CGFloat(n % cols) * px
                let sy = r.minY + CGFloat((n / 7) % max(1, Int(r.height / px / 2))) * px
                rect(sx, sy, px, px, .white.opacity(0.85))
            }
            if moon { rect(snap(r.minX + r.width * 0.72), r.minY + px, px * 2, px * 2, rgb(0.98, 0.94, 0.75)) }
        } else if outlook != .clouds {
            // A drifting cloud or two.
            for i in 0..<max(1, cols / 14) {
                let cx = r.minX + CGFloat((noise(i, seed + 1) % cols)) * px
                let cy = r.minY + px * CGFloat(1 + i % 2)
                rect(cx, cy + px, px * 4, px, s.cloud.opacity(0.9))
                rect(cx + px, cy, px * 2, px, s.cloud.opacity(0.9))
            }
        }

        switch outlook {
        case .houses:
            buildings(r, heights: [0.33, 0.55, 0.22, 0.44, 0.66, 0.33], width: px * 3,
                      color: s.night ? rgb(0.08, 0.09, 0.18) : rgb(0.55, 0.60, 0.70), seed: seed, gridded: false)
        case .city:
            buildings(r, heights: [0.30, 0.50, 0.40, 0.62, 0.35, 0.55], width: px * 3,
                      color: s.night ? rgb(0.14, 0.15, 0.28) : rgb(0.68, 0.74, 0.84), seed: seed + 3, gridded: false)
            buildings(r, heights: [0.45, 0.75, 0.35, 0.60, 0.90, 0.50, 0.70, 0.40], width: px * 4,
                      color: s.night ? rgb(0.07, 0.08, 0.17) : rgb(0.50, 0.56, 0.68), seed: seed, gridded: true)
        case .towers:
            buildings(r, heights: [0.50, 0.70, 0.45, 0.80, 0.60], width: px * 4,
                      color: s.night ? rgb(0.14, 0.15, 0.28) : rgb(0.66, 0.74, 0.86), seed: seed + 5, gridded: false)
            buildings(r, heights: [0.55, 0.85, 0.40, 0.95, 0.65, 0.50, 0.80, 0.45, 0.70], width: px * 5,
                      color: s.night ? rgb(0.07, 0.08, 0.17) : rgb(0.44, 0.54, 0.70), seed: seed, gridded: true)
        case .skyline:
            // Far-off city as a low haze, then a few skyscraper tops with spires.
            buildings(r, heights: [0.18, 0.26, 0.14, 0.22, 0.30, 0.16], width: px * 2,
                      color: s.night ? rgb(0.16, 0.17, 0.31) : rgb(0.70, 0.76, 0.86), seed: seed + 7, gridded: false)
            let tops: [CGFloat] = [0.25, 0.62, 0.30, 0.45, 0.78, 0.35, 0.52]
            let dark = s.night ? rgb(0.06, 0.07, 0.15) : rgb(0.42, 0.48, 0.62)
            buildings(r, heights: tops, width: px * 4, color: dark, seed: seed, gridded: true, gap: px * 3)
            var bx = r.minX
            var i = 0
            while bx < r.maxX {
                let frac = tops[i % tops.count]
                if frac >= 0.6 {
                    let top = r.maxY - snap(r.height * frac)
                    rect(bx + px * 1.5, top - px * 2, px, px * 2, dark)
                    if s.night { rect(bx + px * 1.5, top - px * 3, px, px, rgb(1.0, 0.30, 0.25)) }
                }
                bx += px * 7
                i += 1
            }
        case .clouds:
            if !s.night { rect(snap(r.minX + r.width * 0.78), r.minY + px * 2, px * 3, px * 3, rgb(1.0, 0.93, 0.62)) }
            // Spires of the tallest towers poke through the clouds.
            let spire = s.night ? rgb(0.08, 0.09, 0.20) : rgb(0.52, 0.58, 0.72)
            for (n, fx) in [0.18, 0.46, 0.83].enumerated() {
                let x = snap(r.minX + r.width * CGFloat(fx))
                let h = px * CGFloat(4 + n % 2 * 2)
                let base = r.maxY - snap(r.height * 0.3)
                rect(x, base - h, px * 2, h, spire)
                rect(x + px / 2, base - h - px * 2, px, px * 2, spire)
                if s.night { rect(x + px / 2, base - h - px * 3, px, px, rgb(1.0, 0.30, 0.25)) }
            }
            // The cloud sea, with a bumpy top.
            let seaTop = r.maxY - snap(r.height * 0.3)
            rect(r.minX, seaTop, r.width, r.maxY - seaTop, s.cloud)
            let bumps: [CGFloat] = [1, 2, 1, 3, 2, 1, 2]
            var x = r.minX
            var k = 0
            while x < r.maxX {
                let h = bumps[(k + seed) % bumps.count] * px
                rect(x, seaTop - h, px * 4, h, s.cloud)
                x += px * 5
                k += 1
            }
            rect(r.minX, seaTop + px * 2, r.width, px, .white.opacity(s.night ? 0.08 : 0.35))
        }
    }

    /// A row of buildings standing on the bottom of `r`; `heights` are fractions of its height.
    private func buildings(_ r: CGRect, heights: [CGFloat], width bw: CGFloat, color: Color, seed: Int,
                           gridded: Bool, gap: CGFloat = 0) {
        let night = sky.night
        var bx = r.minX - CGFloat(seed % 3) * px
        var i = 0
        while bx < r.maxX {
            let bh = max(px, snap(r.height * heights[(i + seed) % heights.count]))
            let top = r.maxY - bh
            rect(bx, top, bw, bh, color)
            if night || gridded {
                var wy = top + px
                while wy < r.maxY - px {
                    var wx = bx + px
                    while wx < bx + bw - px / 2 {
                        if night {
                            if noise(Int(wx), Int(wy) + seed) % 3 == 0 { rect(wx, wy, px, px, lamp) }
                        } else {
                            rect(wx, wy, px, px, .white.opacity(0.22))
                        }
                        wx += px * 2
                    }
                    wy += px * 2
                }
            }
            bx += bw + gap
            i += 1
        }
    }

    /// A window: frame, the view, and optional mullions (vertical every `pane` points, and a transom).
    func window(_ r: CGRect, _ outlook: Outlook, seed: Int, frame: Color, border: CGFloat? = nil,
                pane: CGFloat? = nil, transom: Bool = false, moon: Bool = false) {
        let b = border ?? px
        rect(r.insetBy(dx: -b, dy: -b), frame)
        view(r, outlook, seed: seed, moon: moon)
        if let pane {
            var x = r.minX + pane
            while x < r.maxX - px {
                rect(x - 1, r.minY, 2, r.height, frame)
                x += pane
            }
        }
        if transom { rect(r.minX, r.midY - 1, r.width, 2, frame) }
    }

    // MARK: Shared furniture

    /// The wall clock showing the real hour.
    func clock(cx: CGFloat, cy: CGFloat, rim: Color, face: Color = .white) {
        let r = px * 3
        ctx.fill(Path(ellipseIn: CGRect(x: cx - r - px, y: cy - r - px, width: (r + px) * 2, height: (r + px) * 2)),
                 with: .color(rim))
        ctx.fill(Path(ellipseIn: CGRect(x: cx - r, y: cy - r, width: r * 2, height: r * 2)), with: .color(face))
        let angle = Double(hour % 12) / 12 * 2 * .pi - .pi / 2
        var hand = Path()
        hand.move(to: CGPoint(x: cx, y: cy))
        hand.addLine(to: CGPoint(x: cx + cos(angle) * r * 0.6, y: cy + sin(angle) * r * 0.6))
        hand.move(to: CGPoint(x: cx, y: cy))
        hand.addLine(to: CGPoint(x: cx, y: cy - r * 0.85))
        ctx.stroke(hand, with: .color(Theme.ink), lineWidth: 1.5)
    }

    /// The clock in its usual spot, top right.
    func wallClock(rim: Color, face: Color = .white) {
        clock(cx: snap(width * 0.86), cy: px * 5, rim: rim, face: face)
    }

    /// A potted plant standing on the floor line with its left edge at `x`.
    func plant(x: CGFloat, pot: Color, leaf: Color = rgb(0.36, 0.62, 0.36)) {
        let y = wallH - px * 2
        rect(x, y - px * 4, px * 4, px * 4, pot)
        for (dx, dy, w) in [(1, 9, 2), (0, 8, 1), (3, 8, 1), (-1, 7, 2), (3, 7, 2), (1, 6, 2), (0, 5, 4)] {
            rect(x + CGFloat(dx) * px, y - CGFloat(dy) * px, CGFloat(w) * px, px, leaf)
        }
    }

    /// Hangs a lamp from the ceiling at `cx`; it glows after dark.
    func pendant(cx: CGFloat, cord: CGFloat, shade: Color) {
        let x = snap(cx)
        rect(x + px - 0.5, 0, 1, cord * px, rgb(0.20, 0.20, 0.22))
        rect(x + px / 2, cord * px, px, px, shade)
        rect(x - px / 2, cord * px + px, px * 3, px, shade)
        if sky.night {
            ctx.fill(Path(ellipseIn: CGRect(x: x - px * 4, y: cord * px + px, width: px * 10, height: px * 7)),
                     with: .color(lamp.opacity(0.18)))
        }
        rect(x + px / 2, cord * px + px * 2, px, px / 2, lamp)
    }

    // MARK: Floors

    /// Wooden planks: rows `rowH` art pixels high, joints every `plank` art pixels.
    func planks(_ a: Color, _ b: Color, joint: Color, rowH: CGFloat = 5, plank: CGFloat = 26) {
        var row = 0
        for y in stride(from: wallH, to: size.height, by: px * rowH) {
            rect(0, y, width, px * rowH, row % 2 == 0 ? a : b)
            let offset = CGFloat(row % 3) * px * (plank / 3).rounded()
            for x in stride(from: offset, to: width, by: px * plank) { rect(x, y, 1, px * rowH, joint) }
            row += 1
        }
    }

    /// Square tiles `tile` art pixels wide in a checkerboard, with grout lines.
    func tiles(_ a: Color, _ b: Color, grout: Color, tile: CGFloat, veins: Color? = nil) {
        let t = px * tile
        var row = 0
        for y in stride(from: wallH, to: size.height, by: t) {
            var col = 0
            for x in stride(from: 0, to: width, by: t) {
                rect(x, y, t, t, (row + col) % 2 == 0 ? a : b)
                if let veins, noise(row, col) % 2 == 0 {
                    // A thin diagonal vein across the slab.
                    for k in 0..<Int(tile / 2) {
                        rect(x + CGFloat(k) * px * 2, y + t - CGFloat(k + 1) * px * 2, px * 2, 1, veins)
                    }
                }
                rect(x, y, 1, t, grout)
                col += 1
            }
            rect(0, y, width, 1, grout)
            row += 1
        }
    }

    /// Herringbone-style parquet: short blocks stepped one block-half per row.
    func parquet(_ a: Color, _ b: Color, joint: Color) {
        let rowH = px * 2, block = px * 4
        var row = 0
        for y in stride(from: wallH, to: size.height, by: rowH) {
            let shift = CGFloat(row % 4) * px
            var x = -block * 2 + shift
            var k = 0
            while x < width {
                rect(x, y, block, rowH, k % 2 == 0 ? a : b)
                rect(x, y, 1, rowH, joint)
                x += block
                k += 1
            }
            rect(0, y + rowH - 1, width, 1, joint.opacity(0.4))
            row += 1
        }
    }

    // MARK: - 1 · Garage workshop

    func drawWorkshop() {
        let wall = rgb(0.74, 0.74, 0.71), mortar = rgb(0.62, 0.62, 0.60)
        let frame = rgb(0.45, 0.47, 0.50)

        // Cinder-block wall.
        rect(0, 0, width, wallH, wall)
        var row = 0
        for y in stride(from: 0, to: skirtY, by: px * 4) {
            rect(0, y, width, 1, mortar)
            let offset: CGFloat = row % 2 == 0 ? 0 : px * 4
            for x in stride(from: offset, to: width, by: px * 8) { rect(x, y, 1, min(px * 4, skirtY - y), mortar) }
            row += 1
        }
        // Hazard-stripe kerb.
        rect(0, skirtY, width, px * 2, rgb(0.20, 0.19, 0.18))
        for x in stride(from: 0, to: width, by: px * 4) { rect(x, skirtY, px * 2, px * 2, rgb(0.98, 0.80, 0.20)) }

        // One small window over the neighbours' roofs.
        window(box(cx: width * 0.24, y: 3, w: 14, h: 8), .houses, seed: 1, frame: frame, pane: px * 7, transom: true,
               moon: true)

        // A bare bulb on a cord.
        let bulbX = snap(width * 0.43)
        rect(bulbX + px / 2 - 0.5, 0, 1, px * 5, rgb(0.20, 0.20, 0.22))
        rect(bulbX, px * 5, px, px, rgb(0.35, 0.35, 0.36))
        if sky.night {
            ctx.fill(Path(ellipseIn: CGRect(x: bulbX - px * 5, y: px * 2, width: px * 11, height: px * 11)),
                     with: .color(lamp.opacity(0.22)))
        }
        rect(bulbX - px / 2, px * 6, px * 2, px * 2, rgb(1.0, 0.93, 0.60))

        if roomy {
            // Pegboard with tools.
            let board = box(cx: width * 0.62, y: 3, w: 16, h: 8)
            rect(board.insetBy(dx: -1, dy: -1), rgb(0.55, 0.42, 0.28))
            rect(board, rgb(0.80, 0.64, 0.44))
            for y in stride(from: board.minY + px, to: board.maxY, by: px * 2) {
                for x in stride(from: board.minX + px, to: board.maxX, by: px * 2) {
                    rect(x + 1, y + 1, 2, 2, rgb(0.60, 0.46, 0.31))
                }
            }
            let steel = rgb(0.55, 0.58, 0.62), handle = rgb(0.45, 0.30, 0.20)
            let bx = board.minX, by = board.minY
            // Hammer.
            rect(bx + px * 2, by + px, px * 4, px, steel)
            rect(bx + px * 3, by + px * 2, px, px * 5, handle)
            // Wrench.
            rect(bx + px * 7, by + px, px * 3, px, steel)
            rect(bx + px * 8, by + px * 2, px, px * 5, steel)
            // Screwdriver.
            rect(bx + px * 12, by + px, px, px * 3, rgb(0.90, 0.30, 0.25))
            rect(bx + px * 12, by + px * 4, px, px * 3, steel)
            // Tape measure.
            rect(bx + px * 14, by + px * 2, px, px * 2, rgb(0.98, 0.80, 0.20))
        }

        wallClock(rim: frame)

        // Cardboard boxes in the corner.
        let boxX = width - px * 10
        let cardboard = rgb(0.80, 0.62, 0.40), tape = rgb(0.92, 0.84, 0.64)
        rect(boxX, wallH - px * 5, px * 7, px * 5, cardboard)
        rect(boxX, wallH - px * 5, px * 7, 1, rgb(0.62, 0.46, 0.28))
        rect(boxX + px * 3, wallH - px * 5, px, px * 5, tape)
        rect(boxX + px, wallH - px * 8, px * 5, px * 3, rgb(0.76, 0.58, 0.37))
        rect(boxX + px * 3, wallH - px * 8, px, px * 3, tape)

        // Concrete floor with slab seams and an oil stain.
        tiles(rgb(0.70, 0.70, 0.68), rgb(0.68, 0.68, 0.66), grout: rgb(0.58, 0.58, 0.56), tile: 12)
        ctx.fill(Path(ellipseIn: CGRect(x: width * 0.68, y: wallH + px * 6, width: px * 9, height: px * 3)),
                 with: .color(rgb(0.25, 0.25, 0.28).opacity(0.15)))
    }

    // MARK: - 2 · Startup (shared office space)

    func drawStartup() {
        let brick = rgb(0.70, 0.38, 0.30), brickDark = rgb(0.62, 0.33, 0.26), brickLight = rgb(0.76, 0.44, 0.34)
        let mortar = rgb(0.86, 0.74, 0.66)
        let steel = rgb(0.18, 0.18, 0.20)

        // Exposed brick.
        rect(0, 0, width, wallH, mortar)
        var row = 0
        for y in stride(from: 0, to: skirtY, by: px * 2) {
            let offset: CGFloat = row % 2 == 0 ? 0 : -px * 2
            var col = 0
            for x in stride(from: offset, to: width, by: px * 4) {
                let n = noise(row, col)
                let c = n % 5 == 0 ? brickDark : (n % 7 == 0 ? brickLight : brick)
                rect(x + 1, y + 1, px * 4 - 1, min(px * 2, skirtY - y) - 1, c)
                col += 1
            }
            row += 1
        }
        rect(0, skirtY, width, px * 2, rgb(0.25, 0.24, 0.26))

        // Steel-framed loft window.
        window(box(cx: width * 0.27, y: 2, w: 24, h: 10), .city, seed: 2, frame: steel, pane: px * 6, transom: true,
               moon: true)

        pendant(cx: width * 0.47, cord: 3, shade: steel)

        if roomy {
            // Neon lightning bolt.
            let neon = rgb(1.0, 0.42, 0.68)
            let nx = snap(width * 0.58), ny = px * 3
            ctx.fill(Path(roundedRect: CGRect(x: nx - px * 2, y: ny - px, width: px * 8, height: px * 10), cornerRadius: px * 2),
                     with: .color(neon.opacity(sky.night ? 0.28 : 0.14)))
            for (dx, dy) in [(2, 0), (3, 0), (1, 1), (2, 1), (0, 2), (1, 2), (0, 3), (1, 3), (2, 3), (3, 3),
                             (2, 4), (3, 4), (1, 5), (2, 5), (1, 6), (0, 7)] {
                rect(nx + CGFloat(dx) * px, ny + CGFloat(dy) * px, px, px, neon)
            }

            // Cork board with sticky notes.
            let cork = box(cx: width * 0.73, y: 3, w: 10, h: 7)
            rect(cork.insetBy(dx: -px / 2, dy: -px / 2), rgb(0.55, 0.40, 0.28))
            rect(cork, rgb(0.82, 0.64, 0.44))
            let notes = [rgb(0.99, 0.88, 0.40), rgb(0.99, 0.62, 0.72), rgb(0.55, 0.78, 0.98), rgb(0.62, 0.88, 0.58)]
            for (i, (dx, dy)) in [(1, 1), (4, 1), (7, 2), (2, 4), (6, 4)].enumerated() {
                rect(cork.minX + CGFloat(dx) * px, cork.minY + CGFloat(dy) * px, px * 2, px * 2, notes[i % notes.count])
            }
        }

        wallClock(rim: steel)
        plant(x: width - px * 7, pot: rgb(0.30, 0.30, 0.32))

        // Light plank floor.
        planks(rgb(0.91, 0.83, 0.68), rgb(0.88, 0.79, 0.63), joint: rgb(0.76, 0.64, 0.48), rowH: 4, plank: 21)
    }

    // MARK: - 3 · Big tech (glass curtain wall)

    func drawBigTech() {
        let metal = rgb(0.80, 0.84, 0.88)

        // The whole wall is glass.
        view(CGRect(x: 0, y: 0, width: width, height: skirtY), .towers, seed: 3, moon: true)
        // Glare streaks on the glass.
        for fx in [0.12, 0.52, 0.80] {
            let x = width * CGFloat(fx)
            var streak = Path()
            streak.move(to: CGPoint(x: x, y: skirtY))
            streak.addLine(to: CGPoint(x: x + px * 3, y: skirtY))
            streak.addLine(to: CGPoint(x: x + px * 9, y: 0))
            streak.addLine(to: CGPoint(x: x + px * 6, y: 0))
            streak.closeSubpath()
            ctx.fill(streak, with: .color(.white.opacity(sky.night ? 0.05 : 0.14)))
        }
        // Frosted privacy band with dots.
        rect(0, px * 9, width, px, .white.opacity(0.35))
        for x in stride(from: px, to: width, by: px * 3) { rect(x, px * 9, px, px, .white.opacity(0.45)) }
        // Mullions and ceiling.
        rect(0, 0, width, px, metal)
        for x in stride(from: px * 11, to: width, by: px * 14) { rect(x, 0, px, skirtY, metal) }
        rect(0, px * 4, width, 2, metal)

        // Brand-coloured kickplate.
        let brand = [rgb(0.26, 0.52, 0.96), rgb(0.92, 0.30, 0.26), rgb(0.98, 0.74, 0.16), rgb(0.20, 0.66, 0.33)]
        var i = 0
        for x in stride(from: 0, to: width, by: px * 6) {
            rect(x, skirtY, px * 6, px * 2, brand[i % brand.count])
            i += 1
        }

        wallClock(rim: rgb(0.30, 0.32, 0.36))

        if roomy {
            // Beanbag.
            let bx = px * 3, by = wallH
            let bean = rgb(0.95, 0.45, 0.35)
            rect(bx + px * 2, by - px * 5, px * 4, px, bean)
            rect(bx + px, by - px * 4, px * 6, px, bean)
            rect(bx, by - px * 3, px * 8, px * 3, bean)
            rect(bx + px * 2, by - px * 4, px * 2, px, .white.opacity(0.35))
            rect(bx, by - px, px * 8, px, rgb(0.80, 0.33, 0.26))
        }

        // Tall fiddle-leaf fig.
        let fx = width - px * 7, base = wallH
        rect(fx, base - px * 3, px * 4, px * 3, rgb(0.95, 0.95, 0.95))
        rect(fx + px * 1.5, base - px * 9, px, px * 6, rgb(0.45, 0.32, 0.22))
        let leaf = rgb(0.24, 0.55, 0.30), leafLight = rgb(0.34, 0.66, 0.38)
        for (dx, dy, light) in [(0, 13, false), (2, 13, true), (-1, 11, true), (1, 11, false), (3, 11, false),
                                (0, 9, false), (2, 9, true), (-1, 7, false), (3, 7, true)] {
            rect(fx + CGFloat(dx) * px, base - CGFloat(dy) * px, px * 2, px * 2, light ? leafLight : leaf)
        }

        // Carpet tiles.
        tiles(rgb(0.80, 0.82, 0.86), rgb(0.76, 0.78, 0.83), grout: rgb(0.72, 0.74, 0.79), tile: 6)
    }

    // MARK: - 4 · Listed company (high-rise)

    func drawListed() {
        let walnut = rgb(0.40, 0.27, 0.19), groove = rgb(0.31, 0.21, 0.15)
        let gold = rgb(0.84, 0.68, 0.34)
        let frame = rgb(0.16, 0.14, 0.14)

        // Walnut panelling with a crown moulding.
        rect(0, 0, width, wallH, walnut)
        for x in stride(from: px * 5, to: width, by: px * 10) {
            rect(x, px * 2, 2, skirtY - px * 2, groove)
            rect(x + 2, px * 2, 1, skirtY - px * 2, rgb(0.48, 0.33, 0.24))
        }
        rect(0, 0, width, px, groove)
        rect(0, px, width, 2, gold)
        rect(0, skirtY, width, px * 2, groove)
        rect(0, skirtY, width, 2, gold)

        // Tall windows, high above the skyline.
        for (n, fx) in [0.22, 0.56].enumerated() {
            let r = box(cx: width * CGFloat(fx), y: 3, w: 18, h: 9)
            rect(r.insetBy(dx: -px - 2, dy: -px - 2), gold)
            window(r, .skyline, seed: 4 + n * 5, frame: frame, pane: px * 9, moon: n == 1)
        }

        if roomy {
            // Framed share-price chart, only ever going up.
            let chart = box(cx: width * 0.39, y: 4, w: 8, h: 6)
            rect(chart.insetBy(dx: -2, dy: -2), gold)
            rect(chart, rgb(0.10, 0.12, 0.14))
            let up = rgb(0.30, 0.90, 0.45)
            for (dx, dy) in [(0, 4), (1, 3), (2, 4), (3, 2), (4, 2), (5, 1), (6, 0), (7, 0)] {
                rect(chart.minX + CGFloat(dx) * px, chart.minY + CGFloat(dy) * px + px, px, px, up)
            }
        }

        wallClock(rim: gold, face: rgb(0.98, 0.96, 0.90))
        plant(x: width - px * 7, pot: rgb(0.20, 0.20, 0.22), leaf: rgb(0.26, 0.50, 0.30))

        // Marble floor.
        tiles(rgb(0.93, 0.92, 0.90), rgb(0.87, 0.86, 0.84), grout: rgb(0.78, 0.77, 0.75), tile: 10,
              veins: rgb(0.60, 0.60, 0.64).opacity(0.35))
    }

    // MARK: - 5 · Your own company (penthouse)

    func drawPenthouse() {
        let cream = rgb(0.95, 0.92, 0.86), creamDark = rgb(0.86, 0.81, 0.72)
        let gold = rgb(0.86, 0.70, 0.32)
        let mullion = rgb(0.18, 0.17, 0.18)

        // Floor-to-ceiling window above the clouds.
        let glass = CGRect(x: 0, y: px, width: width, height: skirtY - px)
        view(glass, .clouds, seed: 5, moon: true)
        rect(0, 0, width, px, cream)
        rect(0, px, width, 1, gold)
        for x in stride(from: px * 21, to: width - px * 6, by: px * 22) { rect(x, px, 2, skirtY - px, mullion) }

        // Columns at both ends.
        for x in [0, snap(width) - px * 4] {
            rect(x, 0, px * 4, skirtY, cream)
            rect(x + px * 3, 0, px, skirtY, creamDark)
            rect(x, 0, px * 4, px, gold)
            rect(x, skirtY - px, px * 4, px, gold)
        }
        rect(0, skirtY, width, px * 2, cream)
        rect(0, skirtY, width, 2, gold)

        // Chandelier.
        let cx = snap(width * 0.47)
        rect(cx + px * 1.5, 0, 1, px * 3, gold)
        rect(cx - px * 2, px * 3, px * 7, px, gold)
        for dx in [-2, 1, 4] {
            rect(cx + CGFloat(dx) * px, px * 4, px, px * 2, rgb(0.92, 0.95, 1.0))
            rect(cx + CGFloat(dx) * px, px * 6, px, px, sky.night ? lamp : gold)
        }
        if sky.night {
            ctx.fill(Path(ellipseIn: CGRect(x: cx - px * 5, y: px, width: px * 11, height: px * 9)),
                     with: .color(lamp.opacity(0.2)))
        }

        wallClock(rim: gold)

        if roomy {
            // Trophy on a plinth.
            let tx = snap(width * 0.70)
            rect(tx, wallH - px * 5, px * 5, px * 5, cream)
            rect(tx + px * 4, wallH - px * 5, px, px * 5, creamDark)
            rect(tx + px * 1.5, wallH - px * 6, px * 2, px, gold)
            rect(tx + px * 2, wallH - px * 7, px, px, gold)
            rect(tx + px, wallH - px * 10, px * 3, px * 3, gold)
            rect(tx, wallH - px * 10, px * 5, px, gold)
            rect(tx + px * 1.5, wallH - px * 9, px, px, .white.opacity(0.6))
        }

        // Palm in a gold pot.
        let pxL = px * 5, base = wallH
        rect(pxL, base - px * 3, px * 4, px * 3, gold)
        rect(pxL + px * 1.5, base - px * 8, px, px * 5, rgb(0.50, 0.38, 0.24))
        let frond = rgb(0.30, 0.60, 0.34)
        for (dx, dy, w) in [(-2, 9, 3), (2, 9, 3), (-3, 8, 2), (4, 8, 2), (0, 10, 4), (-1, 11, 2), (3, 11, 2)] {
            rect(pxL + CGFloat(dx) * px, base - CGFloat(dy) * px, CGFloat(w) * px, px, frond)
        }

        // Light oak parquet, pale enough that desk labels stay readable.
        parquet(rgb(0.91, 0.79, 0.62), rgb(0.87, 0.74, 0.57), joint: rgb(0.78, 0.64, 0.48))
    }
}
