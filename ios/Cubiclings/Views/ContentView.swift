import SwiftUI

struct ContentView: View {
    @EnvironmentObject private var store: OfficeStore
    @EnvironmentObject private var purchases: Purchases
    @EnvironmentObject private var skins: SkinManager
    @Environment(\.storeShowsHop) private var storeShowsHop

    var body: some View {
        let skin = skins.current
        ZStack {
            SkinBackdrop().ignoresSafeArea()
            VStack(spacing: 0) {
                SkinTrialBanner()
                if skin.theme.ticker { NoticeTicker(lines: Memes.notices) }
                ScrollViewReader { proxy in
                ScrollView {
                    VStack(spacing: 14) {
                        HeaderView()
                        if store.tutorial < .done {
                            TutorialBanner()
                        } else if let tip = store.currentTip {
                            CoachBanner(tip: tip).transition(.opacity)
                        }
                        // The first coworker walks in right under Petie's note, where the newcomer can't miss them.
                        if store.tutorial == .meetCat { CandidateCard() }
                        DeskGridView()
                        if store.tutorial > .meetCat {
                            CandidateCard()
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
                .onAppear { if storeShowsHop { proxy.scrollTo("hop", anchor: .center) } }
                }
            }
            if skin.theme.scanlines { Scanlines().ignoresSafeArea() }
        }
        .overlay { HireReveal() }
        .overlay {
            if let move = store.moving {
                MovingDayView(move: move) { withAnimation(.easeOut(duration: 0.3)) { store.moving = nil } }
                    .transition(.opacity)
            }
        }
        .environment(\.skin, skin)
        .foregroundStyle(skin.palette.body)
        .font(skin.theme.font(15))
        .animation(.easeInOut(duration: 0.25), value: skin)
        .sheet(isPresented: $purchases.showingUnlock) { UnlockView() }
        .sheet(isPresented: $store.showingPayslip) { PayslipSheet() }
        .sheet(isPresented: $skins.showingShop) { SkinShopView() }
    }
}

struct TutorialBanner: View {
    @EnvironmentObject private var store: OfficeStore
    @Environment(\.skin) private var skin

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
                Text(text).skinFont(15, relativeTo: .callout)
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
                        .buttonStyle(SkinButtonStyle(role: .primary, height: 34, fontSize: 14))
                        Button(L.t("Not now")) { store.setTutorial(.done) }
                            .buttonStyle(SkinButtonStyle(role: .secondary, height: 34, fontSize: 14))
                    }
                }
            }
            Spacer(minLength: 0)
        }
        .skinPanel(title: skin.theme.panel.isWindow ? L.t("Petie") : nil, icon: "💬", padding: 12)
    }
}
