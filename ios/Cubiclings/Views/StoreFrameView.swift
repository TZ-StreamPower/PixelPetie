import SwiftUI

/// App Store screenshots with captions (launch argument `-store N`, N = 1…5). The real screens are
/// embedded at a smaller scale under a two-line caption, so CI can produce upload-ready images.
struct StoreFrameView: View {
    @EnvironmentObject private var store: OfficeStore
    let page: Int

    private var caption: (title: String, subtitle: String) {
        switch page {
        case 1: return (L.t("Focus pays. Literally.", "專注就有薪水"),
                        L.t("Every focused minute pays your crew", "每專注一分鐘，同事們就領一分鐘薪水"))
        case 2: return (L.t("Hire a pixel crew", "雇用你的像素同事"),
                        L.t("18 coworkers, each with a work style", "18 位同事，捲王、摸魚各有個性"))
        case 3: return (L.t("Job hop to bigger offices", "一路跳槽到自己開公司"),
                        L.t("Garage to startup to your own firm", "車庫、新創、大廠，最後自己當老闆"))
        case 4: return (L.t("Share today's payslip", "分享今日工資條"),
                        L.t("With a one-liner from your coworkers", "還有同事的一句吐槽"))
        default: return (L.t("On your Lock Screen", "鎖定畫面也看得到"),
                         L.t("Live Activity, Dynamic Island and widgets", "即時動態、靈動島和小工具"))
        }
    }

    private var background: LinearGradient {
        let colors: [Color] = page == 3
            ? [Color(red: 0.16, green: 0.18, blue: 0.36), Color(red: 0.36, green: 0.30, blue: 0.52)]
            : [Theme.accent, Color(red: 0.97, green: 0.62, blue: 0.48)]
        return LinearGradient(colors: colors, startPoint: .top, endPoint: .bottom)
    }

    var body: some View {
        GeometryReader { geo in
            VStack(spacing: 10) {
                Text(caption.title)
                    .font(.system(size: 40, weight: .black, design: .rounded))
                    .multilineTextAlignment(.center)
                    .minimumScaleFactor(0.6)
                Text(caption.subtitle)
                    .font(.system(size: 19, weight: .semibold, design: .rounded))
                    .multilineTextAlignment(.center)
                    .opacity(0.9)
                screen
                    .frame(width: geo.size.width, height: geo.size.height)
                    .clipShape(RoundedRectangle(cornerRadius: 44))
                    .overlay(RoundedRectangle(cornerRadius: 44).stroke(Theme.ink, lineWidth: 8))
                    .scaleEffect(0.78, anchor: .top)
                    .frame(width: geo.size.width, height: geo.size.height * 0.78, alignment: .top)
                    .shadow(color: .black.opacity(0.25), radius: 18, y: 10)
                    .allowsHitTesting(false)
            }
            .padding(.top, geo.safeAreaInsets.top > 0 ? 8 : 24)
            .foregroundStyle(.white)
            .frame(width: geo.size.width, height: geo.size.height, alignment: .top)
        }
        .background(background.ignoresSafeArea())
    }

    @ViewBuilder
    private var screen: some View {
        switch page {
        case 4:
            ZStack {
                Theme.paper
                PayslipCard(data: store.payslipData()).scaleEffect(1.05)
            }
        case 5:
            WidgetGalleryView()
        case 3:
            ContentView().environment(\.storeShowsHop, true).padding(.top, 56).background(Theme.paper)
        default:
            // Leave room for the frame's rounded top, where a status bar would be.
            ContentView().padding(.top, 56).background(Theme.paper)
        }
    }
}

private struct StoreShowsHopKey: EnvironmentKey { static let defaultValue = false }

extension EnvironmentValues {
    /// Scrolls the office to the job-hop card for the store screenshot.
    var storeShowsHop: Bool {
        get { self[StoreShowsHopKey.self] }
        set { self[StoreShowsHopKey.self] = newValue }
    }
}
