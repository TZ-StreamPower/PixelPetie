import SwiftUI

enum Links {
    // Served by GitHub Pages from site/ (.github/workflows/pages.yml). If the repo goes private
    // on a free plan, Pages stops: move site/ to another host and update these.
    static let privacy = URL(string: "https://tz-streampower.github.io/PixelPetie/privacy.html")!
    static let contact = URL(string: "https://tz-streampower.github.io/PixelPetie/support.html")!
}

/// PRD 4.10: shift length, clock-out reminder, sound, language, purchases, policies.
struct SettingsView: View {
    @EnvironmentObject private var store: OfficeStore
    @EnvironmentObject private var purchases: Purchases
    @Environment(\.dismiss) private var dismiss

    @AppStorage("focusMinutes") private var minutes = 25
    @AppStorage("remindersOn") private var remindersOn = false
    @AppStorage("payslipMinuteOfDay") private var payslipMinute = 18 * 60 + 30
    @AppStorage("soundOn") private var soundOn = true
    @AppStorage(L.languageKey) private var language = ""
    @State private var showingUnlock = false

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
                Section(L.t("Shifts", "上班")) {
                    Picker(L.t("Default shift", "預設時長"), selection: $minutes) {
                        ForEach([15, 25, 45, 60], id: \.self) { Text(L.t("\($0) min", "\($0) 分鐘")).tag($0) }
                    }
                    Toggle(L.t("Payslip reminder", "工資條提醒"), isOn: $remindersOn)
                        .onChange(of: remindersOn) { _, _ in syncReminders() }
                    if remindersOn {
                        DatePicker(L.t("Clock-out time", "下班時間"), selection: reminderTime, displayedComponents: .hourAndMinute)
                    }
                    Toggle(L.t("Sound effects", "音效"), isOn: $soundOn)
                }
                Section(L.t("Language", "語言")) {
                    Picker(L.t("Language", "語言"), selection: $language) {
                        Text(L.t("Follow system", "跟隨系統")).tag("")
                        Text("English").tag("en")
                        Text("繁體中文").tag("zh-Hant")
                    }
                    .pickerStyle(.inline)
                    .labelsHidden()
                }
                Section(L.t("Purchases", "購買")) {
                    Button(store.fullGame ? L.t("Full game ✓", "完整版 ✓") : L.t("Unlock the full game", "解鎖完整版")) {
                        showingUnlock = true
                    }
                    Button(store.pantryPack ? L.t("Pantry Pals pack ✓", "茶水間同事包 ✓") : L.t("Coworker pack: Pantry Pals", "同事包：茶水間夥伴")) {
                        showingUnlock = true
                    }
                    Button(store.remoteCrewPack ? L.t("Remote Crew pack ✓", "遠端小組同事包 ✓") : L.t("Coworker pack: Remote Crew", "同事包：遠端小組")) {
                        showingUnlock = true
                    }
                    Button(L.t("Restore purchases", "恢復購買")) { Task { await purchases.restore() } }
                    if let message = purchases.message { Text(message).font(.footnote) }
                    if store.supporter {
                        Text(L.t("Thank you for supporting Cubiclings ♥", "謝謝你支持卷王小崽 ♥")).font(.footnote)
                    }
                }
                Section {
                    Link(L.t("Privacy policy", "隱私權政策"), destination: Links.privacy)
                    Link(L.t("Contact us", "聯絡我們"), destination: Links.contact)
                    LabeledContent(L.t("Version", "版本"),
                                   value: Bundle.main.object(forInfoDictionaryKey: "CFBundleShortVersionString") as? String ?? "")
                }
            }
            .navigationTitle(L.t("Settings", "設定"))
            .navigationBarTitleDisplayMode(.inline)
            .toolbar {
                ToolbarItem(placement: .confirmationAction) { Button(L.t("Done", "完成")) { dismiss() } }
            }
            .sheet(isPresented: $showingUnlock) { UnlockView() }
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
