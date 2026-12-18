import Foundation
#if canImport(ActivityKit)
import ActivityKit
#endif

/// Lock-screen Live Activity and Dynamic Island for a running focus session.
struct FocusActivityAttributes: Codable, Hashable {
    struct ContentState: Codable, Hashable {
        var start: Date
        var end: Date
        /// Seconds left when paused; nil while the clock runs.
        var pausedRemaining: Int?
        /// Pay for the whole session if it runs to the end, full-attendance bonus included.
        var estimatedPay: Double
    }

    var coworker: Int
    var companyEn: String
    var companyZh: String

    var companyName: String { L.pick(companyEn, companyZh) }
}

#if canImport(ActivityKit)
extension FocusActivityAttributes: ActivityAttributes {}
#endif
