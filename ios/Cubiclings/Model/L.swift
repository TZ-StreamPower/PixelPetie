import Foundation

/// Two-language strings (English and Traditional Chinese). Kept in code for v0.x;
/// move to a String Catalog before the App Store submission.
enum L {
    /// "en", "zh-Hant", or empty to follow the system (Settings → Language).
    static let languageKey = "language"

    static var isChinese: Bool {
        switch UserDefaults.standard.string(forKey: languageKey) ?? "" {
        case "en": return false
        case "zh-Hant": return true
        default: return Locale.preferredLanguages.first?.hasPrefix("zh") ?? false
        }
    }

    static func t(_ en: String, _ zhHant: String) -> String { isChinese ? zhHant : en }

    static func coins(_ value: Double) -> String {
        let formatter = NumberFormatter()
        formatter.numberStyle = .decimal
        formatter.maximumFractionDigits = value < 100 ? 1 : 0
        formatter.minimumFractionDigits = 0
        return formatter.string(from: NSNumber(value: value)) ?? String(Int(value))
    }

    static func clock(_ seconds: Int) -> String {
        String(format: "%02d:%02d", max(0, seconds) / 60, max(0, seconds) % 60)
    }
}
