import Foundation

/// App strings live in the String Catalog `Shared/Localizable.xcstrings` (English source, Traditional Chinese).
/// Use `L.t("English text \(value)")`: the English literal is the catalog key, interpolations become
/// `%@` / `%lld` placeholders. `tools/check_strings.py` (CI) fails when a key has no zh-Hant entry.
///
/// Lookups go through the chosen language's .lproj bundle rather than the system's, because the app
/// has its own language setting (Settings → Language) that can differ from the device language.
enum L {
    /// "en", "zh-Hant", or empty to follow the system (Settings → Language).
    static let languageKey = "language"
    static let languages = ["en", "zh-Hant"]

    /// The language the app shows right now.
    static var language: String {
        let chosen = UserDefaults.standard.string(forKey: languageKey) ?? ""
        if languages.contains(chosen) { return chosen }
        // Any Chinese system language gets Traditional Chinese, the only Chinese the app has.
        return Locale.preferredLanguages.first?.hasPrefix("zh") == true ? "zh-Hant" : "en"
    }

    static var isChinese: Bool { language == "zh-Hant" }

    static func t(_ resource: LocalizedStringResource) -> String { t(resource, language: language) }

    static func t(_ resource: LocalizedStringResource, language: String) -> String {
        let locale = Locale(identifier: language)
        guard let path = Bundle.main.path(forResource: language, ofType: "lproj"), let bundle = Bundle(path: path) else {
            // No table for this language (English may have none when every key is its own English text):
            // a table that doesn't exist makes Foundation fall back to the English default value.
            return String(localized: resource.defaultValue, table: "NoSuchTable", bundle: .main, locale: locale)
        }
        return String(localized: resource.defaultValue, table: resource.table, bundle: bundle, locale: locale)
    }

    /// Picks between English and Traditional Chinese text that comes from the shared C++ core
    /// (company names, job titles), which the desktop and firmware builds use too.
    static func pick(_ en: String, _ zhHant: String) -> String { isChinese ? zhHant : en }

    /// "10%". Interpolate it rather than writing a literal % in a catalog key.
    static func percent(_ value: Int) -> String { "\(value)%" }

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
