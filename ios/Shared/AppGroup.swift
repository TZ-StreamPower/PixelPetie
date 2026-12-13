import Foundation

/// Storage shared by the app and its widget extension.
enum AppGroup {
    static let id = "group.com.pixelpetie.cubiclings"

    /// Nil when the build carries no app-group entitlement (unsigned CI builds).
    static var container: URL? {
        FileManager.default.containerURL(forSecurityApplicationGroupIdentifier: id)
    }

    /// Deep link the widgets use to clock in.
    static let clockInURL = URL(string: "cubiclings://clockin")!
}
