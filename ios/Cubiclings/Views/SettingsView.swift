import SwiftUI

enum Links {
    // Served by GitHub Pages from site/ (.github/workflows/pages.yml). If the repo goes private
    // on a free plan, Pages stops: move site/ to another host and update these.
    static let privacy = URL(string: "https://tz-streampower.github.io/PixelPetie/privacy.html")!
    static let contact = URL(string: "https://tz-streampower.github.io/PixelPetie/support.html")!
}

/// PRD 4.10: shift length, clock-out reminder, sound, haptics, language, purchases, policies.
struct SettingsView: View {
    @EnvironmentObject private var store: OfficeStore
    @EnvironmentObject private var purchases: Purchases
    @Environment(\.dismiss) private var dismiss

    @AppStorage("focusMinutes") private var minutes = 25
    @AppStorage("remindersOn") private var remindersOn = false
    @AppStorage("payslipMinuteOfDay") private var payslipMinute = 18 * 60 + 30
    @AppStorage("soundOn") private var soundOn = true
    @AppStorage(Haptics.settingKey) private var hapticsOn = true
    @AppStorage(L.languageKey) private var language = ""
    @State private var showingUnlock = false
    @State private var showingSkins = false

    private var reminderTime: Binding<Date> {
        Binding {
            Calendar.current.date(bySettingHour: payslipMinute / 60, minute: payslipMinute % 60, second: 0, of: Date()) ?? Date()
        } set: { date in
            let c = Calendar.current.dateComponents([.hour, .minute], from: date)
            payslipMinute = (c.hour ?? 18) * 60 + (c.minute ?? 30)
            syncReminders()
        }
    }

    var body: some View {
        NavigationStack {
            Form {
                Section(L.t("Shifts")) {
                    Picker(L.t("Default shift"), selection: $minutes) {
                        ForEach([15, 25, 45, 60], id: \.self) { Text(L.t("\($0) min")).tag($0) }
                    }
                    Toggle(L.t("Payslip reminder"), isOn: $remindersOn)
                        .onChange(of: remindersOn) { _, _ in syncReminders() }
                    if remindersOn {
                        DatePicker(L.t("Clock-out time"), selection: reminderTime, displayedComponents: .hourAndMinute)
                    }
                    Toggle(L.t("Sound effects"), isOn: $soundOn)
                    Toggle(L.t("Haptics"), isOn: $hapticsOn)
                }
                Section(L.t("Language")) {
                    Picker(L.t("Language"), selection: $language) {
                        Text(L.t("Follow system")).tag("")
                        Text(verbatim: "English").tag("en")
                        Text(verbatim: "繁體中文").tag("zh-Hant")
                    }
                    .pickerStyle(.inline)
                    .labelsHidden()
                }
                Section(L.t("Purchases")) {
                    Button(store.fullGame ? L.t("Full game ✓") : L.t("Unlock the full game")) {
                        showingUnlock = true
                    }
                    Button(store.pantryPack ? L.t("Pantry Pals pack ✓") : L.t("Coworker pack: Pantry Pals")) {
                        showingUnlock = true
                    }
                    Button(store.remoteCrewPack ? L.t("Remote Crew pack ✓") : L.t("Coworker pack: Remote Crew")) {
                        showingUnlock = true
                    }
                    Button(L.t("Home screen skins")) { showingSkins = true }
                        .accessibilityIdentifier("settingsSkins")
                    Button(L.t("Restore purchases")) { Task { await purchases.restore() } }
                    if let message = purchases.message { Text(message).font(.footnote) }
                    if store.supporter {
                        Text(L.t("Thank you for supporting Cubiclings ♥")).font(.footnote)
                    }
                }
                Section {
                    Button(L.t("Show tips again")) {
                        store.resetTips()
                        dismiss()
                    }
                    .accessibilityIdentifier("resetTips")
                }
                Section {
                    Link(L.t("Privacy policy"), destination: Links.privacy)
                    Link(L.t("Contact us"), destination: Links.contact)
                    LabeledContent(L.t("Version"),
                                   value: Bundle.main.object(forInfoDictionaryKey: "CFBundleShortVersionString") as? String ?? "")
                }
            }
            .navigationTitle(L.t("Settings"))
            .navigationBarTitleDisplayMode(.inline)
            .toolbar {
                ToolbarItem(placement: .confirmationAction) { Button(L.t("Done")) { dismiss() } }
            }
            .sheet(isPresented: $showingUnlock) { UnlockView() }
            .sheet(isPresented: $showingSkins) { SkinShopView() }
        }
    }

    private func syncReminders() {
        guard let system = store.hooks as? SystemIntegration else { return }
        if remindersOn {
            Task {
                let ok = await system.enableReminders(hour: payslipMinute / 60, minute: payslipMinute % 60)
                if !ok { remindersOn = false }
            }
        } else {
            system.disableReminders()
        }
    }
}
