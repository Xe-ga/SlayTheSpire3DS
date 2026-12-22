"""Prepare relic text from the user's desktop files for the code-only update."""
import json
import re
import sys
from pathlib import Path

from ui_strings import item_desc, languages, norm, relics


def generate(root):
    def read(code):
        return json.loads((root / code / "relics.json").read_text(encoding="utf-8-sig"))

    def table(name, values):
        rows = ",\n".join(json.dumps(v, ensure_ascii=False) for v in values)
        return f"static const char *const {name}[]={{\n{rows}\n}};\n"

    ru = read("rus")
    ids = {r["NAME"].lower(): k for k, r in ru.items() if "NAME" in r}
    ids.update({"горящая кровь": "Burning Blood", "сумка подготовки": "Bag of Preparation",
                "песочные часы": "Mercury Hourglass", "флакон крови": "Blood Vial",
                "мешок шариков": "Bag of Marbles", "швартовая утка": "HornCleat"})
    standard = relics[:-3]  # The three hardware relics have their own port translations.
    keys = [ids[name.lower()] for name, _ in standard]
    if len(set(keys)) != len(keys):
        raise ValueError("Duplicate relic mapping")
    glyphs = Path("source/glyphs.h").read_text().splitlines()[0]
    chars = {chr(int(x)) for x in re.findall(r"\d+", glyphs)}
    names = [ru[k]["NAME"] for k in keys]
    effects = []
    for k, (_, short) in zip(keys, standard):
        # The original inserts gameplay values between localized fragments.
        numbers = {"MutagenicStrength": "3 3"}.get(k, short)
        effect = item_desc(ru[k], numbers, k)
        if not effect or set(effect + ru[k]["NAME"]) - chars or "[" in effect:
            raise ValueError(f"Check Russian relic description for {k}: {effect}")
        effects.append(effect)
    lore = []
    for code in languages:
        entries = read(code)
        for k in keys:
            line = norm(entries[k]["FLAVOR"])
            # An installed base has a fixed glyph atlas. Omit an unsupported quote intact.
            lore.append(line if set(line) <= chars else "")
    text = (table("ruRelicNames", names) + table("ruRelicEffects", effects) +
            table("relicStories", lore))
    out = Path("build/relic_lore.h")
    out.parent.mkdir(exist_ok=True)
    data = text.encode("utf-8")
    if not out.exists() or out.read_bytes() != data:
        out.write_bytes(data)
    print(f"{len(effects)} Russian relics, {len(lore) - lore.count('')} stories, {len(languages)} locales")


if __name__ == "__main__":
    generate(Path(sys.argv[1]) if len(sys.argv) > 1 else Path("build/bootstrap/localization"))
