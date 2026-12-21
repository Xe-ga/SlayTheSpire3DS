"""Regenerate language tables and update only the script pages in the art pack."""
from pathlib import Path
from power_assets import append_art
from ui_strings import add_fonts

def rebuild():
    chars, widths = [list(map(int, line.split('{')[1].split('}')[0].split(',')))
                     for line in Path("source/glyphs.h").read_text().splitlines()]
    n = int(Path('source/font_pages.h').read_text().split()[2])
    pages = []
    def emit(name, image, w, h):
        pages.append((name, image))
    add_fonts(emit, chars[:n], widths[:n])
    append_art(pages, compact=True)
    print(f'Updated {len(pages)} font pages')

if __name__ == '__main__':
    rebuild()
