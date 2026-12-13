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
