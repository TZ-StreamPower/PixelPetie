import SwiftUI

struct ContentView: View {
    @EnvironmentObject private var store: OfficeStore
    @EnvironmentObject private var purchases: Purchases
    @Environment(\.storeShowsHop) private var storeShowsHop

    var body: some View {
        ZStack {
            Theme.paper.ignoresSafeArea()
            ScrollViewReader { proxy in
            ScrollView {
                VStack(spacing: 16) {
                    HeaderView()
                    if store.tutorial < .done { TutorialBanner() }
                    DeskGridView()
                    if store.tutorial >= .meetCat {
                        CandidateCard()
                        HopCard().id("hop")
                    }
                }
                .padding(.horizontal, 16)
                .padding(.top, 8)
                .padding(.bottom, 16)
            }
            // Inset instead of overlay so the last card can always scroll clear of the bar.
            .safeAreaInset(edge: .bottom) { FocusBar() }
            .onAppear { if storeShowsHop { proxy.scrollTo("hop", anchor: .center) } }
            }
        }
        .foregroundStyle(Theme.ink)
        .sheet(isPresented: $purchases.showingUnlock) { UnlockView() }
        .sheet(isPresented: $store.showingPayslip) { PayslipSheet() }
    }
}

struct HeaderView: View {
    @EnvironmentObject private var store: OfficeStore
    @State private var showingSettings = false
    @State private var showingRoster = false

    var body: some View {
        VStack(spacing: 6) {
            HStack {
                Text(store.company.name)
                    .font(Theme.pixelFont(15))
                Spacer()
                if store.supporter { Text("♥").font(.caption).foregroundStyle(Theme.accent) }
                if store.tutorial == .done {
                    Button { showingRoster = true } label: {
                        Image(systemName: "person.3.fill").font(.body)
                    }
                    .accessibilityLabel(L.t("Roster", "同事名冊"))
                    Button { store.showingPayslip = true } label: {
                        Image(systemName: "doc.text.fill").font(.body)
                    }
                    .accessibilityLabel(L.t("Today's payslip", "今日工資條"))
                    .accessibilityIdentifier("openPayslip")
                }
                Button { showingSettings = true } label: {
                    Image(systemName: "gearshape.fill").font(.body)
                }
                .accessibilityLabel(L.t("Settings", "設定"))
            }
            HStack(alignment: .firstTextBaseline) {
                Text("🪙").font(.title2).accessibilityHidden(true)
                Text(L.coins(store.wallet))
                    .font(Theme.pixelFont(34))
                    .accessibilityLabel(L.t("\(L.coins(store.wallet)) coins", "\(L.coins(store.wallet)) 金幣"))
                    .contentTransition(.numericText())
                    .animation(.default, value: Int(store.wallet))
                Spacer()
            }
            HStack {
                Text(L.t("Today", "今日") + " " + L.coins(store.today))
                Spacer()
                Text(store.focusing
                     ? L.t("\(L.coins(store.focusRate))/min while focused", "專注中 \(L.coins(store.focusRate))/分")
                     : L.t("\(L.coins(store.idleRate))/min while away", "離開時 \(L.coins(store.idleRate))/分"))
            }
            .font(.footnote.monospaced())
            .opacity(0.75)
        }
        .sheet(isPresented: $showingSettings) { SettingsView() }
        .sheet(isPresented: $showingRoster) { RosterView() }
    }
}

struct TutorialBanner: View {
    @EnvironmentObject private var store: OfficeStore

    private var text: String {
        switch store.tutorial {
        case .welcome:
            return L.t("Welcome aboard! I'm Petie. Clock in for a 1-minute trial shift and watch the coins roll in.",
                       "歡迎入職！我是麻糬 Petie。先上一分鐘試用班，看看薪水怎麼進帳。")
        case .trial:
            return L.t("Focus mode pays full wages. Stay with it, someone is on their way in…",
                       "專注時薪水全額發放。撐住，好像有人要來報到了……")
        case .meetCat:
            return L.t("Shift done! Your first coworker just walked in. Hire them, it's on the house.",
                       "下班了！第一位同事剛好走進來，免費雇用吧。")
        case .payslipHint, .done:
            return L.t("Welcome to the team! Clock in whenever you need to focus; the office earns a little while you're away. Want a payslip reminder at clock-out time?",
                       "歡迎新同事！需要專注就上班，你不在時辦公室也會慢慢賺錢。要不要在下班時間提醒你看工資條？")
        }
    }

    var body: some View {
        HStack(alignment: .top, spacing: 12) {
            if let petie = Coworker(index: 0) {
                SpriteView(coworker: petie, frame: store.tutorial == .trial ? .workLeft : .happy, size: 48)
            }
            VStack(alignment: .leading, spacing: 8) {
                Text(text).font(.callout)
                if store.tutorial == .payslipHint {
                    HStack {
                        Button(L.t("Remind me at 18:30", "18:30 提醒我")) {
                            Task {
                                _ = await (store.hooks as? SystemIntegration)?.enableReminders()
                                store.setTutorial(.done)
                            }
                        }
                        .buttonStyle(.borderedProminent)
                        .tint(Theme.accent)
                        Button(L.t("Not now", "先不用")) { store.setTutorial(.done) }
                            .buttonStyle(.bordered)
                    }
                    .controlSize(.small)
                }
            }
            Spacer(minLength: 0)
        }
        .padding(12)
        .background(RoundedRectangle(cornerRadius: 12).fill(.white.opacity(0.7)))
    }
}
