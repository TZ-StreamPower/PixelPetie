import SwiftUI

struct PayslipData {
    var date: Date
    var focusMinutes: Int
    var sessions: Int
    /// Work orders closed with a bonus today.
    var orders: Int = 0
    var earned: Double
    var lifetime: Double
    var best: Coworker
    var companyName: String
    var crew: [Coworker]
    var roast: String
}

enum PayslipRatio: String, CaseIterable, Identifiable {
    case story, portrait
    var id: String { rawValue }
    /// Design size in points; exported at 3×.
    var size: CGSize { self == .story ? CGSize(width: 360, height: 640) : CGSize(width: 360, height: 480) }
    var label: String { self == .story ? "9:16" : "3:4" }
}

enum PayslipStyle: String, CaseIterable, Identifiable {
    case classic, midnight, sakura
    var id: String { rawValue }
    var supporterOnly: Bool { self != .classic }
    var label: String {
        switch self {
        case .classic: return L.t("Classic")
        case .midnight: return L.t("Midnight")
        case .sakura: return L.t("Sakura")
        }
    }
    var paper: Color {
        switch self {
        case .classic: return Theme.paper
        case .midnight: return Color(red: 0.12, green: 0.13, blue: 0.24)
        case .sakura: return Color(red: 0.99, green: 0.90, blue: 0.92)
        }
    }
    var ink: Color { self == .midnight ? Color(red: 0.98, green: 0.92, blue: 0.80) : Theme.ink }
    var accent: Color {
        switch self {
        case .classic: return Theme.accent
        case .midnight: return Theme.coin
        case .sakura: return Color(red: 0.88, green: 0.40, blue: 0.55)
        }
    }
    var backdrop: Color {
        switch self {
        case .classic: return Theme.desk
        case .midnight: return Color(red: 0.30, green: 0.32, blue: 0.55)
        case .sakura: return Color(red: 0.95, green: 0.70, blue: 0.78)
        }
    }
}

/// The shareable payslip itself, laid out at a fixed design size.
struct PayslipCard: View {
    let data: PayslipData
    var ratio: PayslipRatio = .story
    var style: PayslipStyle = .classic

    private var dateText: String {
        let f = DateFormatter()
        f.locale = Locale(identifier: L.isChinese ? "zh_Hant" : "en_GB")
        f.setLocalizedDateFormatFromTemplate("yMMMdEEE")
        return f.string(from: data.date)
    }

    var body: some View {
        let story = ratio == .story
        VStack(spacing: story ? 18 : 12) {
            HStack {
                Text(L.t("PAYSLIP")).font(.system(size: 22, weight: .black, design: .monospaced))
                Spacer()
                Text(dateText).font(.system(size: 13, weight: .semibold, design: .monospaced))
            }
            dashed
            VStack(spacing: 4) {
                Text(L.t("Today's pay")).font(.system(size: 13, design: .monospaced)).opacity(0.7)
                Text("🪙 " + L.coins(data.earned))
                    .font(.system(size: story ? 46 : 40, weight: .black, design: .monospaced))
                    .foregroundStyle(style.accent)
                    .minimumScaleFactor(0.5).lineLimit(1)
            }
            row(L.t("Focus"), L.t("\(data.focusMinutes) min"))
            row(L.t(LocalizedStringResource("Shifts (payslip)", defaultValue: "Shifts")), "\(data.sessions)")
            if data.orders > 0 { row(L.t("Work orders"), "\(data.orders)") }
            row(L.t("Company"), data.companyName)
            dashed
            HStack(spacing: 12) {
                SpriteView(coworker: data.best, frame: .celebrate, size: story ? 84 : 64)
                VStack(alignment: .leading, spacing: 4) {
                    Text(L.t("Employee of the month"))
                        .font(.system(size: 12, weight: .semibold, design: .monospaced)).opacity(0.7)
                    Text(data.best.name).font(.system(size: 20, weight: .heavy))
                }
                Spacer(minLength: 0)
            }
            Text(data.roast)
                .font(.system(size: story ? 16 : 14, weight: .medium))
                .multilineTextAlignment(.leading)
                .frame(maxWidth: .infinity, alignment: .leading)
                .padding(12)
                .background(RoundedRectangle(cornerRadius: 10).fill(style.backdrop.opacity(0.25)))
            if story {
                Spacer(minLength: 0)
                HStack(spacing: -6) {
                    ForEach(data.crew.prefix(8)) { c in SpriteView(coworker: c, frame: .wave, size: 40) }
                }
            }
            Spacer(minLength: 0)
            HStack(spacing: 6) {
                if let petie = Coworker(index: 0) { SpriteView(coworker: petie, frame: .idle, size: 22) }
                Text(L.t("Cubiclings")).font(.system(size: 13, weight: .heavy, design: .monospaced))
                Spacer()
                Text(L.t("lifetime 🪙 \(L.coins(data.lifetime))"))
                    .font(.system(size: 11, design: .monospaced)).opacity(0.7)
            }
        }
        .padding(24)
        .frame(width: ratio.size.width, height: ratio.size.height)
        .background(style.paper)
        .foregroundStyle(style.ink)
    }

    private var dashed: some View {
        Rectangle().fill(.clear).frame(height: 1)
            .overlay(Line().stroke(style.ink.opacity(0.35), style: StrokeStyle(lineWidth: 1.5, dash: [5, 4])))
    }

    private func row(_ title: String, _ value: String) -> some View {
        HStack {
            Text(title).opacity(0.7)
            Spacer()
            Text(value).fontWeight(.semibold)
        }
        .font(.system(size: 15, design: .monospaced))
    }

    private struct Line: Shape {
        func path(in rect: CGRect) -> Path {
            var p = Path()
            p.move(to: CGPoint(x: 0, y: rect.midY))
            p.addLine(to: CGPoint(x: rect.maxX, y: rect.midY))
            return p
        }
    }
}

/// Preview, pick a size and style, then share or save.
struct PayslipSheet: View {
    @EnvironmentObject private var store: OfficeStore
    @Environment(\.dismiss) private var dismiss
    @AppStorage("payslipRatio") private var ratio: PayslipRatio = .story
    @AppStorage("payslipStyle") private var style: PayslipStyle = .classic
    @State private var showingUnlock = false

    var body: some View {
        let data = store.payslipData()
        let usable = style.supporterOnly && !store.supporter ? PayslipStyle.classic : style
        NavigationStack {
            VStack(spacing: 14) {
                GeometryReader { geo in
                    let scale = min(geo.size.width / ratio.size.width, geo.size.height / ratio.size.height)
                    PayslipCard(data: data, ratio: ratio, style: usable)
                        .clipShape(RoundedRectangle(cornerRadius: 8))
                        .shadow(color: .black.opacity(0.15), radius: 8, y: 4)
                        .scaleEffect(scale)
                        .frame(width: geo.size.width, height: geo.size.height)
                }
                Picker(L.t("Size"), selection: $ratio) {
                    ForEach(PayslipRatio.allCases) { Text($0.label).tag($0) }
                }
                .pickerStyle(.segmented)
                HStack {
                    ForEach(PayslipStyle.allCases) { s in
                        Button {
                            if s.supporterOnly && !store.supporter { showingUnlock = true } else { style = s }
                        } label: {
                            HStack(spacing: 4) {
                                Circle().fill(s.paper).overlay(Circle().stroke(s.accent, lineWidth: 2)).frame(width: 16, height: 16)
                                Text(s.label).font(.caption)
                                if s.supporterOnly && !store.supporter { Image(systemName: "lock.fill").font(.caption2) }
                            }
                            .padding(.horizontal, 8).padding(.vertical, 5)
                            .background(Capsule().stroke(usable == s ? Theme.accent : .clear, lineWidth: 2))
                        }
                        .buttonStyle(.plain)
                    }
                }
                if let image = render(data: data, style: usable) {
                    ShareLink(item: image, preview: SharePreview(L.t("Payslip"), image: image)) {
                        Label(L.t("Share or save"), systemImage: "square.and.arrow.up")
                            .font(.headline).foregroundStyle(.white)
                            .frame(maxWidth: .infinity).padding(.vertical, 6)
                    }
                    .buttonStyle(.borderedProminent)
                    .tint(Theme.accent)
                }
            }
            .padding(16)
            .background(Theme.paper.ignoresSafeArea())
            .foregroundStyle(Theme.ink)
            .accessibilityIdentifier("payslipSheet")
            .navigationTitle(L.t("Today's payslip"))
            .navigationBarTitleDisplayMode(.inline)
            .toolbar {
                ToolbarItem(placement: .confirmationAction) { Button(L.t("Done")) { dismiss() } }
            }
            .sheet(isPresented: $showingUnlock) { UnlockView() }
        }
    }

    @MainActor
    private func render(data: PayslipData, style: PayslipStyle) -> Image? {
        let renderer = ImageRenderer(content: PayslipCard(data: data, ratio: ratio, style: style))
        renderer.scale = 3
        guard let ui = renderer.uiImage else { return nil }
        return Image(uiImage: ui)
    }
}
