import SwiftUI

struct ContentView: View {
    @EnvironmentObject private var store: OfficeStore

    var body: some View {
        ZStack {
            Theme.paper.ignoresSafeArea()
            ScrollView {
                VStack(spacing: 16) {
                    HeaderView()
                    if store.tutorialPending { TutorialBanner() }
                    DeskGridView()
                    CandidateCard()
                    HopCard()
                }
                .padding(.horizontal, 16)
                .padding(.top, 8)
                .padding(.bottom, 16)
            }
            // Inset instead of overlay so the last card can always scroll clear of the bar.
            .safeAreaInset(edge: .bottom) { FocusBar() }
        }
        .foregroundStyle(Theme.ink)
    }
}

struct HeaderView: View {
    @EnvironmentObject private var store: OfficeStore

    var body: some View {
        VStack(spacing: 6) {
            HStack {
                Text(store.company.name)
                    .font(Theme.pixelFont(15))
                Spacer()
                #if DEBUG
                Button(store.fullGame ? "DEV: full ✓" : "DEV: free") { store.fullGame.toggle() }
                    .font(.caption2.monospaced())
                #endif
            }
            HStack(alignment: .firstTextBaseline) {
                Text("🪙").font(.title2)
                Text(L.coins(store.wallet))
                    .font(Theme.pixelFont(34))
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
    }
}

struct TutorialBanner: View {
    var body: some View {
        HStack(spacing: 12) {
            if let petie = Coworker(index: 0) { SpriteView(coworker: petie, frame: .wave, size: 48) }
            Text(L.t("Welcome aboard! Your first coworker is walking in below. Hire them, it's on the house.",
                     "歡迎入職！第一位同事正從下面走來，免費雇用吧。"))
                .font(.callout)
        }
        .padding(12)
        .background(RoundedRectangle(cornerRadius: 12).fill(.white.opacity(0.7)))
    }
}
