"""Check CambZ on a bare co-processor in the Beebium emulator: play the commands in tests/ in batch mode and compare
the transcripts with those expected, and play three games with the keyboard. bare/rules.mk runs it, in BrandySource's
directory and with its Python.

    check.py DIRECTORY ADDRESS

DIRECTORY is where bare/Makefile put CAMBZ and cambz.dat, and ADDRESS where CAMBZ is loaded, in hexadecimal. CPU, in the environment, is the co-processor. What the
checks leave, with pictures of the screen, goes in "check" there.

Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 23 December 2026.
"""
import difflib
import shutil
import sys
import time
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

ROOT_DIRPATH = Path(__file__).resolve().parent.parent
sys.path.insert(0, "tools")      # BrandySource's

import make_adfs  # noqa: E402
from beeb import Beeb, TimedOut, free_port  # noqa: E402
from PIL import Image  # noqa: E402

STORIES = {     # as in tools/check-host.sh
    "advent": "games/adventure/advent.z3",
    "catseye": "games/catseye/catseye.z3",
    "dejavu": "games/dejavu/dejavu.z3",
    "zsnake": "games/zsnake/zsnake.z5",
    "ext": "tests/ext.z5",
    "czech": "external/stories/czech/czech.z5",
    "praxix": "external/stories/praxix/praxix.z5",
}
FINISHED = 77                   # the user flag, when every transcript is done
ESCAPE_KEY = 0x275              # where the host keeps the values of OSBYTE 229,
FUNCTION_KEYS = 0x271           # 225
CURSOR_KEYS = 0x27D             # and 4
CURSOR_UP = 3, 9                # its row and column in the keyboard

failures = 0


def report(name, good, detail=""):
    global failures
    print(f"{'ok     ' if good else 'FAILED '} {name}")
    if not good:
        failures += 1
        print(detail)


def start(work_dirpath, name):
    """A Master 128 with its own copy of the saved machine and the disc NAME.dat."""
    machine = work_dirpath / f"{name}.beebium-machine"
    shutil.copytree("build/master.beebium-machine", machine, dirs_exist_ok=True, ignore=shutil.ignore_patterns("lock"))
    return Beeb(free_port(), str(work_dirpath / f"{name}.dat"), str(work_dirpath / f"{name}.log"), machine=str(machine))


def files_on(disc, directory=None):
    items = make_adfs.read_directory(disc.read_bytes(), make_adfs.ROOT)[1]
    if directory:
        items = next(item.items for item in items if item.key() == directory)
    return {item.key().decode(): item.data for item in items}


def check_transcripts(output_dirpath, work_dirpath, address):
    disc = work_dirpath / "batch.dat"
    for suffix in ".dat", ".dsc":
        disc.with_suffix(suffix).unlink(missing_ok=True)
    files = [f"{output_dirpath / 'CAMBZ'},CAMBZ,{address},{address}"]
    commands = ""
    names = []
    for name, story in STORIES.items():
        if not (ROOT_DIRPATH / story).is_file():
            print(f"left out {name}: no {story}, which tools/fetch-stories.sh fetches")
            continue
        names.append(name)
        files += [f"{ROOT_DIRPATH / story},{name.upper()}", f"{ROOT_DIRPATH}/tests/{name}.cmds,C{name.upper()}"]
        commands += f"SPOOL O{name.upper()}\rCAMBZ -b -i C{name.upper()} {name.upper()}\rSPOOL\r"
    go = work_dirpath / "GO"
    go.write_bytes(f"{commands}FX 1 {FINISHED}\r".encode())
    make_adfs.main([str(disc)] + files + [str(go)])

    beeb = start(work_dirpath, "batch")
    try:
        began = time.monotonic()
        beeb.type("EXEC GO")
        while beeb.flag() != FINISHED:
            if time.monotonic() - began > 300:
                report("transcripts", False, "not finished:\n" + beeb.text())
                break
            time.sleep(0.3)
        time.sleep(1)
    finally:
        beeb.close()

    found = files_on(disc)
    for name in names:
        # The command line comes before the transcript, and the next command after it
        text = found.get("O" + name.upper(), b"").decode("latin-1").replace("\r", "")
        # PiTubeDirect has a prompt of its own as well as the host's
        text = text.split(name.upper() + "\n", 1)[-1].rpartition("*SPOOL")[0].removesuffix("arm>")
        (work_dirpath / f"{name}.out").write_text(text, encoding="latin-1")
        wanted = (ROOT_DIRPATH / f"tests/{name}.out").read_text(encoding="latin-1")
        difference = difflib.unified_diff(wanted.splitlines(), text.splitlines(), "expected", "got", lineterm="", n=1)
        report(f"transcript of {name}", text.strip() == wanted.strip(), "\n".join(list(difference)[:25]))


def check_playing(output_dirpath, work_dirpath, address):
    for suffix in ".dat", ".dsc":
        shutil.copy(output_dirpath / f"cambz{suffix}", work_dirpath / f"play{suffix}")
    beeb = start(work_dirpath, "play")

    def picture(name):
        width, height, pixels = beeb.picture()
        image = Image.frombytes("RGB", (width, height), bytes(pixels), "raw", "BGRX")
        image.resize((width, height * 2)).save(work_dirpath / f"{name}.png")

    def expect(name, wanted):
        try:
            # The cursor is on the screen as well, half of the time
            beeb.wait_for(lambda text: wanted(text.rstrip("_ ")), 10)
        except TimedOut as error:
            picture("failed")
            report(name, False, str(error))
            raise
        report(name, True)

    def say(line, name, wanted):
        """At the game's prompt."""
        beeb.type(line)
        expect(name, lambda text: wanted in text.rpartition(">" + line)[2] and text.endswith(">"))

    peek = beeb.beeb.memory.address.peek
    settings = ESCAPE_KEY, FUNCTION_KEYS, CURSOR_KEYS
    try:
        before = [peek[address] for address in settings]
        beeb.type("DIR GAMES")
        time.sleep(1)
        beeb.type("CAMBZ ADVENT")
        time.sleep(5)
        picture("advent-title")
        beeb.key(" ")
        expect("advent: it starts", lambda text: "instructions? (y/n) >" in text)
        say("NO", "advent: a question", "small brick building")
        say("IN", "advent: a command", "Inside Building")
        say("GET LAMP", "advent: take something", "You pick up")
        beeb.type("SAVE")
        expect("advent: save asks for a name", lambda text: text.endswith("Save Filename:"))
        beeb.type("MYGAME")
        expect("advent: saved", lambda text: "MYGAME" in text.rpartition("Filename:")[2] and text.endswith(">"))
        say("DROP LAMP", "advent: drop it", "You")
        beeb.type("RESTORE")
        expect("advent: restore asks for a name", lambda text: text.endswith("Restore Filename:"))
        beeb.type("MYGAME")
        expect("advent: restored", lambda text: "MYGAME" in text.rpartition("Restore Filename:")[2] and text.endswith(">"))
        say("INVENTORY", "advent: as it was saved", "lantern")
        beeb.type("SAVE")
        expect("advent: save again", lambda text: text.endswith("Save Filename:"))
        beeb.type("ADVENT")
        expect("advent: not saved over the story", lambda text: "failed" in text.rpartition("Filename:")[2].lower())
        beeb.escape()
        say("LOOK", "advent: ESCAPE does nothing", "Building")
        picture("advent")
        beeb.type("QUIT")
        time.sleep(1)
        beeb.type("Y")
        expect("advent: back at the prompt", lambda text: text.endswith("*"))
        report("advent: the keys are as they were", [peek[address] for address in settings] == before)

        # A game with timed keys and the cursor keys, from its menu
        beeb.type("CAMBZ ZSNAKE")
        time.sleep(5)
        beeb.key(" ")
        expect("zsnake: its menu", lambda text: "New Game" in text)
        picture("zsnake-menu")
        beeb.key("\r")
        expect("zsnake: a game", lambda text: "New Game" not in text and "SCORE:" in text)
        picture("zsnake")
        # With no key pressed, the snake goes on until it meets a wall
        expect("zsnake: it moves by itself", lambda text: "- Quit" in text)
        # It takes only a small q, and the machine starts with CAPS LOCK on
        beeb.beeb.keyboard.tap_caps_lock()
        beeb.key("q")
        expect("zsnake: back at the prompt", lambda text: text.endswith("*"))

        beeb.type("CAMBZ ZOKOBAN")
        expect("zokoban: CambZ's picture", lambda text: "SPACE BAR" in text)
        beeb.key(" ")
        expect("zokoban: a level", lambda text: "Moves:   0" in text)
        beeb.beeb.keyboard.matrix_down(*CURSOR_UP)
        time.sleep(0.1)
        beeb.beeb.keyboard.matrix_up(*CURSOR_UP)
        expect("zokoban: a cursor key", lambda text: "Moves:" in text and "Moves:   0" not in text)
        picture("zokoban")
    except TimedOut:
        return
    finally:
        beeb.close()
    games = files_on(work_dirpath / "play.dat", b"GAMES")
    story = (ROOT_DIRPATH / STORIES["advent"]).read_bytes()
    report("the story is whole, and the saved game there", games["ADVENT"] == story and "MYGAME" in games)


def main(output, address):
    output_dirpath = Path(output)
    work_dirpath = output_dirpath / "check"
    work_dirpath.mkdir(exist_ok=True)
    with ThreadPoolExecutor() as pool:      # each has an emulator of its own
        for done in [pool.submit(check, output_dirpath, work_dirpath, address) for check in (check_transcripts, check_playing)]:
            done.result()
    if failures:
        raise SystemExit(f"{failures} failed")
    print("All passed")


if __name__ == "__main__":
    if len(sys.argv) != 3:
        raise SystemExit(__doc__)
    main(*sys.argv[1:])
