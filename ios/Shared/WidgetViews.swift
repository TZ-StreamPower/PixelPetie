import SwiftUI
import WidgetKit

// Plain SwiftUI views for the widgets and the Live Activity. They live in Shared so the app
// can also show them in its debug gallery (launch argument `-widgets`) for screenshots.

/// Remaining time that the system keeps counting down on its own.
struct FocusTimerText: View {
    let start: Date
    let end: Date
    let pausedRemaining: Int?

    var body: some View {
        if let left = pausedRemaining {
            Text(L.clock(left))
        } else {
            Text(timerInterval: start...max(start, end), countsDown: true)
        }
    }
}

struct CoinLabel: View {
    let value: Double
    var font: Font = .headline

    var body: some View {
        HStack(spacing: 3) {
            Text("🪙").font(font)
            Text(L.coins(value)).font(font.monospacedDigit()).minimumScaleFactor(0.6).lineLimit(1)
        }
    }
}

/// Home screen, small: today's pay and one coworker.
struct OfficeSmallView: View {
    let snapshot: WidgetSnapshot
    let date: Date

    var body: some View {
        let est = snapshot.estimate(at: date)
        let focusing = snapshot.isFocusing(at: date)
        VStack(alignment: .leading, spacing: 4) {
            Text(snapshot.companyName).font(.caption2.weight(.heavy)).lineLimit(1)
            Spacer(minLength: 0)
            if let c = Coworker(index: UInt8(clamping: snapshot.featured)) {
                SpriteView(coworker: c, frame: focusing ? .workLeft : .idle, size: 56)
                    .frame(maxWidth: .infinity)
            }
            Spacer(minLength: 0)
            Text(L.t("Today", "今日")).font(.caption2).opacity(0.7)
            CoinLabel(value: est.today, font: .title3.weight(.heavy))
            if focusing, let start = snapshot.focusStart, let end = snapshot.focusEnd {
                FocusTimerText(start: start, end: end, pausedRemaining: nil)
                    .font(.caption.monospacedDigit().weight(.semibold))
                    .foregroundStyle(Theme.accent)
            }
        }
        .foregroundStyle(Theme.ink)
    }
}

/// Home screen, medium: the office in miniature, today's pay, and a clock-in button.
struct OfficeMediumView: View {
    let snapshot: WidgetSnapshot
    let date: Date

    var body: some View {
        let est = snapshot.estimate(at: date)
        let focusing = snapshot.isFocusing(at: date) || snapshot.pausedRemaining != nil
        HStack(spacing: 12) {
            ZStack(alignment: .bottom) {
                OfficeBackdrop(hour: Calendar.current.component(.hour, from: date))
                LazyVGrid(columns: Array(repeating: GridItem(.flexible(), spacing: 2), count: 3), spacing: 2) {
                    ForEach(Array(snapshot.desks.prefix(6).enumerated()), id: \.offset) { i, index in
                        if let c = Coworker(index: UInt8(clamping: index)) {
                            SpriteView(coworker: c, frame: focusing ? (i % 2 == 0 ? .workLeft : .workRight) : .idle,
                                       size: 36)
                        }
                    }
                }
                .padding(4)
            }
            .clipShape(RoundedRectangle(cornerRadius: 10))
            VStack(alignment: .leading, spacing: 6) {
                Text(snapshot.companyName).font(.caption.weight(.heavy)).lineLimit(1)
                CoinLabel(value: est.today, font: .title2.weight(.heavy))
                Text(L.t("today", "今日工資")).font(.caption2).opacity(0.7)
                Spacer(minLength: 0)
                if let start = snapshot.focusStart, let end = snapshot.focusEnd, snapshot.isFocusing(at: date) {
                    FocusTimerText(start: start, end: end, pausedRemaining: nil)
                        .font(.headline.monospacedDigit())
                        .foregroundStyle(Theme.accent)
                } else if let left = snapshot.pausedRemaining {
                    Text(L.t("Paused · \(L.clock(left))", "暫停 · \(L.clock(left))")).font(.caption.monospacedDigit())
                } else {
                    Link(destination: AppGroup.clockInURL) {
                        Text(L.t("Clock in", "上班"))
                            .font(.subheadline.weight(.heavy))
                            .foregroundStyle(.white)
                            .frame(maxWidth: .infinity)
                            .padding(.vertical, 6)
                            .background(Capsule().fill(Theme.accent))
                    }
                }
            }
        }
        .foregroundStyle(Theme.ink)
    }
}

/// Lock screen, rectangular: today's pay and whether you're on the clock.
struct LockRectangularView: View {
    let snapshot: WidgetSnapshot
    let date: Date

    var body: some View {
        let est = snapshot.estimate(at: date)
        VStack(alignment: .leading, spacing: 1) {
            Text("Cubiclings").font(.caption2.weight(.heavy)).widgetAccentable()
            CoinLabel(value: est.today, font: .headline)
            if let start = snapshot.focusStart, let end = snapshot.focusEnd, snapshot.isFocusing(at: date) {
                HStack(spacing: 4) {
                    Text(L.t("Focusing", "專注中"))
                    FocusTimerText(start: start, end: end, pausedRemaining: nil).monospacedDigit()
                }
                .font(.caption)
            } else {
                Text(snapshot.pausedRemaining != nil ? L.t("Paused", "暫停中") : L.t("Off the clock", "下班中"))
                    .font(.caption)
            }
        }
        .frame(maxWidth: .infinity, alignment: .leading)
    }
}

/// Live Activity on the lock screen (and the expanded Dynamic Island body).
struct FocusActivityView: View {
    let attributes: FocusActivityAttributes
    let state: FocusActivityAttributes.ContentState

    var body: some View {
        HStack(spacing: 12) {
            if let c = Coworker(index: UInt8(clamping: attributes.coworker)) {
                SpriteView(coworker: c, frame: state.pausedRemaining == nil ? .workLeft : .sleep, size: 52)
            }
            VStack(alignment: .leading, spacing: 4) {
                HStack {
                    Text(attributes.companyName).font(.caption.weight(.heavy))
                    Spacer()
                    Text(state.pausedRemaining == nil ? L.t("On the clock", "上班中") : L.t("Paused", "暫停中"))
                        .font(.caption2).opacity(0.7)
                }
                FocusTimerText(start: state.start, end: state.end, pausedRemaining: state.pausedRemaining)
                    .font(.system(size: 30, weight: .heavy, design: .monospaced))
                Text(L.t("Shift pay ≈ 🪙 \(L.coins(state.estimatedPay))", "本輪薪水 ≈ 🪙 \(L.coins(state.estimatedPay))"))
                    .font(.caption.monospacedDigit())
            }
        }
        .padding(14)
        .foregroundStyle(Theme.ink)
    }
}
