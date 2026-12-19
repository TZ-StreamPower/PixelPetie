import SwiftUI

@main
struct CubiclingsApp: App {
    private static let args = ProcessInfo.processInfo.arguments
    /// `-store N`: a captioned App Store screenshot page.
    private static var storePage: Int? {
        guard let i = args.firstIndex(of: "-store"), i + 1 < args.count else { return nil }
        return Int(args[i + 1])
    }
    /// `-company N`: the demo office's company tier (0…4), for screenshots of each office.
    private static var demoCompany: Int {
        guard let i = args.firstIndex(of: "-company"), i + 1 < args.count, let n = Int(args[i + 1]) else { return 1 }
        return n
    }
    @StateObject private var store: OfficeStore = {
        if args.contains("-demo") || args.contains("-widgets") || args.contains("-store") {
            let page = Self.storePage ?? 0
            return OfficeStore.demo(focusing: args.contains("-focus") || args.contains("-widgets") || page == 1 || page == 5,
                                    rich: page == 3, company: Self.demoCompany)
        }
        #if DEBUG
        // UI tests: `-reset` starts a brand-new office; `-timeShift N` moves the clock N seconds ahead.
        if args.contains("-reset") {
            try? FileManager.default.removeItem(at: OfficeStore.defaultSaveURL)
            try? FileManager.default.removeItem(at: OfficeStore.defaultSaveURL.deletingLastPathComponent()
                .appendingPathComponent("orders.json"))
            for key in ["tutorialStep", "focusMinutes", "remindersOn", OfficeStore.tipsKey] { UserDefaults.standard.removeObject(forKey: key) }
        }
        var shift: TimeInterval = 0
        if let i = args.firstIndex(of: "-timeShift"), i + 1 < args.count, let s = TimeInterval(args[i + 1]) { shift = s }
        // `-morning`: run the clock 12 hours behind in the afternoon, so a test's few-hour jumps stay
        // on the same local day whatever time CI runs (crossing midnight resets today's payslip).
        if args.contains("-morning"), Calendar.current.component(.hour, from: Date()) >= 12 { shift -= 12 * 3600 }
        if shift != 0 {
            let offset = shift
            return OfficeStore(clock: { Date().addingTimeInterval(offset) })
        }
        #endif
        return OfficeStore()
    }()
    @StateObject private var purchases = Purchases()
    @StateObject private var skins = SkinManager(forced: SkinManager.launchSkin())
    @AppStorage(L.languageKey) private var language = ""
    private let system = SystemIntegration()
    @Environment(\.scenePhase) private var scenePhase

    var body: some Scene {
        WindowGroup {
            Group {
                if let page = Self.storePage {
                    StoreFrameView(page: page)
                } else if Self.args.contains("-widgets") {
                    WidgetGalleryView()
                } else {
                    ContentView()
                }
            }
            .id(language)  // rebuild every string when the language setting changes
            // Pixel layouts stay legible up to accessibility sizes; beyond that they'd overflow.
            .dynamicTypeSize(...DynamicTypeSize.accessibility2)
            .environmentObject(store)
            .environmentObject(purchases)
            .environmentObject(skins)
            .onAppear {
                if Self.args.contains("-unlock") { purchases.showingUnlock = true }
                if Self.args.contains("-payslip") { store.showingPayslip = true }
                // `-moving T`: the job-hop animation held at T seconds, over the demo office.
                if let i = Self.args.firstIndex(of: "-moving"), i + 1 < Self.args.count, let t = Double(Self.args[i + 1]) {
                    store.previewMove(at: t)
                }
                if !Self.args.contains("-demo") && !Self.args.contains("-widgets") && Self.storePage == nil {
                    purchases.attach(store, skins: skins)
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
