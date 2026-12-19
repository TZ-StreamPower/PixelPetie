"""Subsets the pixel font to the characters the web demo can show, so iPhones don't download 4 MB."""
import pathlib, subprocess, sys
root = pathlib.Path(__file__).resolve().parent.parent
play = root / "site/play"
text = "".join((play / f).read_text(encoding="utf-8") for f in ["data.js", "ui.js", "app.js", "skins.js", "office.js", "index.html"])
chars = set(text) | {chr(c) for c in range(0x20, 0x7f)} | set("，。、：；！？「」『』（）《》…—·０１２３４５６７８９")
(root / "build-web").mkdir(exist_ok=True)
chars_file = root / "build-web/chars.txt"
chars_file.write_text("".join(sorted(chars)), encoding="utf-8")
src = root / "ios/Cubiclings/Resources/Fonts"
for name in ["FusionPixel12-TC", "PressStart2P"]:
    subprocess.run([sys.executable, "-m", "fontTools.subset", str(src / f"{name}.ttf"), f"--text-file={chars_file}",
                    "--flavor=woff2", f"--output-file={play / 'fonts' / (name + '.woff2')}", "--layout-features=*"], check=True)
