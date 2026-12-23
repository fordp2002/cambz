"""Put CambZ for a bare co-processor and its games in the directory GAMES of an ADFS hard disc. bare/rules.mk runs it,
in BrandySource's directory and with its Python.

    make_disc.py IMAGE PROGRAM

PROGRAM has its name on the disc and its addresses, as BrandySource's make_adfs.py wants them. What else is on the
disc is kept, with any saved games. A game that is only a URL, and not fetched, is left out.

Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 23 December 2026.
"""
import sys
import tomllib
from pathlib import Path

ROOT_DIRPATH = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT_DIRPATH / "tools"))
sys.path.insert(0, "tools")      # BrandySource's

import make_adfs  # noqa: E402
from cambz_disc import picture  # noqa: E402
from PIL import Image  # noqa: E402

TITLE_FILENAME = "CambZ Punting Beneath King's College.png"


def main(image, program):
    pictures_dirpath = Path(image).parent / "pictures"
    pictures_dirpath.mkdir(parents=True, exist_ok=True)

    def make_picture(name, source, dither, fit):
        filepath = pictures_dirpath / name
        filepath.write_bytes(picture.title_file(picture.screen_image(Image.open(source), dither, fit)[0])[0])
        return filepath

    title = make_picture("TITLE", ROOT_DIRPATH / "docs/images" / TITLE_FILENAME, "threshold", "stretch")
    files = [program, f"{title},GAMES.TITLE"]
    for filepath in sorted(ROOT_DIRPATH.glob("games/*/game.toml")):
        game = tomllib.loads(filepath.read_text(encoding="utf-8"))
        name = game["name"].upper()
        story = filepath.parent / game["story"]
        if not story.is_file():
            print(f"left out {name}: no {story}")
            continue
        files.append(f"{story},GAMES.{name}")
        art = filepath.parent / game.get("art", "")
        if art.is_file():
            made = make_picture(name, art, game.get("dither", "auto"), game.get("fit", "pad"))
            files.append(f"{made},GAMES._pic.{name}")
    make_adfs.main([image] + files)


if __name__ == "__main__":
    if len(sys.argv) != 3:
        raise SystemExit(__doc__)
    main(*sys.argv[1:])
