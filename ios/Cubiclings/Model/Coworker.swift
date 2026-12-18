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
        case .grinder: return L.t("Grinder")
        case .balanced: return L.t("Balanced")
        case .slacker: return L.t("Slacker")
        }
    }
}
extension WorkStyle {
    /// What the style means for pay (PRD 4.2).
    var explanation: String {
        switch self {
        case .grinder: return L.t("Earns ×1.5 while you focus, nothing while you're away.")
        case .balanced: return L.t("Earns ×1 while you focus, \(L.percent(10)) while you're away.")
        case .slacker: return L.t("Earns ×0.7 while you focus, \(L.percent(20)) while you're away.")
        }
    }
}


/// One of the coworkers: 18 base (index = species in the shared core), then pack coworkers.
struct Coworker: Hashable, Identifiable {
    let index: UInt8

    init?(index: UInt8) {
        guard Int(index) < Int(PPO_COWORKERS) else { return nil }
        self.index = index
    }

    var id: UInt8 { index }

    private var info: ppo_coworker_info { ppo_coworker(index) }

    var key: String { String(cString: info.id) }
    var job: String { L.pick(String(cString: info.job_en), String(cString: info.job_zh_hant)) }
    var rarity: Rarity { Rarity(rawValue: Int(info.rarity)) ?? .n }
    var style: WorkStyle { WorkStyle(rawValue: Int(info.style)) ?? .balanced }
    var isFree: Bool { info.is_free != 0 }
    /// 0 = base game, 1 = the Pantry Pals pack, 2 = the Remote Crew pack.
    var pack: Int { Int(info.pack) }
    var inPack: Bool { pack != 0 }

    var name: String {
        Coworker.names[key].map { L.t($0) } ?? key
    }

    /// Display names, keyed by the core's id. Translations: Shared/Localizable.xcstrings.
    static let names: [String: LocalizedStringResource] = [
        "mochi": "Petie",
        "daifuku": "Strawberry Daifuku",
        "sakuramochi": "Sakura Mochi",
        "cat": "Kitty",
        "dog": "Doggo",
        "mouse": "Mousey",
        "bunny": "Bun Bun",
        "frog": "Ribbit",
        "penguin": "Pengu",
        "duck": "Rubber Duck",
        "ghost": "Boo",
        "office_cat": "Office Cat",
        "lazy_bear": "Lazy Bear",
        "rage_face": "Rage Face",
        "jinx": "Jinx",
        "silly_bean": "Silly Bean",
        "panda": "Panda",
        "capybara": "Capybara",
        "barista": "Bean Barista",
        "friday_cat": "Friday Cat",
        "onsen_capybara": "Onsen Capy",
        "nomad_husky": "Nomad Husky",
        "timezone_ghost": "Time-zone Ghost",
        "pajama_bear": "Pajama Bear",
    ]

    /// One-line self-introduction (PRD 4.2), shown in the roster and on the coworker card.
    var intro: String {
        Coworker.intros[key].map { L.t($0) } ?? ""
    }

    static let intros: [String: LocalizedStringResource] = [
        "mochi": "Intern. I'll do anything, as long as it's explained twice.",
        "daifuku": "Front desk. I know everyone's birthday and nobody's surname.",
        "sakuramochi": "Copywriter. I've rewritten this sentence eleven times.",
        "cat": "Designer. Make it pop? I'll make it nap.",
        "dog": "Sales. Every stranger is a friend I haven't invoiced yet.",
        "mouse": "Accountant. I've already counted the coins in your pocket.",
        "bunny": "Office admin. The stapler is mine. Ask first.",
        "frog": "Support. Have you tried turning it off and on again?",
        "penguin": "DevOps. If it's on fire, I'm already in the hard hat.",
        "duck": "QA. Tell me your bug. I'm a very good listener.",
        "ghost": "Night shift. I clock in when you clock out.",
        "office_cat": "Programmer. It works on my machine.",
        "lazy_bear": "Chief Slacking Officer. Busy doing nothing, professionally.",
        "rage_face": "Product manager. Small change, should be quick. (It won't.)",
        "jinx": "Scapegoat. It was probably me. It's always me.",
        "silly_bean": "The Boss. Let's circle back on that, synergistically.",
        "panda": "Team lead. My calendar is \(L.percent(90)) meetings about meetings.",
        "capybara": "HR. Everyone gets along with me. It's my whole job.",
        "barista": "Runs the pantry espresso machine. Knows everyone's order and every secret.",
        "friday_cat": "Plans the team outings. Mostly plans for Friday.",
        "onsen_capybara": "Wellness coach. Prescribes hot baths and long breaks.",
        "nomad_husky": "Works from a different café every week. Ask about the Wi-Fi.",
        "timezone_ghost": "Overseas engineer. Says good morning at midnight.",
        "pajama_bear": "Works from home. Camera off, for reasons.",
    ]

    /// What they say on their first day (shown under the job market after a hire).
    var hireLine: String {
        Coworker.hireLines[key].map { L.t($0) } ?? ""
    }

    /// Their own payslip boast when they're employee of the month.
    var boast: String {
        Coworker.boasts[key].map { L.t($0) } ?? ""
    }

    static let hireLines: [String: LocalizedStringResource] = [
        "mochi": "Reporting for duty! Where's the coffee machine?",
        "daifuku": "Welcome to the office! Oh wait, that's my line for visitors.",
        "sakuramochi": "Thrilled to join. (Draft 4: \"Happy to be here.\")",
        "cat": "Which desk gets the afternoon sun?",
        "dog": "Hi! Hi! Hi! Can I shake everyone's hand?",
        "mouse": "I'll need receipts for everything. Starting now.",
        "bunny": "I've labelled your drawers. You're welcome.",
        "frog": "Thank you for calling Cubiclings. How can I help?",
        "penguin": "Who deployed on a Friday? Nobody? Good.",
        "duck": "Quack. That means I found a bug already.",
        "ghost": "Don't mind me. I'll be here when the lights go out.",
        "office_cat": "I'll start once my dev environment builds. Any minute now.",
        "lazy_bear": "Is there a nap room? Asking for a friend. The friend is me.",
        "rage_face": "Quick one: can we ship everything by tomorrow?",
        "jinx": "Sorry! I'm not sure what for yet, but sorry.",
        "silly_bean": "Great team. Let's ideate some value-adds.",
        "panda": "Let's set up a quick sync to plan our syncs.",
        "capybara": "Everyone's welcome here. Snacks are on Fridays.",
        "barista": "Oat flat white, right? I remembered.",
        "friday_cat": "Is it Friday yet? I brought balloons just in case.",
        "onsen_capybara": "Shoulders down. Deep breath. Now, about your posture.",
        "nomad_husky": "Hi from the beach! You're breaking up a bit.",
        "timezone_ghost": "Morning! Or night. Whichever it is for you.",
        "pajama_bear": "Can you hear me? I'll keep my camera off.",
    ]

    static let boasts: [String: LocalizedStringResource] = [
        "mochi": "Petie: \"Employee of the month, as an intern? Mum will be so proud.\"",
        "daifuku": "Strawberry Daifuku greeted 400 visitors. None were real. Still counts.",
        "sakuramochi": "Sakura Mochi wrote this payslip line. Then rewrote it. Then this one.",
        "cat": "Kitty designed a new logo during a nap. It's just a circle. It's perfect.",
        "dog": "Doggo closed every deal today. Mostly with the mailman.",
        "mouse": "Mousey balanced the books to the last crumb.",
        "bunny": "Bun Bun reorganised the supply cupboard by colour. Twice.",
        "frog": "Ribbit closed 99 tickets. The 100th was \"have you tried turning it off\".",
        "penguin": "Pengu kept the servers up all day. Nobody noticed. That's the job.",
        "duck": "Rubber Duck listened to every bug today. They all fixed themselves.",
        "ghost": "Boo worked through the night. Spooky productive.",
        "office_cat": "Office Cat shipped it. It worked on their machine.",
        "lazy_bear": "Lazy Bear is employee of the month. Nobody knows how. Least of all Lazy Bear.",
        "rage_face": "Rage Face shipped the roadmap. Version 1 of 14.",
        "jinx": "Jinx took the blame for nothing today. A personal best.",
        "silly_bean": "The Boss thanks everyone for their synergy. Bonus pending.",
        "panda": "Panda held one meeting that could have been an email. Progress.",
        "capybara": "Capybara kept everyone calm. Even the printer.",
        "barista": "Bean Barista pulled 64 shots. The office ran on them.",
        "friday_cat": "Friday Cat booked karaoke for a Tuesday. Bold.",
        "onsen_capybara": "Onsen Capy got three people to stand up and stretch. A record.",
        "nomad_husky": "Nomad Husky shipped from four cafés and one airport.",
        "timezone_ghost": "Time-zone Ghost fixed everything while you slept.",
        "pajama_bear": "Pajama Bear never left bed and still beat everyone.",
    ]

    static let all: [Coworker] = (0..<UInt8(PPO_COWORKERS)).compactMap { Coworker(index: $0) }
}

/// Every sprite frame in the shared core (sprites::FrameId), same order.
enum SpriteFrame: Int32, CaseIterable {
    case idle = 0, blink, tapLeft, tapRight, eat, sleep, happy, love, hungry
    case workLeft, workRight, yawn, lookLeft, lookRight, celebrate, pat
    case sad, cry, angry, shock, smug, dizzy, laugh, shy, speechless
    case sweat, wave, rage, starry, wink, pout, sleepy
}

/// A coworker's signature move: a short loop of frames with a name.
struct SignatureMove {
    let frames: [SpriteFrame]
    let name: LocalizedStringResource

    var title: String { L.t(name) }
}

extension Coworker {
    var signature: SignatureMove {
        Coworker.signatures[key] ?? SignatureMove(frames: [.wave, .happy], name: "Friendly wave")
    }

    private static let signatures: [String: SignatureMove] = [
        "mochi": SignatureMove(frames: [.starry, .happy, .starry, .wave], name: "First-day sparkle"),
        "daifuku": SignatureMove(frames: [.wave, .happy, .wave, .wink], name: "Front desk welcome"),
        "sakuramochi": SignatureMove(frames: [.pout, .speechless, .pout, .smug], name: "Rewrite number nine"),
        "cat": SignatureMove(frames: [.sleepy, .yawn, .sleepy, .smug], name: "Waiting for inspiration"),
        "dog": SignatureMove(frames: [.happy, .wave, .happy, .starry], name: "Closing the deal"),
        "mouse": SignatureMove(frames: [.sweat, .shock, .sweat, .happy], name: "Checking the books"),
        "bunny": SignatureMove(frames: [.shy, .happy, .shy, .love], name: "Restocked the snacks"),
        "frog": SignatureMove(frames: [.laugh, .wink, .laugh, .happy], name: "Have you tried restarting?"),
        "penguin": SignatureMove(frames: [.sweat, .shock, .sweat, .celebrate], name: "Hotfix on Friday"),
        "duck": SignatureMove(frames: [.shock, .laugh, .celebrate, .smug], name: "Found a bug"),
        "ghost": SignatureMove(frames: [.wink, .sleepy, .wink, .laugh], name: "3 a.m. shift"),
        "office_cat": SignatureMove(frames: [.workLeft, .angry, .workRight, .speechless], name: "It works on my machine"),
        "lazy_bear": SignatureMove(frames: [.sleep, .sleepy, .yawn, .sleep], name: "Strategic nap"),
        "rage_face": SignatureMove(frames: [.angry, .rage, .angry, .sweat], name: "Deadline moved up"),
        "jinx": SignatureMove(frames: [.shock, .sweat, .sad, .cry], name: "Somehow my fault"),
        "silly_bean": SignatureMove(frames: [.smug, .laugh, .smug, .celebrate], name: "Synergy speech"),
        "panda": SignatureMove(frames: [.speechless, .dizzy, .speechless, .sleepy], name: "Back-to-back meetings"),
        "capybara": SignatureMove(frames: [.smug, .sleepy, .smug, .love], name: "Total calm"),
        "barista": SignatureMove(frames: [.workLeft, .workRight, .happy, .wink], name: "Latte art"),
        "friday_cat": SignatureMove(frames: [.starry, .celebrate, .laugh, .celebrate], name: "It's Friday!"),
        "onsen_capybara": SignatureMove(frames: [.sleepy, .love, .sleepy, .happy], name: "Hot spring break"),
        "nomad_husky": SignatureMove(frames: [.lookLeft, .lookRight, .shock, .celebrate], name: "Hunting for Wi-Fi"),
        "timezone_ghost": SignatureMove(frames: [.yawn, .wave, .workLeft, .workRight], name: "Midnight stand-up"),
        "pajama_bear": SignatureMove(frames: [.wave, .wink, .sleepy, .sleep], name: "You're on mute"),
    ]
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
