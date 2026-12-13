import SwiftUI

/// Debug-only page (launch argument `-widgets`) that lays out every widget and the Live Activity
/// at their real sizes, so CI can screenshot them without a home screen.
struct WidgetGalleryView: View {
    @EnvironmentObject private var store: OfficeStore

    var body: some View {
        let snapshot = store.widgetSnapshot()
        let now = Date()
        ScrollView {
            VStack(alignment: .leading, spacing: 14) {
                caption(L.t("Dynamic Island", "靈動島"))
                HStack(spacing: 8) {
                    if let c = Coworker(index: UInt8(clamping: store.activityAttributes().coworker)) {
                        SpriteView(coworker: c, frame: .workLeft, size: 22)
                    }
                    Spacer()
                    FocusTimerText(start: store.activityState().start, end: store.activityState().end, pausedRemaining: nil)
                        .monospacedDigit().foregroundStyle(Theme.accent)
                }
                .font(.subheadline.weight(.semibold))
                .padding(.horizontal, 14)
                .frame(width: 250, height: 37)
                .background(Capsule().fill(.black))
                .frame(maxWidth: .infinity)

                caption(L.t("Lock screen Live Activity", "鎖定畫面即時動態"))
                FocusActivityView(attributes: store.activityAttributes(), state: store.activityState())
                    .background(RoundedRectangle(cornerRadius: 22).fill(Theme.paper))

                caption(L.t("Home screen widgets", "主畫面小工具"))
                HStack(alignment: .top, spacing: 14) {
                    OfficeSmallView(snapshot: snapshot, date: now)
                        .padding(14)
                        .frame(width: 158, height: 158)
                        .background(RoundedRectangle(cornerRadius: 22).fill(Theme.paper))
                    LockRectangularView(snapshot: snapshot, date: now)
                        .foregroundStyle(.white)
                        .padding(8)
                        .frame(width: 160, height: 72)
                        .background(RoundedRectangle(cornerRadius: 12).fill(.white.opacity(0.15)))
                }
                OfficeMediumView(snapshot: snapshot, date: now)
                    .padding(14)
                    .frame(width: 338, height: 158)
                    .background(RoundedRectangle(cornerRadius: 22).fill(Theme.paper))
            }
            .padding(20)
        }
        .background(LinearGradient(colors: [Color(red: 0.25, green: 0.30, blue: 0.50), Color(red: 0.55, green: 0.40, blue: 0.55)],
                                   startPoint: .top, endPoint: .bottom).ignoresSafeArea())
    }

    private func caption(_ text: String) -> some View {
        Text(text).font(.caption.weight(.semibold)).foregroundStyle(.white.opacity(0.8))
    }
}
