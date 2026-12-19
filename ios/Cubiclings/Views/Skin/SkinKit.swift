import SwiftUI

// Building blocks every skin draws through: cards, buttons, tags, speech bubbles, a stamp and the
// notice ticker. Each one asks the current skin's theme how to look.

/// A panel with a thick ink outline and a hard, unblurred drop shadow (the arcade look). Other skins
/// use `SkinCard`, which picks the right frame; this stays for pieces that are always chunky.
struct ChunkyPanel: ViewModifier {
    @Environment(\.skin) private var skin
    var fill: Color?
    var radius: CGFloat = 8
    var shadow: CGFloat = 5
    var line: CGFloat = 3

    func body(content: Content) -> some View {
        let p = skin.palette
        let shape = RoundedRectangle(cornerRadius: radius, style: .continuous)
        content
            .background(shape.fill(fill ?? p.card))
            .clipShape(shape)
            .overlay(shape.strokeBorder(p.ink, lineWidth: line))
            .background(shape.fill(p.ink).offset(x: shadow, y: shadow))
            .padding(.trailing, shadow)
            .padding(.bottom, shadow)
    }
}

extension View {
    /// Wraps the view in a chunky panel. The shadow is laid out, so neighbours don't overlap it.
    func chunky(fill: Color? = nil, radius: CGFloat = 8, shadow: CGFloat = 5, line: CGFloat = 3) -> some View {
        modifier(ChunkyPanel(fill: fill, radius: radius, shadow: shadow, line: line))
    }

    /// Frames the view the way the current skin frames its cards. With a title, the title is drawn as
    /// part of the frame (in the card, or in a window's title bar).
    func skinPanel(title: String? = nil, trailing: String? = nil, icon: String? = nil, fill: Color? = nil,
                   padding: CGFloat = 14) -> some View {
        modifier(SkinPanelModifier(title: title, trailing: trailing, icon: icon, fill: fill, padding: padding))
    }
}

private struct SkinPanelModifier: ViewModifier {
    @Environment(\.skin) private var skin
    let title: String?
    let trailing: String?
    let icon: String?
    let fill: Color?
    let padding: CGFloat

    func body(content: Content) -> some View {
        let p = skin.palette
        switch skin.theme.panel {
        case .chunky:
            VStack(alignment: .leading, spacing: 8) {
                header(font: 17, color: p.body)
                content
            }
            .padding(padding)
            .frame(maxWidth: .infinity, alignment: .leading)
            .chunky(fill: fill)
        case .window:
            VStack(spacing: 0) {
                WindowTitleBar(title: title.map { (icon.map { $0 + " " } ?? "") + $0 } ?? "", trailing: trailing)
                content
                    .padding(padding * 0.7)
                    .frame(maxWidth: .infinity, alignment: .leading)
                    .background(fill ?? p.card)
            }
            .bevel(raised: true)
        case .neon(let color):
            VStack(alignment: .leading, spacing: 8) {
                header(font: 15, color: color)
                content
            }
            .padding(padding)
            .frame(maxWidth: .infinity, alignment: .leading)
            .neonFrame(color: color, fill: fill ?? p.card.opacity(0.75))
        case .flat(let border, let flatFill, let radius, let line):
            let shape = RoundedRectangle(cornerRadius: radius, style: .continuous)
            VStack(alignment: .leading, spacing: 8) {
                header(font: 16, color: p.panelText ?? p.body)
                content
            }
            .padding(padding)
            .frame(maxWidth: .infinity, alignment: .leading)
            .foregroundStyle(p.panelText ?? p.body)
            .background(shape.fill(fill ?? flatFill))
            .overlay(shape.strokeBorder(border, lineWidth: line))
        case .paper:
            VStack(alignment: .leading, spacing: 8) {
                header(font: 15, color: p.panelText ?? p.body)
                content
            }
            .padding(padding)
            .padding(.bottom, 6)
            .frame(maxWidth: .infinity, alignment: .leading)
            .foregroundStyle(p.panelText ?? p.body)
            .paperSlip()
        case .sticky(let note):
            VStack(alignment: .leading, spacing: 8) {
                header(font: 16, color: p.panelText ?? p.body)
                content
            }
            .padding(padding)
            .padding(.top, 4)
            .frame(maxWidth: .infinity, alignment: .leading)
            .foregroundStyle(p.panelText ?? p.body)
            .stickyNote(fill ?? note)
        case .scroll:
            VStack(alignment: .leading, spacing: 8) {
                header(font: 16, color: p.panelText ?? p.body)
                content
            }
            .padding(padding)
            .frame(maxWidth: .infinity, alignment: .leading)
            .foregroundStyle(p.panelText ?? p.body)
            .background(fill ?? p.card)
            .overlay(alignment: .top) { Rectangle().fill(Color(hex: 0x6B4A2A)).frame(height: 6) }
            .overlay(alignment: .bottom) { Rectangle().fill(Color(hex: 0x6B4A2A)).frame(height: 6) }
        }
    }

    @ViewBuilder
    private func header(font: CGFloat, color: Color) -> some View {
        if title != nil || trailing != nil {
            HStack {
                if let title { Text(verbatim: title).skinFont(font, relativeTo: .headline).foregroundStyle(color) }
                Spacer()
                if let trailing {
                    Text(verbatim: trailing).skinFont(12, relativeTo: .caption).foregroundStyle(skin.palette.muted)
                }
            }
        }
    }
}

/// The blue gradient title bar of a desktop window, with _ □ × boxes.
struct WindowTitleBar: View {
    let title: String
    var trailing: String?
    var color: [Color] = [Color(hex: 0x0A1F8C), Color(hex: 0x1F84D1)]

    var body: some View {
        HStack(spacing: 6) {
            Text(verbatim: title).skinFont(14, relativeTo: .headline).lineLimit(1)
            if let trailing { Text(verbatim: "— " + trailing).skinFont(12, relativeTo: .caption).lineLimit(1).opacity(0.85) }
            Spacer(minLength: 0)
            HStack(spacing: 2) {
                ForEach(["_", "□", "×"], id: \.self) { box in
                    Text(verbatim: box).font(.system(size: 10, weight: .bold, design: .monospaced))
                        .foregroundStyle(.black)
                        .frame(width: 18, height: 16)
                        .bevel(raised: true)
                }
            }
            .accessibilityHidden(true)
        }
        .foregroundStyle(.white)
        .padding(.leading, 6)
        .padding(.trailing, 3)
        .frame(height: 24)
        .background(LinearGradient(colors: color, startPoint: .leading, endPoint: .trailing))
    }
}

extension View {
    /// A classic bevel: light top-left, dark bottom-right (raised), or the reverse (sunken).
    func bevel(raised: Bool, fill: Color = Color(hex: 0xC3C3C3)) -> some View {
        let light = Color.white, dark = Color(hex: 0x222222), mid = Color(hex: 0x808080)
        return self
            .background(fill)
            .overlay(alignment: .topLeading) {
                GeometryReader { g in
                    Path { p in
                        p.move(to: CGPoint(x: 0, y: g.size.height)); p.addLine(to: .zero)
                        p.addLine(to: CGPoint(x: g.size.width, y: 0))
                    }.stroke(raised ? light : mid, lineWidth: 2)
                    Path { p in
                        p.move(to: CGPoint(x: g.size.width, y: 0)); p.addLine(to: CGPoint(x: g.size.width, y: g.size.height))
                        p.addLine(to: CGPoint(x: 0, y: g.size.height))
                    }.stroke(raised ? dark : light, lineWidth: 2)
                }
                .allowsHitTesting(false)
            }
    }

    /// A glowing neon border around a dark fill.
    func neonFrame(color: Color, fill: Color, radius: CGFloat = 10) -> some View {
        let shape = RoundedRectangle(cornerRadius: radius, style: .continuous)
        return self
            .background(shape.fill(fill))
            .overlay(shape.strokeBorder(color, lineWidth: 2.5))
            .shadow(color: color.opacity(0.8), radius: 6)
    }

    /// White till paper with a torn zigzag bottom edge and a soft shadow.
    func paperSlip(fill: Color = .white) -> some View {
        background(ZigzagBottom().fill(fill).shadow(color: .black.opacity(0.25), radius: 3, y: 2))
    }

    /// A sticky note: flat colour, a soft lifted shadow and a red pin at the top.
    func stickyNote(_ color: Color, pin: Bool = true) -> some View {
        background(Rectangle().fill(color).shadow(color: .black.opacity(0.3), radius: 3, x: 1, y: 3))
            .overlay(alignment: .top) {
                if pin {
                    Circle().fill(Color(hex: 0xE2372A)).frame(width: 14, height: 14)
                        .overlay(Circle().fill(.white.opacity(0.5)).frame(width: 4, height: 4).offset(x: -2, y: -2))
                        .shadow(color: .black.opacity(0.35), radius: 1, y: 2)
                        .offset(y: -6)
                }
            }
    }

    /// A soft neon glow on text.
    func neonText(_ color: Color) -> some View {
        foregroundStyle(color).shadow(color: color.opacity(0.9), radius: 4)
    }
}

/// What a button does on the screen, which decides its colour in every skin.
enum SkinButtonRole {
    /// The main action: Clock in, Hire.
    case primary
    /// Not now, Pause, Got it.
    case secondary
    /// Job hop, unlock.
    case accent
    /// Clock out.
    case dark
}

/// The current skin's button.
struct SkinButtonStyle: ButtonStyle {
    @Environment(\.skin) private var skin
    @Environment(\.isEnabled) private var isEnabled
    var role: SkinButtonRole = .primary
    var height: CGFloat = 48
    var fontSize: CGFloat = 19

    func makeBody(configuration: Configuration) -> some View {
        let p = skin.palette
        let pressed = configuration.isPressed
        let fill = colors(p).0
        let text = colors(p).1
        switch skin.theme.button {
        case .chunky:
            let depth = height >= 56 ? 6.0 : (height >= 44 ? 5.0 : 3.0)
            let shape = RoundedRectangle(cornerRadius: 10, style: .continuous)
            configuration.label
                .skinFont(fontSize, relativeTo: .headline)
                .foregroundStyle(text)
                .shadow(color: text == .white ? p.ink : .clear, radius: 0, x: 1.5, y: 1.5)
                .frame(maxWidth: .infinity, minHeight: height)
                .background(shape.fill(isEnabled ? fill : p.muted))
                .overlay(shape.strokeBorder(p.ink, lineWidth: 3))
                .offset(y: pressed ? depth : 0)
                .background(shape.fill(p.ink).offset(y: depth))
                .padding(.bottom, depth)
                .animation(.easeOut(duration: 0.06), value: pressed)
        case .bevel:
            configuration.label
                .skinFont(fontSize * 0.85, relativeTo: .headline)
                .foregroundStyle(isEnabled ? Color.black : Color(hex: 0x808080))
                .frame(maxWidth: .infinity, minHeight: height * 0.8)
                .bevel(raised: !pressed)
                .overlay { if role == .primary { Rectangle().strokeBorder(Color.black, lineWidth: 1).padding(5) } }
        case .neon:
            let shape = RoundedRectangle(cornerRadius: 12, style: .continuous)
            let glow = role == .primary ? p.cta : (role == .accent ? p.blue : p.gold)
            Group {
                if role == .primary {
                    configuration.label
                        .foregroundStyle(.white)
                        .frame(maxWidth: .infinity, minHeight: height)
                        .background(shape.fill(LinearGradient(colors: [p.cta, Color(hex: 0xA93BFF)],
                                                              startPoint: .leading, endPoint: .trailing)))
                } else {
                    configuration.label
                        .foregroundStyle(glow)
                        .frame(maxWidth: .infinity, minHeight: height)
                        .background(shape.fill(p.card))
                        .overlay(shape.strokeBorder(glow, lineWidth: 2))
                }
            }
            .skinFont(fontSize, relativeTo: .headline)
            .shadow(color: glow.opacity(isEnabled ? 0.9 : 0), radius: pressed ? 4 : 10)
            .opacity(isEnabled ? 1 : 0.45)
        case .flat:
            let shape = RoundedRectangle(cornerRadius: 6, style: .continuous)
            configuration.label
                .skinFont(fontSize, relativeTo: .headline)
                .foregroundStyle(text)
                .frame(maxWidth: .infinity, minHeight: height)
                .background(shape.fill(isEnabled ? fill : p.muted))
                .overlay { if role == .secondary { shape.strokeBorder(p.muted.opacity(0.5), lineWidth: 1) } }
                .opacity(pressed ? 0.8 : 1)
        case .sticky:
            configuration.label
                .skinFont(fontSize + 2, relativeTo: .headline)
                .foregroundStyle(role == .primary ? p.ctaText : p.ink)
                .frame(maxWidth: .infinity, minHeight: height + 8)
                .stickyNote(role == .primary ? p.cta : Color(hex: 0xFFF59D), pin: role == .primary)
                .rotationEffect(.degrees(pressed ? 0 : (role == .primary ? -1.5 : 1)))
                .opacity(isEnabled ? 1 : 0.5)
        case .ink:
            configuration.label
                .skinFont(fontSize, relativeTo: .headline)
                .tracking(role == .primary ? 6 : 1)
                .foregroundStyle(role == .secondary ? p.ink : p.ctaText)
                .frame(maxWidth: .infinity, minHeight: height)
                .background(Rectangle().fill(role == .secondary ? Color.clear : (isEnabled ? fill : p.muted)))
                .overlay(Rectangle().strokeBorder(p.ink, lineWidth: 2))
                .opacity(pressed ? 0.8 : 1)
        case .pill:
            configuration.label
                .skinFont(fontSize, relativeTo: .headline)
                .foregroundStyle(role == .secondary ? p.gold : text)
                .frame(maxWidth: .infinity, minHeight: height)
                .background(Capsule().fill(role == .secondary ? Color.clear : (isEnabled ? fill : p.muted)))
                .overlay(Capsule().strokeBorder(p.gold, lineWidth: height >= 44 ? 3 : 2))
                .shadow(color: role == .primary ? fill.opacity(0.6) : .clear, radius: 10)
                .scaleEffect(pressed ? 0.97 : 1)
        }
    }

    private func colors(_ p: SkinPalette) -> (Color, Color) {
        switch role {
        case .primary: return (p.cta, p.ctaText)
        case .secondary: return (.white, p.ink)
        case .accent: return (p.blue, .white)
        case .dark: return (p.ink, p.tickerText)
        }
    }
}

/// A small outlined tag: rarity, level, "HR".
struct PixelTag: View {
    @Environment(\.skin) private var skin
    let text: String
    var fill: Color
    var textColor: Color = .white
    var size: CGFloat = 12

    var body: some View {
        Text(verbatim: text)
            .skinFont(size, relativeTo: .caption2)
            .foregroundStyle(textColor)
            .padding(.horizontal, 5)
            .padding(.vertical, 1)
            .background(fill)
            .overlay(Rectangle().strokeBorder(outline, lineWidth: 2))
    }

    private var outline: Color {
        if case .neon(_) = skin.theme.panel { return fill }
        return skin.palette.ink
    }
}

/// A speech bubble: a white capsule with a tail (arcade), a yellow tooltip (desktop) or a neon label.
struct SpeechBubble: View {
    @Environment(\.skin) private var skin
    let text: String
    var size: CGFloat = 12

    var body: some View {
        let p = skin.palette
        switch skin.theme.desks {
        case .cards:
            Text(verbatim: text)
                .skinFont(size, relativeTo: .caption2)
                .foregroundStyle(p.ink)
                .lineLimit(1)
                .fixedSize()
                .padding(.horizontal, 8)
                .padding(.vertical, 3)
                .background(Capsule().fill(.white))
                .overlay(Capsule().strokeBorder(p.ink, lineWidth: 2.5))
                .overlay(alignment: .bottomLeading) {
                    BubbleTail().fill(p.ink).frame(width: 10, height: 7).offset(x: 14, y: 6)
                }
        case .icons:
            Text(verbatim: text)
                .skinFont(size - 1, relativeTo: .caption2)
                .foregroundStyle(.black)
                .lineLimit(1)
                .fixedSize()
                .padding(.horizontal, 4)
                .padding(.vertical, 1)
                .background(Color(hex: 0xFFFFE1))
                .overlay(Rectangle().strokeBorder(.black, lineWidth: 1))
                .shadow(color: .black.opacity(0.3), radius: 0, x: 2, y: 2)
        case .glow:
            Text(verbatim: text)
                .skinFont(size, relativeTo: .caption2)
                .lineLimit(1)
                .fixedSize()
                .padding(.horizontal, 6)
                .padding(.vertical, 1)
                .background(RoundedRectangle(cornerRadius: 3).fill(p.card.opacity(0.85)))
                .overlay(RoundedRectangle(cornerRadius: 3).strokeBorder(p.good, lineWidth: 1))
                .neonText(p.good)
        default:
            Text(verbatim: text)
                .skinFont(size, relativeTo: .caption2)
                .foregroundStyle(p.bubbleText ?? p.ink)
                .lineLimit(1)
                .fixedSize()
                .padding(.horizontal, 7)
                .padding(.vertical, 2)
                .background(Capsule().fill(p.bubble ?? .white))
                .overlay(Capsule().strokeBorder((p.bubbleText ?? p.ink).opacity(0.6), lineWidth: 1.5))
        }
    }
}

/// A rectangle whose bottom edge is a row of small teeth, like torn receipt paper.
struct ZigzagBottom: Shape {
    var tooth: CGFloat = 8

    func path(in r: CGRect) -> Path {
        Path { p in
            p.move(to: CGPoint(x: r.minX, y: r.minY))
            p.addLine(to: CGPoint(x: r.maxX, y: r.minY))
            p.addLine(to: CGPoint(x: r.maxX, y: r.maxY - tooth / 2))
            var x = r.maxX
            var down = true
            while x > r.minX {
                x = max(r.minX, x - tooth / 2)
                p.addLine(to: CGPoint(x: x, y: down ? r.maxY : r.maxY - tooth / 2))
                down.toggle()
            }
            p.closeSubpath()
        }
    }
}

private struct BubbleTail: Shape {
    func path(in r: CGRect) -> Path {
        Path { p in
            p.move(to: CGPoint(x: r.minX, y: r.minY))
            p.addLine(to: CGPoint(x: r.maxX, y: r.minY))
            p.addLine(to: CGPoint(x: r.minX + 2, y: r.maxY))
            p.closeSubpath()
        }
    }
}

/// A slightly crooked red rubber stamp.
struct RubberStamp: View {
    let text: String
    var color = Color(hex: 0xE2372A)
    var angle: Double = -9

    var body: some View {
        Text(verbatim: text)
            .skinFont(13, relativeTo: .caption)
            .foregroundStyle(color)
            .padding(.horizontal, 6)
            .padding(.vertical, 1)
            .background(RoundedRectangle(cornerRadius: 4).fill(Color(hex: 0xFFF3D6)))
            .overlay(RoundedRectangle(cornerRadius: 4).strokeBorder(color, lineWidth: 2.5))
            .rotationEffect(.degrees(angle))
            .accessibilityHidden(true)
    }
}

/// The company notice board: one announcement at a time on an ink band, flipping up to the next every few
/// seconds. (Stepped rather than a continuous scroll, so the app goes idle between flips.)
struct NoticeTicker: View {
    @Environment(\.skin) private var skin
    @Environment(\.accessibilityReduceMotion) private var reduceMotion
    let lines: [String]
    /// Seconds each notice stays up.
    var every: TimeInterval = 4

    var body: some View {
        let p = skin.palette
        HStack(spacing: 8) {
            PixelTag(text: "📢", fill: p.cta, size: 11)
            TimelineView(.periodic(from: .now, by: every)) { context in
                let index = lines.isEmpty ? 0 : Int(context.date.timeIntervalSinceReferenceDate / every) % lines.count
                ZStack(alignment: .leading) {
                    Text(verbatim: lines.isEmpty ? "" : lines[index])
                        .skinFont(13, relativeTo: .caption)
                        .foregroundStyle(p.tickerText)
                        .lineLimit(1)
                        .minimumScaleFactor(0.7)
                        .frame(maxWidth: .infinity, alignment: .leading)
                        .id(index)
                        .transition(reduceMotion ? .opacity : .push(from: .bottom))
                }
                .animation(.easeOut(duration: 0.35), value: index)
            }
            .frame(maxHeight: .infinity)
            .clipped()
        }
        .padding(.horizontal, 8)
        .frame(height: 28)
        .background(p.ink)
        .accessibilityElement(children: .ignore)
        .accessibilityLabel(lines.joined(separator: ". "))
    }
}
