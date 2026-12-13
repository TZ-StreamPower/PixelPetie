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
| `Cubiclings/Model/Coworker.swift` | Coworker names (EN / 繁中) and sprite rendering from the core |
| `Cubiclings/Views/` | Header, desks, job market (conveyor), job hop, focus bar |
| `CubiclingsTests/` | XCTest on the simulator |

Debug builds show a `DEV` button in the header that toggles the full-game unlock
until StoreKit arrives in M4.

## Widgets and Live Activity (M3)

- Target `CubiclingsWidgets` (WidgetKit extension) holds the home-screen widgets, the lock-screen widget and the focus Live Activity. It compiles the shared core too, so sprites render the same way.
- App and extension share `group.com.pixelpetie.cubiclings`: the save file and `widget.json` (the snapshot widgets project forward). Register this App Group for both bundle ids in the developer portal before the first device build.
- Launch with `-widgets` to see every widget and the Live Activity laid out at real sizes (CI screenshots this). `-hour N` pins the office window's sky.
