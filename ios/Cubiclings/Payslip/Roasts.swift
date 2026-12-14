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
        return L.t(pick.en, pick.zh).replacingOccurrences(of: "{name}", with: bestName)
    }

    struct Line {
        let when: When
        let en: String
        let zh: String
    }

    static let lines: [Line] = [
        // No focus today.
        Line(when: .zeroFocus, en: "{name}: \"Zero minutes. Bold. I respect it.\"", zh: "{name}：「今天零分鐘，好有膽，我尊重。」"),
        Line(when: .zeroFocus, en: "{name} did your shift for you. They'd like a raise.", zh: "{name}幫你上完了整天班，想談加薪。"),
        Line(when: .zeroFocus, en: "The office ran on autopilot. The autopilot was {name}.", zh: "辦公室今天自動駕駛，駕駛員是{name}。"),
        Line(when: .zeroFocus, en: "{name}: \"Rest days count too. Says so in my contract.\"", zh: "{name}：「休息日也算工作日，我合約上寫的。」"),
        Line(when: .zeroFocus, en: "Your chair missed you. {name} sat in it, just to keep it warm.", zh: "你的椅子很想你，{name}先幫你坐熱了。"),
        Line(when: .zeroFocus, en: "{name}: \"No meetings, no focus, no problems.\"", zh: "{name}：「沒開會、沒專注、沒煩惱。」"),
        Line(when: .zeroFocus, en: "Today's KPI: existing. Achieved.", zh: "今日 KPI：活著。已達成。"),
        Line(when: .zeroFocus, en: "{name} filed today under \"strategic recharge\".", zh: "{name}把今天歸檔為「策略性充電」。"),

        // Working late.
        Line(when: .lateNight, en: "{name}: \"It's dark outside. Are we a startup now?\"", zh: "{name}：「外面都黑了，我們變新創了嗎？」"),
        Line(when: .lateNight, en: "{name} turned the lights off twice. You didn't notice.", zh: "{name}關了兩次燈，你都沒發現。"),
        Line(when: .lateNight, en: "Overtime logged. {name} logged off three hours ago.", zh: "加班已記錄。{name}三小時前就下線了。"),
        Line(when: .lateNight, en: "{name}: \"The moon is out. So should you be.\"", zh: "{name}：「月亮都上班了，你可以下班了。」"),
        Line(when: .lateNight, en: "Night shift unlocked. Achievement: Owl Mode.", zh: "解鎖夜班成就：貓頭鷹模式。"),
        Line(when: .lateNight, en: "{name} is asleep on the keyboard. That's on you.", zh: "{name}趴在鍵盤上睡著了，這要算你的。"),
        Line(when: .lateNight, en: "{name}: \"Whatever it is, it'll still be broken tomorrow.\"", zh: "{name}：「不管是什麼，明天它還是會壞著。」"),
        Line(when: .lateNight, en: "Late again. {name} has started leaving you snacks.", zh: "又加班了，{name}開始在你桌上放零食。"),

        // Three hours or more.
        Line(when: .marathon, en: "{name}: \"Three hours? Are you okay? Blink twice.\"", zh: "{name}：「三小時？你還好嗎？好的話眨兩下眼。」"),
        Line(when: .marathon, en: "Certified Cubicling of the Day. {name} is mildly threatened.", zh: "本日卷王認證。{name}感到些許威脅。"),
        Line(when: .marathon, en: "{name} has requested you be studied by science.", zh: "{name}申請把你送去做科學研究。"),
        Line(when: .marathon, en: "Focus level: dangerously productive.", zh: "專注等級：危險地有生產力。"),
        Line(when: .marathon, en: "{name}: \"Stretch. Water. Then keep going, legend.\"", zh: "{name}：「伸展、喝水，然後繼續，傳奇人物。」"),
        Line(when: .marathon, en: "HR would like a word about your stamina.", zh: "人資想跟你聊聊你的體力。"),
        Line(when: .marathon, en: "{name} is updating their résumé to \"worked with you\".", zh: "{name}履歷上新增一行：「曾與你共事」。"),
        Line(when: .marathon, en: "You out-worked the coffee machine. It's resting now.", zh: "你比咖啡機還能撐，它已經去休息了。"),

        // Under half an hour.
        Line(when: .short, en: "{name}: \"Short shift. Quality over quantity, right?\"", zh: "{name}：「班雖短，重質不重量，對吧？」"),
        Line(when: .short, en: "A cameo appearance. The office was honoured.", zh: "客串登場，辦公室深感榮幸。"),
        Line(when: .short, en: "{name} barely had time to say hi.", zh: "{name}還來不及打招呼你就走了。"),
        Line(when: .short, en: "Small steps still count. {name} counted them.", zh: "小小一步也算數，{name}幫你數了。"),
        Line(when: .short, en: "{name}: \"Tomorrow, maybe one more round?\"", zh: "{name}：「明天要不要多上一輪？」"),
        Line(when: .short, en: "Warm-up complete. Main event pending.", zh: "暖身完成，正式比賽待定。"),

        // Lots of sessions.
        Line(when: .manySessions, en: "{name} lost count of your clock-ins. So did the clock.", zh: "{name}數不清你打了幾次卡，打卡機也數不清。"),
        Line(when: .manySessions, en: "So many rounds. {name} is calling it a tournament.", zh: "上了這麼多輪，{name}說這是錦標賽。"),
        Line(when: .manySessions, en: "{name}: \"In, out, in, out. Are you a door?\"", zh: "{name}：「進進出出的，你是門嗎？」"),
        Line(when: .manySessions, en: "Consistency award goes to you. {name} made the trophy.", zh: "最佳穩定獎頒給你，獎盃是{name}做的。"),

        // Special days.
        Line(when: .holiday, en: "{name}: \"Working on a holiday? Festive dedication.\"", zh: "{name}：「節日還上班？好有節日氣氛的敬業。」"),
        Line(when: .holiday, en: "Holiday pay unlocked. Just kidding, it's the usual.", zh: "解鎖節日加班費——開玩笑的，照舊。"),
        Line(when: .holiday, en: "{name} decorated your desk while you weren't looking.", zh: "{name}趁你不注意佈置了你的桌子。"),
        Line(when: .holiday, en: "Special day, special payslip. Same coins though.", zh: "特別的日子，特別的工資條。金幣倒是一樣。"),
        Line(when: .holiday, en: "{name}: \"Go see your people. The office will wait.\"", zh: "{name}：「去陪重要的人吧，辦公室會等你。」"),
        Line(when: .holiday, en: "The office party was {name} and a cupcake.", zh: "辦公室派對只有{name}和一個杯子蛋糕。"),

        // Fridays.
        Line(when: .friday, en: "{name}: \"It's Friday. My brain clocked out at noon.\"", zh: "{name}：「星期五了，我的腦子中午就下班了。」"),
        Line(when: .friday, en: "Friday payslip: the most beautiful document of the week.", zh: "星期五的工資條：一週最美的文件。"),
        Line(when: .friday, en: "{name} has already mentally left for the weekend.", zh: "{name}的靈魂已經先去放週末了。"),
        Line(when: .friday, en: "Week closed. {name} is shutting the windows.", zh: "本週結算，{name}正在關窗。"),
        Line(when: .friday, en: "{name}: \"Don't open your laptop until Monday. Promise.\"", zh: "{name}：「答應我，週一前別打開電腦。」"),
        Line(when: .friday, en: "TGIF. {name} brought snacks to celebrate.", zh: "感謝老天星期五，{name}帶了零食慶祝。"),

        // Mondays.
        Line(when: .monday, en: "{name}: \"Monday survived. That's the whole review.\"", zh: "{name}：「撐過星期一，這就是整份考核。」"),
        Line(when: .monday, en: "Monday payslip. {name} needs a second coffee.", zh: "星期一的工資條，{name}需要第二杯咖啡。"),
        Line(when: .monday, en: "The week has started. {name} has not.", zh: "這週開始了，{name}還沒開始。"),
        Line(when: .monday, en: "{name}: \"Only four more days. I counted twice.\"", zh: "{name}：「還有四天，我數了兩遍。」"),
        Line(when: .monday, en: "Monday energy: borrowed from Friday.", zh: "星期一的能量：跟星期五借的。"),
        Line(when: .monday, en: "{name} wore their serious face today. It lasted ten minutes.", zh: "{name}今天擺出認真臉，維持了十分鐘。"),

        // Weekends.
        Line(when: .weekend, en: "{name}: \"Working on the weekend? I'm telling your friends.\"", zh: "{name}：「週末還上班？我要跟你朋友告狀。」"),
        Line(when: .weekend, en: "Weekend shift. The office is quiet and slightly confused.", zh: "週末班，辦公室安靜又有點困惑。"),
        Line(when: .weekend, en: "{name} came in wearing pyjamas. Dress code: weekend.", zh: "{name}穿睡衣來上班，服裝規定：週末。"),
        Line(when: .weekend, en: "Side project energy. {name} approves.", zh: "滿滿副業能量，{name}表示讚許。"),
        Line(when: .weekend, en: "{name}: \"Remember to touch some grass today.\"", zh: "{name}：「今天記得出去曬曬太陽。」"),
        Line(when: .weekend, en: "Saturday or Sunday, the coins don't mind.", zh: "週六週日，金幣都不介意。"),

        // Any other day.
        Line(when: .any, en: "{name}: \"Solid day. Same time tomorrow?\"", zh: "{name}：「今天很穩，明天同一時間？」"),
        Line(when: .any, en: "Employee of the month {name} would like to thank their manager: you.", zh: "本月最佳員工{name}感謝主管：也就是你。"),
        Line(when: .any, en: "{name} has been carrying the team. Quietly. Smugly.", zh: "{name}默默扛起整個團隊，還有點得意。"),
        Line(when: .any, en: "Another honest day's work. The coins agree.", zh: "又是踏實的一天，金幣也同意。"),
        Line(when: .any, en: "{name}: \"We did a business today.\"", zh: "{name}：「我們今天有在做生意喔。」"),
        Line(when: .any, en: "Today's mood: on time, on task, on snacks.", zh: "今日狀態：準時、專心、有零食。"),
        Line(when: .any, en: "{name} wants this payslip framed.", zh: "{name}想把這張工資條裱起來。"),
        Line(when: .any, en: "{name}: \"Not bad. Not bad at all.\"", zh: "{name}：「不錯喔，真的不錯。」"),
        Line(when: .any, en: "The office plant grew 1 mm. Inspired by you.", zh: "辦公室盆栽長高了 1 公釐，被你激勵的。"),
        Line(when: .any, en: "{name} says you're their favourite boss. You're their only boss.", zh: "{name}說你是他最喜歡的老闆。你也是唯一的老闆。"),
        Line(when: .any, en: "Clocked out with dignity. {name} gave a slow clap.", zh: "有尊嚴地下班，{name}給你慢慢鼓掌。"),
        Line(when: .any, en: "{name}: \"Tomorrow we hire someone to do the hiring.\"", zh: "{name}：「明天我們來雇一個負責雇人的人。」"),
        Line(when: .any, en: "Payslip printed. The printer is proud of you.", zh: "工資條印好了，印表機為你驕傲。"),
        Line(when: .any, en: "{name} is already planning tomorrow's coffee order.", zh: "{name}已經在規劃明天的咖啡訂單。"),
    ]
}
