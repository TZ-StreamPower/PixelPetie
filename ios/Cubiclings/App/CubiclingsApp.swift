import SwiftUI

@main
struct CubiclingsApp: App {
    private static let args = ProcessInfo.processInfo.arguments
    @StateObject private var store: OfficeStore = {
        if args.contains("-demo") || args.contains("-widgets") {
            return OfficeStore.demo(focusing: args.contains("-focus") || args.contains("-widgets"))
        }
        #if DEBUG
        // UI tests: `-reset` starts a brand-new office; `-timeShift N` moves the clock N seconds ahead.
        if args.contains("-reset") {
            try? FileManager.default.removeItem(at: OfficeStore.defaultSaveURL)
            for key in ["tutorialStep", "focusMinutes", "remindersOn"] { UserDefaults.standard.removeObject(forKey: key) }
        }
        if let i = args.firstIndex(of: "-timeShift"), i + 1 < args.count, let shift = TimeInterval(args[i + 1]) {
            return OfficeStore(clock: { Date().addingTimeInterval(shift) })
        }
        #endif
        return OfficeStore()
    }()
    @StateObject private var purchases = Purchases()
    @AppStorage(L.languageKey) private var language = ""
    private let system = SystemIntegration()
    @Environment(\.scenePhase) private var scenePhase

    var body: some Scene {
        WindowGroup {
            Group {
                if Self.args.contains("-widgets") {
                    WidgetGalleryView()
                } else {
                    ContentView()
                }
            }
            .id(language)  // rebuild every string when the language setting changes
            .environmentObject(store)
            .environmentObject(purchases)
            .onAppear {
                if Self.args.contains("-unlock") { purchases.showingUnlock = true }
                if Self.args.contains("-payslip") { store.showingPayslip = true }
                if !Self.args.contains("-demo") && !Self.args.contains("-widgets") {
                    purchases.attach(store)
                    store.hooks = system
                    system.store = store
                    system.focusChanged(store)  // pick up a session that was running before a relaunch
                }
                store.startTicking()
            }
            .onOpenURL { url in
                // Widget "Clock in" button.
                guard url.host == "clockin", !store.focusing, store.tutorial >= .meetCat else { return }
                let minutes = UserDefaults.standard.integer(forKey: "focusMinutes")
                store.startFocus(minutes: minutes > 0 ? minutes : 25)
            }
        }
        .onChange(of: scenePhase) { _, phase in
            switch phase {
            case .active: store.startTicking()
            default: store.stopTicking()
            }
        }
    }
}
