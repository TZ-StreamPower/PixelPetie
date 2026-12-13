import ActivityKit
import Foundation
import UserNotifications
import WidgetKit

/// Everything outside the app's own window: Live Activity, local notifications, widgets.
/// OfficeStore calls these hooks; tests and the demo office run without them.
@MainActor
protocol OfficeStoreHooks: AnyObject {
    func focusChanged(_ store: OfficeStore)
    func officeChanged(_ store: OfficeStore)
}

@MainActor
final class SystemIntegration: OfficeStoreHooks {
    private let notifications = UNUserNotificationCenter.current()
    private let foregroundBanners = ForegroundBanners()
    weak var store: OfficeStore?

    init() {
        notifications.delegate = foregroundBanners
        foregroundBanners.onOpenPayslip = { [weak self] in
            Task { @MainActor in self?.store?.showingPayslip = true }
        }
    }

    func focusChanged(_ store: OfficeStore) {
        syncLiveActivity(store)
        syncShiftEndReminder(store)
        officeChanged(store)
    }

    func officeChanged(_ store: OfficeStore) {
        store.widgetSnapshot().write()
        WidgetCenter.shared.reloadAllTimelines()
    }

    // MARK: - Live Activity

    private func syncLiveActivity(_ store: OfficeStore) {
        let running = Activity<FocusActivityAttributes>.activities
        guard store.focusing else {
            for activity in running {
                Task { await activity.end(nil, dismissalPolicy: .immediate) }
            }
            return
        }
        let state = store.activityState()
        let content = ActivityContent(state: state, staleDate: state.end.addingTimeInterval(60))
        if let activity = running.first {
            Task { await activity.update(content) }
            return
        }
        guard ActivityAuthorizationInfo().areActivitiesEnabled else { return }
        _ = try? Activity<FocusActivityAttributes>.request(attributes: store.activityAttributes(), content: content, pushType: nil)
    }

    // MARK: - Notifications

    private static let shiftEndID = "shift-end"
    nonisolated static let payslipID = "daily-payslip"

    private func syncShiftEndReminder(_ store: OfficeStore) {
        notifications.removePendingNotificationRequests(withIdentifiers: [Self.shiftEndID])
        guard store.focusing, !store.paused, store.focusRemaining > 0 else { return }
        let content = UNMutableNotificationContent()
        content.title = L.t("Shift over!", "下班囉！")
        content.body = L.t("Your crew earned about 🪙 \(L.coins(store.activityState().estimatedPay)) this session.",
                           "這一輪同事們大約賺了 🪙 \(L.coins(store.activityState().estimatedPay))。")
        content.sound = .default
        let trigger = UNTimeIntervalNotificationTrigger(timeInterval: TimeInterval(store.focusRemaining), repeats: false)
        notifications.add(UNNotificationRequest(identifier: Self.shiftEndID, content: content, trigger: trigger))
    }

    /// Asks once, then schedules the daily payslip reminder (default 18:30 local, at most one a day).
    func enableReminders(hour: Int = 18, minute: Int = 30) async -> Bool {
        let granted = (try? await notifications.requestAuthorization(options: [.alert, .sound, .badge])) ?? false
        guard granted else { return false }
        let content = UNMutableNotificationContent()
        content.title = L.t("Clock-out time", "下班時間到")
        content.body = L.t("Your payslip is ready. See who carried the team today.",
                           "今日工資條已生成，看看今天誰最捲。")
        content.sound = .default
        var when = DateComponents()
        when.hour = hour
        when.minute = minute
        let trigger = UNCalendarNotificationTrigger(dateMatching: when, repeats: true)
        try? await notifications.add(UNNotificationRequest(identifier: Self.payslipID, content: content, trigger: trigger))
        return true
    }
}

extension SystemIntegration {
    func disableReminders() {
        UNUserNotificationCenter.current().removePendingNotificationRequests(withIdentifiers: [Self.payslipID])
    }
}

/// Shows our notifications as banners even while the app is open.
private final class ForegroundBanners: NSObject, UNUserNotificationCenterDelegate {
    var onOpenPayslip: (() -> Void)?

    /// Tapping the daily reminder opens today's payslip.
    func userNotificationCenter(_ center: UNUserNotificationCenter, didReceive response: UNNotificationResponse,
                                withCompletionHandler completionHandler: @escaping () -> Void) {
        if response.notification.request.identifier == SystemIntegration.payslipID { onOpenPayslip?() }
        completionHandler()
    }

    func userNotificationCenter(_ center: UNUserNotificationCenter, willPresent notification: UNNotification,
                                withCompletionHandler completionHandler: @escaping (UNNotificationPresentationOptions) -> Void) {
        completionHandler([.banner, .sound])
    }
}
