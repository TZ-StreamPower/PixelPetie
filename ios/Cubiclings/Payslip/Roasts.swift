import Foundation

/// The coworker's one-liner at the bottom of the payslip (PRD 4.7). Picked by what today looked like;
/// `{name}` becomes the employee of the month. English and Traditional Chinese, written as pairs.
enum Roasts {
    enum When: CaseIterable {
        case zeroFocus, lateNight, marathon, short, manySessions, holiday, friday, monday, weekend, any
    }

    struct Day {
        var focusMinutes: Int
        var sessions: Int
        var date: Date
        var calendar: Calendar = .current
    }

    /// Conditions that hold for a day, most specific first. `.any` always holds.
    static func conditions(for day: Day) -> [When] {
        let cal = day.calendar
        let hour = cal.component(.hour, from: day.date)
        let weekday = cal.component(.weekday, from: day.date)  // 1 = Sunday
        let md = cal.dateComponents([.month, .day], from: day.date)
        var out: [When] = []
        if day.focusMinutes == 0 { out.append(.zeroFocus) }
        if hour >= 21 || hour < 4, day.focusMinutes > 0 { out.append(.lateNight) }
        if day.focusMinutes >= 180 { out.append(.marathon) }
        if day.focusMinutes > 0 && day.focusMinutes < 30 { out.append(.short) }
        if day.sessions >= 6 { out.append(.manySessions) }
        if [(12, 24), (12, 25), (12, 31), (1, 1), (10, 31), (2, 14)].contains(where: { $0 == (md.month, md.day) }) {
            out.append(.holiday)
        }
        if weekday == 6 { out.append(.friday) }
        if weekday == 2 { out.append(.monday) }
        if weekday == 1 || weekday == 7 { out.append(.weekend) }
        out.append(.any)
        return out
    }

    /// Same day, same line: the payslip doesn't change each time it's opened.
    /// Same as below, but on an ordinary day every other line is the employee of the month's own boast.
    static func line(for day: Day, best: Coworker) -> String {
        let ordinary = conditions(for: day) == [.any]
        let dayNumber = Int(day.calendar.startOfDay(for: day.date).timeIntervalSince1970 / 86400)
        if ordinary && dayNumber % 2 == 1 && !best.boast.isEmpty { return best.boast }
        return line(for: day, bestName: best.name)
    }

    static func line(for day: Day, bestName: String) -> String {
        let conditions = conditions(for: day)
        let specific = conditions.filter { $0 != .any }
        let pool = lines.filter { specific.isEmpty ? $0.when == .any : specific.contains($0.when) }
        let dayNumber = Int(day.calendar.startOfDay(for: day.date).timeIntervalSince1970 / 86400)
        let hash = UInt64(bitPattern: Int64(dayNumber)) &* 2_654_435_761
        let pick = pool[Int(hash % UInt64(pool.count))]
        return L.t(pick.text).replacingOccurrences(of: "{name}", with: bestName)
    }

    /// `{name}` is replaced with the employee of the month's name after the lookup.
    struct Line {
        let when: When
        let text: LocalizedStringResource
    }

    static let lines: [Line] = [
        // No focus today.
        Line(when: .zeroFocus, text: "{name}: \"Zero minutes. Bold. I respect it.\""),
        Line(when: .zeroFocus, text: "{name} did your shift for you. They'd like a raise."),
        Line(when: .zeroFocus, text: "The office ran on autopilot. The autopilot was {name}."),
        Line(when: .zeroFocus, text: "{name}: \"Rest days count too. Says so in my contract.\""),
        Line(when: .zeroFocus, text: "Your chair missed you. {name} sat in it, just to keep it warm."),
        Line(when: .zeroFocus, text: "{name}: \"No meetings, no focus, no problems.\""),
        Line(when: .zeroFocus, text: "Today's KPI: existing. Achieved."),
        Line(when: .zeroFocus, text: "{name} filed today under \"strategic recharge\"."),

        // Working late.
        Line(when: .lateNight, text: "{name}: \"It's dark outside. Are we a startup now?\""),
        Line(when: .lateNight, text: "{name} turned the lights off twice. You didn't notice."),
        Line(when: .lateNight, text: "Overtime logged. {name} logged off three hours ago."),
        Line(when: .lateNight, text: "{name}: \"The moon is out. So should you be.\""),
        Line(when: .lateNight, text: "Night shift unlocked. Achievement: Owl Mode."),
        Line(when: .lateNight, text: "{name} is asleep on the keyboard. That's on you."),
        Line(when: .lateNight, text: "{name}: \"Whatever it is, it'll still be broken tomorrow.\""),
        Line(when: .lateNight, text: "Late again. {name} has started leaving you snacks."),

        // Three hours or more.
        Line(when: .marathon, text: "{name}: \"Three hours? Are you okay? Blink twice.\""),
        Line(when: .marathon, text: "Certified Cubicling of the Day. {name} is mildly threatened."),
        Line(when: .marathon, text: "{name} has requested you be studied by science."),
        Line(when: .marathon, text: "Focus level: dangerously productive."),
        Line(when: .marathon, text: "{name}: \"Stretch. Water. Then keep going, legend.\""),
        Line(when: .marathon, text: "HR would like a word about your stamina."),
        Line(when: .marathon, text: "{name} is updating their résumé to \"worked with you\"."),
        Line(when: .marathon, text: "You out-worked the coffee machine. It's resting now."),

        // Under half an hour.
        Line(when: .short, text: "{name}: \"Short shift. Quality over quantity, right?\""),
        Line(when: .short, text: "A cameo appearance. The office was honoured."),
        Line(when: .short, text: "{name} barely had time to say hi."),
        Line(when: .short, text: "Small steps still count. {name} counted them."),
        Line(when: .short, text: "{name}: \"Tomorrow, maybe one more round?\""),
        Line(when: .short, text: "Warm-up complete. Main event pending."),

        // Lots of sessions.
        Line(when: .manySessions, text: "{name} lost count of your clock-ins. So did the clock."),
        Line(when: .manySessions, text: "So many rounds. {name} is calling it a tournament."),
        Line(when: .manySessions, text: "{name}: \"In, out, in, out. Are you a door?\""),
        Line(when: .manySessions, text: "Consistency award goes to you. {name} made the trophy."),

        // Special days.
        Line(when: .holiday, text: "{name}: \"Working on a holiday? Festive dedication.\""),
        Line(when: .holiday, text: "Holiday pay unlocked. Just kidding, it's the usual."),
        Line(when: .holiday, text: "{name} decorated your desk while you weren't looking."),
        Line(when: .holiday, text: "Special day, special payslip. Same coins though."),
        Line(when: .holiday, text: "{name}: \"Go see your people. The office will wait.\""),
        Line(when: .holiday, text: "The office party was {name} and a cupcake."),

        // Fridays.
        Line(when: .friday, text: "{name}: \"It's Friday. My brain clocked out at noon.\""),
        Line(when: .friday, text: "Friday payslip: the most beautiful document of the week."),
        Line(when: .friday, text: "{name} has already mentally left for the weekend."),
        Line(when: .friday, text: "Week closed. {name} is shutting the windows."),
        Line(when: .friday, text: "{name}: \"Don't open your laptop until Monday. Promise.\""),
        Line(when: .friday, text: "TGIF. {name} brought snacks to celebrate."),

        // Mondays.
        Line(when: .monday, text: "{name}: \"Monday survived. That's the whole review.\""),
        Line(when: .monday, text: "Monday payslip. {name} needs a second coffee."),
        Line(when: .monday, text: "The week has started. {name} has not."),
        Line(when: .monday, text: "{name}: \"Only four more days. I counted twice.\""),
        Line(when: .monday, text: "Monday energy: borrowed from Friday."),
        Line(when: .monday, text: "{name} wore their serious face today. It lasted ten minutes."),

        // Weekends.
        Line(when: .weekend, text: "{name}: \"Working on the weekend? I'm telling your friends.\""),
        Line(when: .weekend, text: "Weekend shift. The office is quiet and slightly confused."),
        Line(when: .weekend, text: "{name} came in wearing pyjamas. Dress code: weekend."),
        Line(when: .weekend, text: "Side project energy. {name} approves."),
        Line(when: .weekend, text: "{name}: \"Remember to touch some grass today.\""),
        Line(when: .weekend, text: "Saturday or Sunday, the coins don't mind."),

        // Any other day.
        Line(when: .any, text: "{name}: \"Solid day. Same time tomorrow?\""),
        Line(when: .any, text: "Employee of the month {name} would like to thank their manager: you."),
        Line(when: .any, text: "{name} has been carrying the team. Quietly. Smugly."),
        Line(when: .any, text: "Another honest day's work. The coins agree."),
        Line(when: .any, text: "{name}: \"We did a business today.\""),
        Line(when: .any, text: "Today's mood: on time, on task, on snacks."),
        Line(when: .any, text: "{name} wants this payslip framed."),
        Line(when: .any, text: "{name}: \"Not bad. Not bad at all.\""),
        Line(when: .any, text: "The office plant grew 1 mm. Inspired by you."),
        Line(when: .any, text: "{name} says you're their favourite boss. You're their only boss."),
        Line(when: .any, text: "Clocked out with dignity. {name} gave a slow clap."),
        Line(when: .any, text: "{name}: \"Tomorrow we hire someone to do the hiring.\""),
        Line(when: .any, text: "Payslip printed. The printer is proud of you."),
        Line(when: .any, text: "{name} is already planning tomorrow's coffee order."),
    ]
}
