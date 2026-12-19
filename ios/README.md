# Cubiclings iOS app

SwiftUI app on top of the shared C++ core (`core/`), through the plain C API in
`core/include/pixelpetie/office_c.h` and a bridging header. Requirements and
milestones: [PRD](../docs/prd/cubiclings-ios-v1.md).

## Build

Needs a Mac with Xcode 16+ and [XcodeGen](https://github.com/yonaskolb/XcodeGen):

```bash
brew install xcodegen
cd ios
xcodegen generate          # creates Cubiclings.xcodeproj (not committed)
open Cubiclings.xcodeproj  # pick an iPhone simulator, Run
```

No Mac? CI builds the app and runs its unit tests on an iPhone simulator for
every push (`ios` job in `.github/workflows/ci.yml`).

## Layout

| Path | What |
|---|---|
| `project.yml` | XcodeGen spec: app target (compiles `../core/src` directly), unit tests |
| `Cubiclings/Model/OfficeStore.swift` | Owns the core office, settles it every second, saves to Application Support |
| `Cubiclings/Model/Coworker.swift` | Coworker names, intros and lines (English; translations in the catalog) and sprite rendering from the core |
| `Shared/Localizable.xcstrings` | String Catalog: every string the app and widgets show, English source + Traditional Chinese |
| `Cubiclings/InfoPlist.xcstrings` | Localized home-screen name and the Photos permission prompt |
| `Cubiclings/Views/` | Header, desks, job market (conveyor), job hop and its moving-day animation, focus bar |
| `Cubiclings/Views/Skin/` | Home-screen skins (`Skin`, palettes) and the arcade kit: chunky panels and buttons, tags, speech bubbles, stamp, notice ticker |
| `Cubiclings/Model/Memes.swift` | Meme copy: ticker notices, desk speech bubbles, mood sticker, hire-reveal banners |
| `Cubiclings/Resources/Fonts/` | Pixel fonts, SIL OFL: Fusion Pixel 12px (zh_hant) for text, Press Start 2P for big numbers |
| `CubiclingsTests/` | XCTest on the simulator |

`-demo -moving T` shows the job-hop moving-day animation held at T seconds (0–3), for screenshots.

Debug builds show a `DEV` button in the header that toggles the full-game unlock
until StoreKit arrives in M4.

## Widgets and Live Activity (M3)

- Target `CubiclingsWidgets` (WidgetKit extension) holds the home-screen widgets, the lock-screen widget and the focus Live Activity. It compiles the shared core too, so sprites render the same way.
- App and extension share `group.com.pixelpetie.cubiclings`: the save file and `widget.json` (the snapshot widgets project forward). Register this App Group for both bundle ids in the developer portal before the first device build.
- Launch with `-widgets` to see every widget and the Live Activity laid out at real sizes (CI screenshots this). `-hour N` pins the office window's sky.

## Strings (English and 繁體中文)

Every string the app shows is in the String Catalog `Shared/Localizable.xcstrings` (app and widget
extension both bundle it). In code, write the English text and look it up with `L.t`:

```swift
Text(L.t("Level \(level)"))   // key "Level %lld"; zh-Hant "等級 %lld"
```

- The English literal is the key; `\(…)` becomes `%@` (strings) or `%lld` (integers). In a zh-Hant value
  that reorders them, use positional placeholders (`%2$@`, `%1$lld`).
- Don't write a literal `%` in a key: interpolate `L.percent(10)` instead.
- When one English text needs two translations, give it its own key:
  `L.t(LocalizedStringResource("Shifts (payslip)", defaultValue: "Shifts"))`.
- Coworker names, intros, hire lines, boasts, signature moves and payslip roasts are English in Swift
  tables (`Coworker.swift`, `Roasts.swift`); their Chinese is in the catalog too.
- Company names and job titles come from the shared core (`core/library.json`), so `L.pick(en, zh)`
  chooses between the core's two strings.
- `L.t` resolves in the app's own language (Settings → Language, or the system's), not only the device's.

Open the catalog in Xcode to edit translations. `python3 tools/check_strings.py` (also in CI) fails when a
string in code has no catalog entry, an entry has no zh-Hant, or an entry is unused.
