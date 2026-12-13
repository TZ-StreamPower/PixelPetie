import SwiftUI

@main
struct CubiclingsApp: App {
    @StateObject private var store = OfficeStore()
    @Environment(\.scenePhase) private var scenePhase

    var body: some Scene {
        WindowGroup {
            ContentView()
                .environmentObject(store)
                .onAppear { store.startTicking() }
        }
        .onChange(of: scenePhase) { _, phase in
            switch phase {
            case .active: store.startTicking()
            default: store.stopTicking()
            }
        }
    }
}
