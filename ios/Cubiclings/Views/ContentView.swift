import SwiftUI

struct ContentView: View {
    @EnvironmentObject private var store: OfficeStore
    @EnvironmentObject private var purchases: Purchases
    @Environment(\.storeShowsHop) private var storeShowsHop
    @Environment(\.skin) private var skin

    var body: some View {
        ZStack {
            skin.palette.paper.ignoresSafeArea()
            VStack(spacing: 0) {
                NoticeTicker(lines: Memes.notices)
                ScrollViewReader { proxy in
                ScrollView {
                    VStack(spacing: 14) {
                        HeaderView()
                        if store.tutorial < .done {
                            TutorialBanner()
                        } else if let tip = store.currentTip {
                            CoachBanner(tip: tip).transition(.opacity)
                        }
                        DeskGridView()
                        if store.tutorial >= .meetCat {
                            CandidateCard().id("candidate")
                            if store.tutorial == .done { WorkOrdersCard() }
                            HopCard().id("hop")
                        }
                    }
                    .padding(.horizontal, 14)
                    .padding(.top, 16)
                    .padding(.bottom, 16)
                }
                // Inset instead of overlay so the last card can always scroll clear of the bar.
                .safeAreaInset(edge: .bottom) { FocusBar() }
                .onAppear {
                    if storeShowsHop { proxy.scrollTo("hop", anchor: .center) }
                    else if store.tutorial == .meetCat {
                        DispatchQueue.main.asyncAfter(deadline: .now() + 0.3) { proxy.scrollTo("candidate", anchor: .center) }
                    }
                }
                // The first coworker walks in below the fold: bring them into view.
                .onChange(of: store.tutorial) { _, step in
                    if step == .meetCat { withAnimation { proxy.scrollTo("candidate", anchor: .center) } }
                }
                }
            }
        }
        .overlay { HireReveal() }
        .overlay {
            if let move = store.moving {
                MovingDayView(move: move) { withAnimation(.easeOut(duration: 0.3)) { store.moving = nil } }
                    .transition(.opacity)
            }
        }
        .foregroundStyle(skin.palette.ink)
        .font(Pixel.text(15))
        .sheet(isPresented: $purchases.showingUnlock) { UnlockView() }
        .sheet(isPresented: $store.showingPayslip) { PayslipSheet() }
    }
}

/// The gold wallet card: company, the three header buttons, the balance in big pixel digits,
/// a "+rate" that pops up every tick, today's pay and the current rate, plus a mood sticker and a stamp.
struct HeaderView: View {
    @EnvironmentObject private var store: OfficeStore
    @Environment(\.skin) private var skin
    @State private var showingSettings = false
    @State private var showingRoster = false

    var body: some View {
        let p = skin.palette
        let rate = store.focusing ? store.focusRate : store.idleRate
        VStack(alignment: .leading, spacing: 8) {
            HStack(spacing: 8) {
                Text(verbatim: store.company.name + " · Lv\(store.company.index + 1)")
                    .font(Pixel.text(16, relativeTo: .headline))
                    .lineLimit(1)
                    .minimumScaleFactor(0.7)
                Spacer()
                if store.supporter { Text(verbatim: "♥").foregroundStyle(p.cta) }
                if store.tutorial == .done {
                    iconButton("person.3.fill") { showingRoster = true }
                        .accessibilityLabel(L.t("Roster"))
                    iconButton("doc.text.fill") { store.showingPayslip = true }
                        .accessibilityLabel(L.t("Today's payslip"))
                        .accessibilityIdentifier("openPayslip")
                }
                iconButton("gearshape.fill") { showingSettings = true }
                    .accessibilityLabel(L.t("Settings"))
            }
            HStack(alignment: .center, spacing: 10) {
                CoinBadge(size: 34)
                Text(L.coins(store.wallet))
                    .font(Pixel.digits(30))
                    .shadow(color: .white, radius: 0, x: 3, y: 3)
                    .lineLimit(1)
                    .minimumScaleFactor(0.5)
                    .accessibilityLabel(L.t("\(L.coins(store.wallet)) coins"))
                    .contentTransition(.numericText())
                    .animation(.default, value: Int(store.wallet))
                RateFloater(rate: rate, tick: store.revision)
                Spacer(minLength: 0)
            }
            HStack {
                Text(L.t("Today") + " " + L.coins(store.today))
                Spacer()
                Text(store.focusing
                     ? L.t("\(L.coins(store.focusRate))/min while focused")
                     : L.t("\(L.coins(store.idleRate))/min while away"))
            }
            .font(Pixel.text(13, relativeTo: .footnote))
        }
        .padding(.horizontal, 14)
        .padding(.top, 14)
        .padding(.bottom, 12)
        .background(GoldStripes())
        .chunky(fill: p.gold)
        .overlay(alignment: .topTrailing) {
            Text(verbatim: Memes.mood(focusing: store.focusing))
                .font(Pixel.text(12, relativeTo: .caption2))
                .padding(.horizontal, 10)
                .padding(.vertical, 2)
                .background(Capsule().fill(.white))
                .overlay(Capsule().strokeBorder(p.ink, lineWidth: 2.5))
                .offset(x: -16, y: -13)
                .accessibilityHidden(true)
        }
        .overlay(alignment: .bottom) {
            RubberStamp(text: Memes.stamp).offset(x: -20, y: 6)
        }
        .sheet(isPresented: $showingSettings) { SettingsView() }
        .sheet(isPresented: $showingRoster) { RosterView() }
    }

    private func iconButton(_ symbol: String, action: @escaping () -> Void) -> some View {
        Button(action: action) {
            Image(systemName: symbol)
                .font(.system(size: 13, weight: .bold))
                .foregroundStyle(skin.palette.ink)
                .frame(width: 30, height: 30)
                .background(RoundedRectangle(cornerRadius: 5).fill(.white))
                .overlay(RoundedRectangle(cornerRadius: 5).strokeBorder(skin.palette.ink, lineWidth: 2.5))
                .background(RoundedRectangle(cornerRadius: 5).fill(skin.palette.ink).offset(x: 2, y: 2))
        }
        .buttonStyle(.plain)
    }
}

/// Diagonal light stripes across the wallet card.
private struct GoldStripes: View {
    var body: some View {
        Canvas { ctx, size in
            var x: CGFloat = -size.height
            while x < size.width {
                var path = Path()
                path.move(to: CGPoint(x: x, y: size.height))
                path.addLine(to: CGPoint(x: x + size.height, y: 0))
                path.addLine(to: CGPoint(x: x + size.height + 10, y: 0))
                path.addLine(to: CGPoint(x: x + 10, y: size.height))
                ctx.fill(path, with: .color(.white.opacity(0.18)))
                x += 20
            }
        }
        .accessibilityHidden(true)
    }
}

/// A pixel coin.
struct CoinBadge: View {
    @Environment(\.skin) private var skin
    var size: CGFloat = 34

    var body: some View {
        Circle()
            .fill(Color(hex: 0xFFE27A))
            .overlay(Circle().inset(by: size * 0.12).stroke(Color(hex: 0xE0A400), lineWidth: size * 0.08))
            .overlay(Text(verbatim: "¥").font(.system(size: size * 0.42, weight: .black, design: .monospaced))
                .foregroundStyle(Color(hex: 0xA26B00)))
            .overlay(Circle().strokeBorder(skin.palette.ink, lineWidth: 3))
            .frame(width: size, height: size)
            .accessibilityHidden(true)
    }
}

/// "+13.8" that floats up and fades every tick: the coins this minute rate adds.
private struct RateFloater: View {
    @Environment(\.skin) private var skin
    @Environment(\.accessibilityReduceMotion) private var reduceMotion
    let rate: Double
    let tick: Int
    @State private var rise = false

    var body: some View {
        Text(verbatim: "+" + L.coins(rate))
            .font(Pixel.digits(12))
            .foregroundStyle(skin.palette.good)
            .shadow(color: .white, radius: 0, x: 2, y: 2)
            .rotationEffect(.degrees(-6))
            .offset(y: reduceMotion ? -8 : (rise ? -22 : 0))
            .opacity(reduceMotion ? 1 : (rise ? 0 : 1))
            .onChange(of: tick / 3) { _, _ in
                guard !reduceMotion else { return }
                rise = false
                withAnimation(.easeOut(duration: 1.6)) { rise = true }
            }
            .accessibilityHidden(true)
    }
}

struct TutorialBanner: View {
    @EnvironmentObject private var store: OfficeStore

    private var text: String {
        switch store.tutorial {
        case .welcome:
            return L.t("Welcome aboard! I'm Petie. Clock in for a 1-minute trial shift and watch the coins roll in.")
        case .trial:
            return L.t("Focus mode pays full wages. Try locking your phone: the countdown follows you to the Lock Screen. Someone is on their way in…")
        case .meetCat:
            return L.t("Shift done! Your first coworker just walked in. Hire them, it's on the house.")
        case .payslipHint, .done:
            return L.t("Welcome to the team! Clock in whenever you need to focus; the office earns a little while you're away. Want a payslip reminder at clock-out time?")
        }
    }

    var body: some View {
        HStack(alignment: .top, spacing: 12) {
            if let petie = Coworker(index: 0) {
                SpriteView(coworker: petie, frame: store.tutorial == .trial ? .workLeft : .happy, size: 48)
            }
            VStack(alignment: .leading, spacing: 8) {
                Text(text).font(Pixel.text(15, relativeTo: .callout))
                if store.tutorial == .welcome {
                    Button(L.t("Played before? Skip the trial")) { store.skipTrial() }
                        .font(.footnote)
                        .accessibilityIdentifier("skipTrial")
                }
                if store.tutorial == .payslipHint {
                    HStack {
                        Button(L.t("Remind me at 18:30")) {
                            Task {
                                _ = await (store.hooks as? SystemIntegration)?.enableReminders()
                                store.setTutorial(.done)
                            }
                        }
                        .buttonStyle(ChunkyButtonStyle(depth: 3, height: 34, font: Pixel.text(14)))
                        Button(L.t("Not now")) { store.setTutorial(.done) }
                            .buttonStyle(ChunkyButtonStyle(fill: .white, text: Theme.ink, depth: 3, height: 34,
                                                           font: Pixel.text(14)))
                    }
                }
            }
            Spacer(minLength: 0)
        }
        .padding(12)
        .chunky()
    }
}
