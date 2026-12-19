import SwiftUI

/// Main-screen card: how many orders are open and how many paid closes are left today.
struct WorkOrdersCard: View {
    @EnvironmentObject private var store: OfficeStore
    @Environment(\.skin) private var skin
    @State private var showingBoard = false

    var body: some View {
        let open = store.orders.open.count
        let left = store.ordersLeftToday
        Button { showingBoard = true } label: {
            HStack(spacing: 12) {
                Image(systemName: "checklist").font(.title3.bold()).foregroundStyle(skin.palette.cta)
                    .accessibilityHidden(true)
                VStack(alignment: .leading, spacing: 2) {
                    Text(L.t("Work orders")).skinFont(17, relativeTo: .headline)
                    Text(open == 0 ? L.t("Add a to-do. Close it for a bonus.") : L.t("\(open) open"))
                        .skinFont(12, relativeTo: .caption).foregroundStyle(skin.palette.muted)
                }
                Spacer()
                Text(left > 0 ? L.t("Bonus 🪙 \(L.coins(store.orderBonus)) · \(left) left today")
                              : L.t("Today's bonuses claimed"))
                    .skinFont(12, relativeTo: .caption)
                    .multilineTextAlignment(.trailing)
                Image(systemName: "chevron.right").font(.caption.bold()).accessibilityHidden(true)
            }
            .foregroundStyle(skin.theme.panel.isWindow ? .black : skin.palette.body)
            .skinPanel(title: skin.theme.panel.isWindow ? L.t("Work orders") : nil, icon: "✅")
        }
        .buttonStyle(.plain)
        .accessibilityIdentifier("workOrders")
        .sheet(isPresented: $showingBoard) { WorkOrdersView() }
    }
}

/// The board itself: add to-dos, tick them off, swipe to delete.
struct WorkOrdersView: View {
    @EnvironmentObject private var store: OfficeStore
    @Environment(\.dismiss) private var dismiss
    @State private var draft = ""
    @FocusState private var typing: Bool

    var body: some View {
        let now = Date()
        let open = store.orders.open
        let done = store.orders.closedToday(now: now)
        NavigationStack {
            List {
                Section {
                    HStack {
                        TextField(L.t("New work order"), text: $draft)
                            .focused($typing)
                            .submitLabel(.done)
                            .onSubmit(add)
                            .accessibilityIdentifier("newOrder")
                        Button(action: add) { Image(systemName: "plus.circle.fill").font(.title2) }
                            .disabled(draft.trimmingCharacters(in: .whitespaces).isEmpty)
                            .accessibilityLabel(L.t("Add"))
                            .accessibilityIdentifier("addOrder")
                    }
                } footer: {
                    Text(L.t("The first \(store.ordersPerDay) orders you close each day pay 🪙 \(L.coins(store.orderBonus)) each: \(store.ordersLeftToday) left today. The bonus grows with your team."))
                }
                if !open.isEmpty {
                    Section(L.t("Open")) {
                        ForEach(open) { order in
                            Button { close(order) } label: {
                                Label {
                                    Text(order.title)
                                } icon: {
                                    Image(systemName: "circle").foregroundStyle(Theme.accent)
                                }
                            }
                            .accessibilityHint(L.t("Closes the order"))
                            .swipeActions {
                                Button(L.t("Delete"), role: .destructive) { store.removeOrder(order.id) }
                            }
                        }
                    }
                }
                if !done.isEmpty {
                    Section(L.t("Closed today")) {
                        ForEach(done) { order in
                            HStack {
                                Label {
                                    Text(order.title).strikethrough().opacity(0.6)
                                } icon: {
                                    Image(systemName: "checkmark.circle.fill").foregroundStyle(.green)
                                }
                                Spacer()
                                if order.bonus > 0 {
                                    Text(verbatim: "+🪙 " + L.coins(order.bonus)).font(.caption.monospaced())
                                }
                            }
                            .accessibilityElement(children: .combine)
                        }
                    }
                }
            }
            .scrollContentBackground(.hidden)
            .background(Theme.paper.ignoresSafeArea())
            .foregroundStyle(Theme.ink)
            .navigationTitle(L.t("Work orders"))
            .navigationBarTitleDisplayMode(.inline)
            .toolbar {
                ToolbarItem(placement: .confirmationAction) { Button(L.t("Done")) { dismiss() } }
            }
            .overlay(alignment: .bottom) { toast }
            .animation(.default, value: store.orders.items)
            .animation(.default, value: store.lastOrderBonus)
            .onAppear { store.lastOrderBonus = nil }
        }
    }

    @ViewBuilder
    private var toast: some View {
        if let bonus = store.lastOrderBonus {
            Text(bonus > 0 ? L.t("Order closed! +🪙 \(L.coins(bonus))")
                           : L.t("Order closed. Today's bonuses are claimed; more tomorrow."))
                .font(.callout.weight(.semibold))
                .padding(.horizontal, 16).padding(.vertical, 10)
                .background(Capsule().fill(.white))
                .shadow(radius: 4)
                .padding(.bottom, 24)
                .transition(.move(edge: .bottom).combined(with: .opacity))
                .accessibilityAddTraits(.updatesFrequently)
        }
    }

    private func add() {
        if store.addOrder(draft) { draft = "" }
        typing = true
    }

    private func close(_ order: WorkOrder) {
        guard store.closeOrder(order.id) != nil else { return }
        let shown = store.lastOrderBonus
        Task { @MainActor in
            try? await Task.sleep(for: .seconds(2.5))
            if store.lastOrderBonus == shown { store.lastOrderBonus = nil }
        }
    }
}
