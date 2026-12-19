import SwiftUI

/// The skin shop: every skin with a small preview drawn in that skin, and try / buy / wear buttons.
struct SkinShopView: View {
    @EnvironmentObject private var skins: SkinManager
    @EnvironmentObject private var purchases: Purchases
    @Environment(\.dismiss) private var dismiss

    private let columns = [GridItem(.flexible(), spacing: 12), GridItem(.flexible(), spacing: 12)]

    var body: some View {
        let skin = skins.current
        NavigationStack {
            ScrollView {
                VStack(alignment: .leading, spacing: 12) {
                    Text(L.t("Try any skin free for 3 minutes. Buy it once and it's yours on every device."))
                        .skinFont(13)
                        .foregroundStyle(skin.palette.muted)
                    LazyVGrid(columns: columns, spacing: 14) {
                        ForEach(Skin.allCases) { s in
                            SkinTile(skin: s)
                        }
                    }
                    if let message = purchases.message {
                        Text(message).skinFont(13).frame(maxWidth: .infinity)
                    }
                    Button(L.t("Restore purchases")) { Task { await purchases.restore() } }
                        .buttonStyle(SkinButtonStyle(role: .secondary, height: 36, fontSize: 14))
                        .disabled(purchases.busy)
                }
                .padding(14)
            }
            .background(SkinBackdrop().ignoresSafeArea())
            .navigationTitle(L.t("Skin shop"))
            .navigationBarTitleDisplayMode(.inline)
            .toolbar {
                ToolbarItem(placement: .confirmationAction) { Button(L.t("Done")) { dismiss() } }
            }
            .task { await purchases.loadProducts() }
        }
        .environment(\.skin, skin)
        .foregroundStyle(skin.palette.body)
        .accessibilityIdentifier("skinShop")
    }
}

/// One skin in the shop.
private struct SkinTile: View {
    @EnvironmentObject private var skins: SkinManager
    @EnvironmentObject private var purchases: Purchases
    @Environment(\.dismiss) private var dismiss
    let skin: Skin

    var body: some View {
        let wearing = skins.current == skin && skins.trial == nil
        let trying = skins.trial == skin
        VStack(alignment: .leading, spacing: 8) {
            SkinPreview().environment(\.skin, skin)
                .frame(height: 132)
                .clipShape(RoundedRectangle(cornerRadius: 8, style: .continuous))
                .overlay(RoundedRectangle(cornerRadius: 8, style: .continuous)
                    .strokeBorder(wearing ? skin.palette.cta : Color.black.opacity(0.15), lineWidth: wearing ? 3 : 1))
                .accessibilityHidden(true)
            Text(skin.title).skinFont(15, relativeTo: .headline)
            Text(skin.blurb).skinFont(11).opacity(0.75)
                .fixedSize(horizontal: false, vertical: true)
            Spacer(minLength: 0)
            if skins.owns(skin) {
                Button(wearing ? L.t("Wearing ✓") : L.t("Wear")) {
                    skins.select(skin)
                    dismiss()
                }
                .buttonStyle(SkinButtonStyle(role: wearing ? .secondary : .primary, height: 36, fontSize: 14))
                .disabled(wearing)
                .accessibilityIdentifier("wearSkin-\(skin.rawValue)")
            } else {
                Button(trying ? L.t("Trying…") : L.t("Try 3 min")) {
                    skins.startTrial(skin)
                    dismiss()
                }
                .buttonStyle(SkinButtonStyle(role: .secondary, height: 36, fontSize: 14))
                .disabled(trying)
                .accessibilityIdentifier("trySkin-\(skin.rawValue)")
                if let id = skin.productID {
                    Button(L.t("Buy · \(purchases.price(id, fallback: skin.fallbackPrice))")) {
                        Task { await purchases.buy(id) }
                    }
                    .buttonStyle(SkinButtonStyle(role: .primary, height: 36, fontSize: 14))
                    .disabled(purchases.busy)
                    .accessibilityIdentifier("buySkin-\(skin.rawValue)")
                }
            }
        }
        .frame(maxHeight: .infinity, alignment: .top)
    }
}

/// A tiny, static home screen in the current skin: wallet, one card and the clock-in button.
struct SkinPreview: View {
    @Environment(\.skin) private var skin

    var body: some View {
        let p = skin.palette
        let t = skin.theme
        ZStack {
            SkinBackdrop()
            VStack(spacing: 6) {
                HStack {
                    Text(t.words.wallet ?? L.t("Wallet")).skinFont(9)
                    Spacer()
                    Text(verbatim: "1,280").skinNumber(14)
                }
                .padding(6)
                .background(walletFill(p))
                .foregroundStyle(previewWalletText(p))
                HStack(spacing: 4) {
                    ForEach(0..<3) { i in
                        RoundedRectangle(cornerRadius: t.desks == .icons ? 0 : 4)
                            .fill(t.desks == .glow ? p.blue.opacity(0.35) : p.card)
                            .overlay(Text(["🐱", "🐶", "🐻"][i]).font(.system(size: 14)))
                            .frame(height: 30)
                            .shadow(color: t.desks == .glow ? p.blue : .clear, radius: 4)
                    }
                }
                Text(t.words.clockIn ?? L.t("Clock in"))
                    .skinFont(9)
                    .lineLimit(1)
                    .minimumScaleFactor(0.6)
                    .foregroundStyle(t.button == .bevel ? Color.black : p.ctaText)
                    .frame(maxWidth: .infinity, minHeight: 22)
                    .background(buttonFill(p))
            }
            .padding(8)
            if t.scanlines { Scanlines() }
        }
    }

    private func previewWalletText(_ p: SkinPalette) -> Color {
        switch skin.theme.wallet {
        case .scoreboard: return p.gold
        case .lcd: return Color(hex: 0x1F2A10)
        case .vending: return Color(hex: 0x7DFF6B)
        case .jar: return Color(hex: 0x6B3A0F)
        case .stock: return p.cta
        case .gameboy: return Color(hex: 0x0F380F)
        case .cctv: return Color(hex: 0x7DFF8A)
        case .merit: return p.gold
        case .sticky: return Color(hex: 0xC62828)
        case .checkup: return p.cta
        case .answerSheet, .badge: return Color(hex: 0xD32F2F)
        case .weather: return .white
        default: return p.walletText ?? p.ink
        }
    }

    @ViewBuilder private func walletFill(_ p: SkinPalette) -> some View {
        switch skin.theme.wallet {
        case .gold:
            RoundedRectangle(cornerRadius: 4).fill(p.gold).overlay(RoundedRectangle(cornerRadius: 4).stroke(p.ink, lineWidth: 2))
        case .spreadsheet:
            Rectangle().fill(Color.white).overlay(Rectangle().stroke(Color(hex: 0x808080), lineWidth: 1))
        case .scoreboard:
            RoundedRectangle(cornerRadius: 4).fill(Color.black).overlay(RoundedRectangle(cornerRadius: 4).stroke(p.gold, lineWidth: 1.5))
        case .stock, .receipt:
            Rectangle().fill(Color.white)
        case .lcd:
            RoundedRectangle(cornerRadius: 4).fill(Color(hex: 0x9DB26A)).overlay(RoundedRectangle(cornerRadius: 4).stroke(Color(hex: 0x55603A), lineWidth: 2))
        case .jar:
            RoundedRectangle(cornerRadius: 8).fill(p.gold).overlay(RoundedRectangle(cornerRadius: 8).stroke(Color(hex: 0x6B3A0F), lineWidth: 2))
        case .vending, .cctv:
            RoundedRectangle(cornerRadius: 3).fill(Color(hex: 0x0E1A12)).overlay(RoundedRectangle(cornerRadius: 3).stroke(Color(hex: 0x444444), lineWidth: 2))
        case .sticky:
            Rectangle().fill(Color(hex: 0xFFF176))
        case .gameboy:
            Rectangle().fill(Color(hex: 0x9BBC0F)).overlay(Rectangle().stroke(Color(hex: 0x6F6E7A), lineWidth: 3))
        case .scroll:
            Rectangle().fill(p.card).overlay(Rectangle().stroke(p.ink, lineWidth: 1))
        case .merit:
            Color.clear
        case .checkup, .badge:
            RoundedRectangle(cornerRadius: 6).fill(Color.white)
        case .answerSheet:
            Rectangle().fill(Color.white).overlay(Rectangle().stroke(Color(hex: 0xD32F2F), lineWidth: 2))
        case .newspaper:
            Rectangle().fill(p.paper).overlay(Rectangle().stroke(p.ink, lineWidth: 2))
        case .weather:
            RoundedRectangle(cornerRadius: 8).fill(Color.white.opacity(0.2))
        }
    }

    @ViewBuilder private func buttonFill(_ p: SkinPalette) -> some View {
        switch skin.theme.button {
        case .chunky: RoundedRectangle(cornerRadius: 5).fill(p.cta).overlay(RoundedRectangle(cornerRadius: 5).stroke(p.ink, lineWidth: 2))
        case .bevel: Rectangle().fill(Color(hex: 0xC3C3C3)).overlay(Rectangle().stroke(Color.black, lineWidth: 1))
        case .neon: Capsule().fill(LinearGradient(colors: [p.cta, Color(hex: 0xA93BFF)], startPoint: .leading, endPoint: .trailing))
        case .flat: RoundedRectangle(cornerRadius: 4).fill(p.cta)
        case .pill: Capsule().fill(p.cta).overlay(Capsule().stroke(p.gold, lineWidth: 2))
        case .sticky: Rectangle().fill(p.cta)
        case .ink: Rectangle().fill(p.cta)
        }
    }
}

/// While a skin is on trial: a countdown strip with a buy button. Just after it runs out: a short notice.
struct SkinTrialBanner: View {
    @EnvironmentObject private var skins: SkinManager
    @EnvironmentObject private var purchases: Purchases
    @Environment(\.skin) private var skin

    var body: some View {
        if let trying = skins.trial {
            TimelineView(.periodic(from: .now, by: 1)) { context in
                let left = skins.trialSecondsLeft(at: context.date) ?? 0
                HStack(spacing: 8) {
                    Text(L.t("Trying \(trying.title) · \(String(format: "%d:%02d", left / 60, left % 60)) left"))
                        .skinFont(12)
                        .lineLimit(1)
                        .minimumScaleFactor(0.7)
                    Spacer(minLength: 4)
                    Button(L.t("Keep it")) { skins.showingShop = true }
                        .buttonStyle(SkinButtonStyle(role: .primary, height: 28, fontSize: 12))
                        .fixedSize()
                    Button { skins.stopTrial() } label: { Image(systemName: "xmark") }
                        .accessibilityLabel(L.t("End trial"))
                }
            }
            .padding(.horizontal, 12)
            .padding(.vertical, 6)
            .background(skin.palette.ink.opacity(0.9))
            .foregroundStyle(skin.palette.tickerText)
            .accessibilityIdentifier("skinTrial")
        } else if let ended = skins.trialEnded {
            Text(L.t("\(ended.title) trial is over. Back to your own skin."))
                .skinFont(12)
                .frame(maxWidth: .infinity)
                .padding(.vertical, 6)
                .background(skin.palette.ink.opacity(0.9))
                .foregroundStyle(skin.palette.tickerText)
                .onTapGesture { skins.showingShop = true }
        }
    }
}
