import Foundation

/// The meme copy of the home screen: company notices on the ticker, what coworkers mutter at their desks,
/// the office's mood and the hire reveal. English keys, Traditional Chinese in the String Catalog.
enum Memes {
    /// Company notices scrolling across the top of the home screen.
    static var notices: [String] {
        [
            L.t("HR: Friday outing moved to Saturday. Optional (mandatory)."),
            L.t("Boss: No bonus this year, but lots of growth!"),
            L.t("Facilities: AC set to 28°C to cut costs."),
            L.t("IT: Servers down again. Please slack responsibly."),
            L.t("Finance: Expense claims now a streamlined 12 steps."),
            L.t("Team lead: Quick sync before home time (2 hours)."),
            L.t("Canteen: Today's menu is the microwave trio."),
            L.t("Notice: No lying flat at your desk. Use the pantry."),
            L.t("HR: Congrats to a colleague on “graduating”. Best of luck!"),
            L.t("Facilities: Restroom Wi-Fi throttled. Please focus."),
        ]
    }

    /// What anyone says while you focus.
    static var focusLines: [String] {
        [L.t("Grinding!"), L.t("Boss is watching"), L.t("Busy busy…"), L.t("Hustle hustle")]
    }

    /// What anyone says while you're away.
    static var idleLines: [String] {
        [L.t("Boss is out, slack time"), L.t("Slacking…"), L.t("Want to go home"), L.t("Seen, no reply")]
    }

    /// Each coworker's own desk lines, by coworker key.
    static func lines(for key: String) -> [String] {
        switch key {
        case "mochi": return [L.t("On it!"), L.t("Here to learn"), L.t("I'll look into it")]
        case "daifuku": return [L.t("Please sign in"), L.t("Boss is out!"), L.t("Parcel for you")]
        case "sakuramochi": return [L.t("final_v12.docx"), L.t("Use draft 1"), L.t("Make it pop")]
        case "cat": return [L.t("Bigger logo?"), L.t("Loading muse…"), L.t("Nap first")]
        case "dog": return [L.t("Deal closed!"), L.t("Hi friend!"), L.t("Buy now!")]
        case "mouse": return [L.t("Receipt?"), L.t("Next month"), L.t("Books don't add up")]
        case "bunny": return [L.t("Snacks here!"), L.t("Room booked"), L.t("My stapler!")]
        case "frog": return [L.t("Tried restarting?"), L.t("Ticket closed"), L.t("Hello? Dear?")]
        case "penguin": return [L.t("No Friday deploys"), L.t("Server alive"), L.t("Who ran rm -rf?")]
        case "duck": return [L.t("It's a feature"), L.t("Quack!"), L.t("Reproduced")]
        case "ghost": return [L.t("3 a.m. vibes"), L.t("Still here?"), L.t("Boo.")]
        case "office_cat": return [L.t("Works on my machine"), L.t("Don't touch legacy"), L.t("No new specs at 5pm")]
        case "lazy_bear": return [L.t("Do not disturb"), L.t("Paid nap"), L.t("Zzz")]
        case "rage_face": return [L.t("Quick change!"), L.t("Ship it tomorrow"), L.t("New requirement")]
        case "jinx": return [L.t("My fault again?"), L.t("Sorry!"), L.t("Blame me")]
        case "silly_bean": return [L.t("Synergy!"), L.t("We're family"), L.t("Think big")]
        case "panda": return [L.t("Quick sync?"), L.t("Status report?"), L.t("Circle back")]
        case "capybara": return [L.t("Stay calm"), L.t("We're family"), L.t("So what?")]
        case "barista": return [L.t("Coffee = life"), L.t("Fresh gossip"), L.t("Extra shot")]
        case "friday_cat": return [L.t("Is it Friday?"), L.t("Team outing!"), L.t("Weekend!")]
        case "onsen_capybara": return [L.t("Stretch!"), L.t("Drink water"), L.t("Breathe")]
        case "nomad_husky": return [L.t("Wi-Fi password?"), L.t("Working from a beach")]
        case "timezone_ghost": return [L.t("Morning? Night?"), L.t("Meeting at 3 a.m. mine")]
        case "pajama_bear": return [L.t("Camera off"), L.t("Pants optional")]
        default: return []
        }
    }

    /// How long a bubble stays up, and how often each desk speaks, in office ticks (seconds).
    static let bubbleTicks = 4
    static let bubbleEvery = 17

    /// The line a desk says on this tick, or nil while it's quiet. Desks are staggered so only one
    /// or two talk at a time, and a line stays the same for as long as its bubble is up.
    static func bubble(for coworker: Coworker, desk: Int, tick: Int, focusing: Bool) -> String? {
        let shifted = tick + desk * 6
        let phase = ((shifted % bubbleEvery) + bubbleEvery) % bubbleEvery
        guard phase < bubbleTicks else { return nil }
        let round = shifted / bubbleEvery
        let own = lines(for: coworker.key)
        let context = focusing ? focusLines : idleLines
        let pool = round % 3 == 2 || own.isEmpty ? context : own
        return pool[(round + desk) % pool.count]
    }

    /// The mood sticker on the wallet card.
    static func mood(focusing: Bool) -> String {
        focusing ? L.t("Mood: grinding") : L.t("Mood: fine (losing it)")
    }

    /// The stamp on the wallet card.
    static var stamp: String { L.t("CERTIFIED") }

    /// The banner over a new hire, by rarity.
    static func reveal(_ rarity: Rarity) -> String {
        switch rarity {
        case .n: return L.t("New hire!")
        case .r: return L.t("Nice pull")
        case .sr: return L.t("Rare pull!")
        case .ssr: return L.t("JACKPOT!!")
        }
    }

    /// Under a free desk.
    static var hiring: String { L.t("Hiring…") }
}
