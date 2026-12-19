import SwiftUI

// Building blocks of the arcade skin: chunky outlined panels with a hard shadow, pressable chunky
// buttons, small tags, speech bubbles, a rubber stamp and the notice-board ticker.

/// A panel with a thick ink outline and a hard, unblurred drop shadow.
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
    /// Wraps the view in the skin's chunky panel. The shadow is laid out, so neighbours don't overlap it.
    func chunky(fill: Color? = nil, radius: CGFloat = 8, shadow: CGFloat = 5, line: CGFloat = 3) -> some View {
        modifier(ChunkyPanel(fill: fill, radius: radius, shadow: shadow, line: line))
    }
}

/// A button that sits on a solid ink base and sinks into it when pressed.
struct ChunkyButtonStyle: ButtonStyle {
    @Environment(\.skin) private var skin
    @Environment(\.isEnabled) private var isEnabled
    var fill: Color?
    var text: Color = .white
    var depth: CGFloat = 5
    var height: CGFloat = 48
    var font: Font = Pixel.text(19, relativeTo: .headline)

    func makeBody(configuration: Configuration) -> some View {
        let p = skin.palette
        let pressed = configuration.isPressed
        let shape = RoundedRectangle(cornerRadius: 10, style: .continuous)
        configuration.label
            .font(font)
            .foregroundStyle(text)
            .shadow(color: p.ink, radius: 0, x: 1.5, y: 1.5)
            .frame(maxWidth: .infinity, minHeight: height)
            .background(shape.fill(isEnabled ? (fill ?? p.cta) : p.muted))
            .overlay(shape.strokeBorder(p.ink, lineWidth: 3))
            .offset(y: pressed ? depth : 0)
            .background(shape.fill(p.ink).offset(y: depth))
            .padding(.bottom, depth)
            .animation(.easeOut(duration: 0.06), value: pressed)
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
            .font(Pixel.text(size, relativeTo: .caption2))
            .foregroundStyle(textColor)
            .padding(.horizontal, 5)
            .padding(.vertical, 1)
            .background(fill)
            .overlay(Rectangle().strokeBorder(skin.palette.ink, lineWidth: 2))
    }
}

/// A white speech bubble with a tail on its lower left.
struct SpeechBubble: View {
    @Environment(\.skin) private var skin
    let text: String
    var size: CGFloat = 12

    var body: some View {
        let ink = skin.palette.ink
        Text(verbatim: text)
            .font(Pixel.text(size, relativeTo: .caption2))
            .foregroundStyle(ink)
            .lineLimit(1)
            .fixedSize()
            .padding(.horizontal, 8)
            .padding(.vertical, 3)
            .background(Capsule().fill(.white))
            .overlay(Capsule().strokeBorder(ink, lineWidth: 2.5))
            .overlay(alignment: .bottomLeading) {
                BubbleTail().fill(ink).frame(width: 10, height: 7).offset(x: 14, y: 6)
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
            .font(Pixel.text(13, relativeTo: .caption))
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
                        .font(Pixel.text(13, relativeTo: .caption))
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
