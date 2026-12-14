import CoreGraphics
import Foundation

enum Rarity: Int, CaseIterable {
    case n = 0, r, sr, ssr

    var label: String {
        switch self {
        case .n: return "N"
        case .r: return "R"
        case .sr: return "SR"
        case .ssr: return "SSR"
        }
    }
}

enum WorkStyle: Int {
    case grinder = 0, balanced, slacker

    var label: String {
        switch self {
        case .grinder: return L.t("Grinder", "捲王")
        case .balanced: return L.t("Balanced", "穩定型")
        case .slacker: return L.t("Slacker", "摸魚型")
        }
    }
}
extension WorkStyle {
    /// What the style means for pay (PRD 4.2).
    var explanation: String {
        switch self {
        case .grinder: return L.t("Earns ×1.5 while you focus, nothing while you're away.", "專注時薪水 ×1.5，你不在時不賺。")
        case .balanced: return L.t("Earns ×1 while you focus, 10% while you're away.", "專注時薪水 ×1，你不在時賺 10%。")
        case .slacker: return L.t("Earns ×0.7 while you focus, 20% while you're away.", "專注時薪水 ×0.7，你不在時賺 20%。")
        }
    }
}


/// One of the 18 coworkers (index = species in the shared core).
struct Coworker: Hashable, Identifiable {
    let index: UInt8

    init?(index: UInt8) {
        guard Int(index) < Int(PPO_COWORKERS) else { return nil }
        self.index = index
    }

    var id: UInt8 { index }

    private var info: ppo_coworker_info { ppo_coworker(index) }

    var key: String { String(cString: info.id) }
    var job: String { L.t(String(cString: info.job_en), String(cString: info.job_zh_hant)) }
    var rarity: Rarity { Rarity(rawValue: Int(info.rarity)) ?? .n }
    var style: WorkStyle { WorkStyle(rawValue: Int(info.style)) ?? .balanced }
    var isFree: Bool { info.is_free != 0 }

    var name: String {
        let names = Coworker.names[key] ?? (key, key)
        return L.t(names.0, names.1)
    }

    /// English and Traditional Chinese display names, keyed by the core's id.
    static let names: [String: (String, String)] = [
        "mochi": ("Petie", "麻糬 Petie"),
        "daifuku": ("Strawberry Daifuku", "草莓大福"),
        "sakuramochi": ("Sakura Mochi", "櫻葉餅"),
        "cat": ("Kitty", "貓貓"),
        "dog": ("Doggo", "狗子"),
        "mouse": ("Mousey", "鼠鼠"),
        "bunny": ("Bun Bun", "兔兔"),
        "frog": ("Ribbit", "呱呱"),
        "penguin": ("Pengu", "企鵝"),
        "duck": ("Rubber Duck", "小黃鴨"),
        "ghost": ("Boo", "飄飄"),
        "office_cat": ("Office Cat", "打工喵"),
        "lazy_bear": ("Lazy Bear", "躺平熊"),
        "rage_face": ("Rage Face", "爆表臉"),
        "jinx": ("Jinx", "倒楣蛋"),
        "silly_bean": ("Silly Bean", "憨憨豆"),
        "panda": ("Panda", "熊貓"),
        "capybara": ("Capybara", "水豚"),
    ]

    /// One-line self-introduction (PRD 4.2), shown in the roster and on the coworker card.
    var intro: String {
        let lines = Coworker.intros[key] ?? ("", "")
        return L.t(lines.0, lines.1)
    }

    static let intros: [String: (String, String)] = [
        "mochi": ("Intern. I'll do anything, as long as it's explained twice.", "實習生。什麼都願意做，只要講兩遍。"),
        "daifuku": ("Front desk. I know everyone's birthday and nobody's surname.", "前台。記得每個人的生日，記不得任何人的姓。"),
        "sakuramochi": ("Copywriter. I've rewritten this sentence eleven times.", "文案。這句自我介紹我已經改了十一版。"),
        "cat": ("Designer. Make it pop? I'll make it nap.", "設計師。要更有張力？我先睡一下找靈感。"),
        "dog": ("Sales. Every stranger is a friend I haven't invoiced yet.", "業務。每個陌生人都是還沒開發票的朋友。"),
        "mouse": ("Accountant. I've already counted the coins in your pocket.", "會計。你口袋裡的零錢我已經算好了。"),
        "bunny": ("Office admin. The stapler is mine. Ask first.", "行政。釘書機是我的，借之前要先問。"),
        "frog": ("Support. Have you tried turning it off and on again?", "客服。請問您重新開機試過了嗎？"),
        "penguin": ("DevOps. If it's on fire, I'm already in the hard hat.", "維運。只要哪裡著火，我已經戴好安全帽了。"),
        "duck": ("QA. Tell me your bug. I'm a very good listener.", "測試。把你的 bug 說給我聽，我很會聽。"),
        "ghost": ("Night shift. I clock in when you clock out.", "夜班。你下班的時候，就是我上班的時候。"),
        "office_cat": ("Programmer. It works on my machine.", "工程師。在我電腦上是可以跑的。"),
        "lazy_bear": ("Chief Slacking Officer. Busy doing nothing, professionally.", "帶薪摸魚專員。專業地忙著什麼都不做。"),
        "rage_face": ("Product manager. Small change, should be quick. (It won't.)", "產品經理。小改動，應該很快。（不會。）"),
        "jinx": ("Scapegoat. It was probably me. It's always me.", "背鍋俠。大概是我吧，每次都是我。"),
        "silly_bean": ("The Boss. Let's circle back on that, synergistically.", "老闆。這件事我們再對齊一下，形成閉環。"),
        "panda": ("Team lead. My calendar is 90% meetings about meetings.", "主管。我的行事曆九成是開會討論怎麼開會。"),
        "capybara": ("HR. Everyone gets along with me. It's my whole job.", "人資。大家都跟我處得來，這就是我的工作。"),
    ]

    /// What they say on their first day (shown under the job market after a hire).
    var hireLine: String {
        let lines = Coworker.hireLines[key] ?? ("", "")
        return L.t(lines.0, lines.1)
    }

    /// Their own payslip boast when they're employee of the month.
    var boast: String {
        let lines = Coworker.boasts[key] ?? ("", "")
        return L.t(lines.0, lines.1)
    }

    static let hireLines: [String: (String, String)] = [
        "mochi": ("Reporting for duty! Where's the coffee machine?", "報到！咖啡機在哪？"),
        "daifuku": ("Welcome to the office! Oh wait, that's my line for visitors.", "歡迎光臨！啊不對，這是我對客人說的。"),
        "sakuramochi": ("Thrilled to join. (Draft 4: \"Happy to be here.\")", "很高興加入。（第四版：「很開心來這裡。」）"),
        "cat": ("Which desk gets the afternoon sun?", "哪個位子下午曬得到太陽？"),
        "dog": ("Hi! Hi! Hi! Can I shake everyone's hand?", "嗨！嗨！嗨！我可以跟每個人握手嗎？"),
        "mouse": ("I'll need receipts for everything. Starting now.", "從現在開始，每筆都要收據。"),
        "bunny": ("I've labelled your drawers. You're welcome.", "我幫你的抽屜貼好標籤了，不用謝。"),
        "frog": ("Thank you for calling Cubiclings. How can I help?", "感謝您致電卷王小崽，請問有什麼能幫您？"),
        "penguin": ("Who deployed on a Friday? Nobody? Good.", "誰星期五上線的？沒有？很好。"),
        "duck": ("Quack. That means I found a bug already.", "呱。意思是我已經找到一個 bug 了。"),
        "ghost": ("Don't mind me. I'll be here when the lights go out.", "別在意我，熄燈之後我就在。"),
        "office_cat": ("I'll start once my dev environment builds. Any minute now.", "等我開發環境建好就開工，快了快了。"),
        "lazy_bear": ("Is there a nap room? Asking for a friend. The friend is me.", "有午睡室嗎？幫朋友問的。朋友是我。"),
        "rage_face": ("Quick one: can we ship everything by tomorrow?", "簡單問一下：明天能全部上線嗎？"),
        "jinx": ("Sorry! I'm not sure what for yet, but sorry.", "對不起！還不知道為什麼，但先道歉。"),
        "silly_bean": ("Great team. Let's ideate some value-adds.", "好團隊。我們來發想一些增值點。"),
        "panda": ("Let's set up a quick sync to plan our syncs.", "我們先開個短會，規劃一下之後的會。"),
        "capybara": ("Everyone's welcome here. Snacks are on Fridays.", "這裡歡迎每個人。週五有零食。"),
    ]

    static let boasts: [String: (String, String)] = [
        "mochi": ("Petie: \"Employee of the month, as an intern? Mum will be so proud.\"", "Petie：「實習生也能當最佳員工？我媽會很驕傲。」"),
        "daifuku": ("Strawberry Daifuku greeted 400 visitors. None were real. Still counts.", "草莓大福接待了 400 位訪客，沒一個是真的，但還是算數。"),
        "sakuramochi": ("Sakura Mochi wrote this payslip line. Then rewrote it. Then this one.", "櫻葉餅寫了這句，又改了，然後改成這句。"),
        "cat": ("Kitty designed a new logo during a nap. It's just a circle. It's perfect.", "貓貓睡覺時設計了新商標，就一個圓，完美。"),
        "dog": ("Doggo closed every deal today. Mostly with the mailman.", "狗子今天談成了所有案子，大部分是跟郵差。"),
        "mouse": ("Mousey balanced the books to the last crumb.", "鼠鼠把帳對到最後一粒麵包屑。"),
        "bunny": ("Bun Bun reorganised the supply cupboard by colour. Twice.", "兔兔把文具櫃按顏色重新整理了兩遍。"),
        "frog": ("Ribbit closed 99 tickets. The 100th was \"have you tried turning it off\".", "呱呱結了 99 張單，第 100 張是「重開機試過了嗎」。"),
        "penguin": ("Pengu kept the servers up all day. Nobody noticed. That's the job.", "企鵝讓伺服器整天沒掛，沒人發現，這就是工作。"),
        "duck": ("Rubber Duck listened to every bug today. They all fixed themselves.", "小黃鴨聽了今天每個 bug，它們都自己好了。"),
        "ghost": ("Boo worked through the night. Spooky productive.", "飄飄熬了整夜，生產力高得嚇人。"),
        "office_cat": ("Office Cat shipped it. It worked on their machine.", "打工喵上線了，在他電腦上是好的。"),
        "lazy_bear": ("Lazy Bear is employee of the month. Nobody knows how. Least of all Lazy Bear.", "躺平熊當上最佳員工，沒人知道怎麼辦到的，包括他自己。"),
        "rage_face": ("Rage Face shipped the roadmap. Version 1 of 14.", "爆表臉交出了路線圖，14 版中的第 1 版。"),
        "jinx": ("Jinx took the blame for nothing today. A personal best.", "倒楣蛋今天沒背到鍋，個人最佳紀錄。"),
        "silly_bean": ("The Boss thanks everyone for their synergy. Bonus pending.", "老闆感謝大家的綜效，獎金待定。"),
        "panda": ("Panda held one meeting that could have been an email. Progress.", "熊貓只開了一場本來可以寄信就好的會，進步了。"),
        "capybara": ("Capybara kept everyone calm. Even the printer.", "水豚讓大家都很平靜，連印表機都是。"),
    ]

    static let all: [Coworker] = (0..<UInt8(PPO_COWORKERS)).compactMap { Coworker(index: $0) }
}

/// Sprite frames we use (sprites::FrameId in the core).
enum SpriteFrame: Int32 {
    case idle = 0, blink = 1, sleep = 5, happy = 6, workLeft = 9, workRight = 10, yawn = 11
    case celebrate = 14, laugh = 22, wave = 26
}

/// Renders coworker sprites from the shared core into cached CGImages.
enum PixelSprite {
    private static var cache: [Int: CGImage] = [:]

    static func image(_ coworker: Coworker, frame: SpriteFrame, grey: Bool = false) -> CGImage? {
        let key = Int(coworker.index) << 16 | Int(frame.rawValue) << 1 | (grey ? 1 : 0)
        if let hit = cache[key] { return hit }
        let side = Int(PPO_SPRITE_SIZE)
        var pixels = [UInt8](repeating: 0, count: side * side * 4)
        pixels.withUnsafeMutableBufferPointer { buffer in
            ppo_render_coworker(coworker.index, frame.rawValue, 1, grey ? 1 : 0, buffer.baseAddress)
        }
        guard let provider = CGDataProvider(data: Data(pixels) as CFData) else { return nil }
        let image = CGImage(width: side, height: side, bitsPerComponent: 8, bitsPerPixel: 32,
                            bytesPerRow: side * 4, space: CGColorSpaceCreateDeviceRGB(),
                            bitmapInfo: CGBitmapInfo(rawValue: CGImageAlphaInfo.premultipliedLast.rawValue),
                            provider: provider, decode: nil, shouldInterpolate: false, intent: .defaultIntent)
        cache[key] = image
        return image
    }
}
