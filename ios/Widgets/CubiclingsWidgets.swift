import ActivityKit
import SwiftUI
import WidgetKit

@main
struct CubiclingsWidgets: WidgetBundle {
    var body: some Widget {
        OfficeWidget()
        LockScreenWidget()
        FocusLiveActivity()
    }
}

struct OfficeEntry: TimelineEntry {
    let date: Date
    let snapshot: WidgetSnapshot
}

/// Projects the last snapshot forward: an entry every 15 minutes, plus one when a session ends.
struct OfficeProvider: TimelineProvider {
    func placeholder(in context: Context) -> OfficeEntry { OfficeEntry(date: Date(), snapshot: .preview) }

    func getSnapshot(in context: Context, completion: @escaping (OfficeEntry) -> Void) {
        completion(OfficeEntry(date: Date(), snapshot: context.isPreview ? .preview : (WidgetSnapshot.load() ?? .preview)))
    }

    func getTimeline(in context: Context, completion: @escaping (Timeline<OfficeEntry>) -> Void) {
        let snapshot = WidgetSnapshot.load() ?? .preview
        let now = Date()
        var dates = (0..<8).map { now.addingTimeInterval(Double($0) * 15 * 60) }
        if let end = snapshot.focusEnd, end > now { dates.append(end.addingTimeInterval(1)) }
        let entries = dates.sorted().map { OfficeEntry(date: $0, snapshot: snapshot) }
        completion(Timeline(entries: entries, policy: .after(now.addingTimeInterval(2 * 3600))))
    }
}

struct OfficeWidget: Widget {
    var body: some WidgetConfiguration {
        StaticConfiguration(kind: "office", provider: OfficeProvider()) { entry in
            OfficeWidgetView(entry: entry)
                .containerBackground(Theme.paper, for: .widget)
        }
        .configurationDisplayName(L.t("Office", "辦公室"))
        .description(L.t("Today's pay and your crew.", "今日工資和同事們。"))
        .supportedFamilies([.systemSmall, .systemMedium])
    }
}

struct OfficeWidgetView: View {
    @Environment(\.widgetFamily) private var family
    let entry: OfficeEntry

    var body: some View {
        switch family {
        case .systemMedium: OfficeMediumView(snapshot: entry.snapshot, date: entry.date)
        default:
            OfficeSmallView(snapshot: entry.snapshot, date: entry.date)
        }
    }
}

struct LockScreenWidget: Widget {
    var body: some WidgetConfiguration {
        StaticConfiguration(kind: "lock", provider: OfficeProvider()) { entry in
            LockRectangularView(snapshot: entry.snapshot, date: entry.date)
                .containerBackground(.clear, for: .widget)
        }
        .configurationDisplayName(L.t("Pay check", "工資"))
        .description(L.t("Today's pay and focus status.", "今日工資和專注狀態。"))
        .supportedFamilies([.accessoryRectangular])
    }
}

struct FocusLiveActivity: Widget {
    var body: some WidgetConfiguration {
        ActivityConfiguration(for: FocusActivityAttributes.self) { context in
            FocusActivityView(attributes: context.attributes, state: context.state)
                .activityBackgroundTint(Theme.paper)
        } dynamicIsland: { context in
            let coworker = Coworker(index: UInt8(clamping: context.attributes.coworker))
            let timer = FocusTimerText(start: context.state.start, end: context.state.end,
                                       pausedRemaining: context.state.pausedRemaining)
            return DynamicIsland {
                DynamicIslandExpandedRegion(.leading) {
                    if let c = coworker { SpriteView(coworker: c, frame: .workLeft, size: 44) }
                }
                DynamicIslandExpandedRegion(.trailing) {
                    timer.font(.title2.monospacedDigit().weight(.heavy)).foregroundStyle(Theme.accent)
                }
                DynamicIslandExpandedRegion(.bottom) {
                    Text(L.t("Shift pay ≈ 🪙 \(L.coins(context.state.estimatedPay))",
                             "本輪薪水 ≈ 🪙 \(L.coins(context.state.estimatedPay))"))
                        .font(.caption.monospacedDigit())
                }
            } compactLeading: {
                if let c = coworker { SpriteView(coworker: c, frame: .workLeft, size: 22) }
            } compactTrailing: {
                timer.monospacedDigit().frame(maxWidth: 48).foregroundStyle(Theme.accent)
            } minimal: {
                if let c = coworker { SpriteView(coworker: c, frame: .workLeft, size: 22) }
            }
        }
    }
}
