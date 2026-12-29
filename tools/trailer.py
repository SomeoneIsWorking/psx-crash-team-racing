#!/usr/bin/env python3
"""Films the takes of the trailer (plan 0061) with psxport's `tools/port/film.py`.

    python3 tools/trailer.py                    every take, to scratch/film/takes/<name>.mov
    python3 tools/trailer.py four-cove ...      only these takes
    python3 tools/trailer.py --list

It needs a build in build/agent, the disc (PSXPORT_CTR_DISC), ffmpeg and a display; the workspace's `ally.py run` gives
all of them. A *moment* is a race reached through the game's menus and a warp, and saved as a state; a *take* loads its
moment. Every kart of a person is driven by an `Autopilot`, which looks at the kart and the track's own path and presses
that person's controller. In a take that is the other half of a `pair` the presses of the first are played again, so the
two line up picture by picture.

The game's music and voices are off and its effects are kept (the port's own Sound rows).
"""

from __future__ import annotations

import argparse
import math
import os
import subprocess
import sys
import threading
from collections.abc import Mapping
from dataclasses import dataclass, field
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "external/psxport/tools/port"))

import film as filming  # noqa: E402

SETTINGS = {"aspect": "1", "fps60": "1", "ires": "0", "PSXPORT_CTR_MUSIC_VOLUME": "0", "PSXPORT_CTR_VOICE_VOLUME": "0"}
NARROW, AS_IT_WAS, NATIVE = {"aspect": "0"}, {"fps60": "0"}, {"ires": "1"}
# The game tracker and what is read of it (game/title/native_ownership.h; the path: ctr-native's struct CheckpointNode).
TRACKER = 0x80096B20
LEVEL, DRIVERS = TRACKER + 0x160, TRACKER + 0x24EC
PATH_COUNT, PATH_NODES, NODE_BYTES = 0x148, 0x14C, 0xC
PLACE, HEADING = 0x2D4, 0x39A  # of a driver: x, y, z as 24.8, and the way it faces, 4096 a turn
BUTTONS = ("up", "down", "left", "right", "x", "o", "sq", "t", "r1", "r2", "l1", "l2")

Event = tuple[int, str]


@dataclass(frozen=True)
class Moment:
    race: str  # of RACES
    level: int | None = None  # a warp from that race
    drive: int = 420  # pictures from the race's start signal on, driven by the autopilots


@dataclass(frozen=True)
class Take:
    moment: str
    pictures: int  # of the finished take, at 60 a second
    events: tuple[Event, ...] = ()
    start: Mapping[str, str] = field(default_factory=dict)  # settings read when the game starts: a run for each set
    live: Mapping[str, str] = field(default_factory=dict)  # settings changed in the run
    pair: str = ""
    rate: int = 60  # pictures the game shows in a second of its time
    driven: int = 4  # people the autopilots drive for, of those in the race
    alone: bool = False  # leaves a menu, a changed key or the touch buttons behind: a run of its own


def person(number: int) -> str:
    return "" if number == 0 else f" p{number + 1}"


def taps(first: int, names: str, every: int = 14) -> tuple[Event, ...]:
    """Taps of the keyboard, one after the other."""
    return tuple((first + index * every, f"key {name} tap") for index, name in enumerate(names.split()))


def menu() -> tuple[Event, ...]:
    """The port's menu: Picture, then Controls, the keyboard's player to Nobody and back, and a new key for Drive."""
    look = taps(30, "escape return", 26) + taps(150, "backspace down down down return", 16)
    look += taps(260, "right", 1) + taps(330, "left", 1)
    return look + taps(380, "down " * 6, 10) + taps(456, "return", 1) + taps(510, "i", 1)


# What an autopilot's presses are on the touch screen, in a picture of 1920x1080: the stick, Drive and Item.
TOUCHES = {
    "press x": "touch 1 down 1736 616", "release x": "touch 1 up 1736 616", "tap o 6": "touch 2 tap 1502 899 6",
    "press left": "touch 0 move 60 700", "press right": "touch 0 move 600 700",
    "release left": "touch 0 move 330 700", "release right": "touch 0 move 330 700",
}


# From the main menu: a list of presses with the pictures to wait after each; "all" is every person.
RACES = {
    "alone": (1, ("down 20", "down 30", "x 80", "x 80", "x 80", "x 80", "all x 90", "x 80", "x 80")),
    "two": (2, ("down 20", "down 30", "x 80", "x 80", "down 20", "x 80", "x 90", "all x 100", "x 80", "x 80")),
    "four": (4, ("down 20", "down 20", "down 30", "x 80", "x 80", "down 20", "down 20", "x 90", "all x 100", "x 80", "x 80")),
    "battle": (4, ("down 20", "down 20", "down 20", "down 30", "x 80", "down 20", "down 20", "x 90", "all x 100", "x 90", "x 80")),
}
TEMPLE, SKYWAY, PARK, MINES = 4, 7, 14, 1  # the warp's places
MOMENTS = {
    "cove4": Moment("four"),
    "park4": Moment("four", PARK),
    "temple4": Moment("four", TEMPLE),
    "battle4": Moment("battle", drive=240),
    "cove2": Moment("two"),
    "park2": Moment("two", PARK),
    "cove1": Moment("alone"),
    "park1": Moment("alone", PARK),
    "temple1": Moment("alone", TEMPLE),
    "skyway1": Moment("alone", SKYWAY),
}
TAKES = {
    "four-cove": Take("cove4", 600),
    "four-park": Take("park4", 600),
    "four-temple": Take("temple4", 600),
    "four-battle": Take("battle4", 600),
    "two-cove": Take("cove2", 600),
    "two-park": Take("park2", 600),
    "wide-park": Take("park1", 420, pair="wide-park"),
    "wide-park-4x3": Take("park1", 420, start=NARROW, pair="wide-park"),
    "wide-temple": Take("temple1", 420, pair="wide-temple"),
    "wide-temple-4x3": Take("temple1", 420, start=NARROW, pair="wide-temple"),
    "fps-60": Take("park1", 420, pair="fps"),
    "fps-30": Take("park1", 420, start=AS_IT_WAS, pair="fps", rate=30),
    "sharp": Take("skyway1", 420, pair="sharp"),
    "sharp-native": Take("skyway1", 420, live=NATIVE, pair="sharp"),
    "speed-3x": Take("park1", 240, ((2, "key 53 down"), (236, "key 53 up")), rate=90),
    "quick": Take("cove1", 540, ((2, "key f5 tap"), (330, "key f9 tap"))),
    "menu": Take("cove1", 620, menu(), driven=0, alone=True),
    "touch": Take("park1", 420, ((2, "touch 0 down 330 700"),), alone=True),
    "end-park": Take("park1", 480),
    "end-skyway": Take("skyway1", 480),
}


def run_of(name: str) -> tuple[int, tuple[tuple[str, str], ...], str]:
    """What two takes must share to be filmed in one run."""
    take = TAKES[name]
    return RACES[MOMENTS[take.moment].race][0], tuple(take.start.items()), name if take.alone else ""


def signed(half: int) -> int:
    return half - 0x10000 if half & 0x8000 else half


class Track:
    """The path of the level that runs: its nodes and, for each, the next."""

    def __init__(self, client: filming.LiveClient) -> None:
        level = client.word(LEVEL)
        # A battle arena has none.
        count, nodes = client.word(level + PATH_COUNT), client.word(level + PATH_NODES)
        data: list[int] = []
        while len(data) < count * NODE_BYTES // 4:
            data += client.words(nodes + 4 * len(data), min(48, count * NODE_BYTES // 4 - len(data)))
        self.points = [(signed(data[at] & 0xFFFF), signed(data[at + 1] & 0xFFFF)) for at in range(0, len(data), 3)]
        self.next = [data[at + 2] & 0xFF for at in range(0, len(data), 3)]

    def ahead(self, x: float, z: float, reach: float, side: float) -> tuple[float, float]:
        """The point `reach` further along the path than the kart, `side` to the right of it."""
        at = min(range(len(self.points)), key=lambda index: math.dist(self.points[index], (x, z)))
        here = self.points[at]
        while True:
            then = self.points[self.next[at]]
            length = math.dist(here, then) or 1.0
            if reach <= length or self.next[at] == at:
                break
            reach, at, here = reach - length, self.next[at], then
        share = min(1.0, reach / length)
        way = ((then[0] - here[0]) / length, (then[1] - here[1]) / length)
        return here[0] + (then[0] - here[0]) * share + way[1] * side, here[1] + (then[1] - here[1]) * share - way[0] * side


class Autopilot(threading.Thread):
    """Drives one person's kart until told to stop; `pressed` keeps what it did, by picture."""

    def __init__(self, stage: Stage, number: int, clock) -> None:
        super().__init__(daemon=True)
        self.client = filming.LiveClient(stage.client.port)
        self.track, self.number, self.people, self.clock = stage.track, number, stage.people, clock
        self.stop, self.held = threading.Event(), set()
        self.say = lambda line: line  # how a press is sent
        self.pressed: list[Event] = []

    def press(self, line: str) -> None:
        line = self.say(line)
        self.pressed.append((self.clock(), line))
        self.client.send(line)

    def now(self) -> float:
        """The game's time in seconds, at any speed it runs."""
        return self.client.frames()["total"] / 60

    def rest(self, seconds: float) -> None:
        end = self.now() + seconds
        while self.now() < end and not self.stop.wait(0.01):
            pass

    def hold(self, button: str, down: bool) -> None:
        if down != (button in self.held):
            self.held ^= {button}
            self.press(f"{'press' if down else 'release'} {button}{person(self.number)}")

    def prey(self, here: tuple[float, float]) -> tuple[float, float]:
        """In a battle, which has no path: the nearest other kart."""
        others = [self.place(self.client.word(DRIVERS + 4 * number)) for number in range(self.people) if number != self.number]
        return min(others, key=lambda there: math.dist(there, here))

    def place(self, driver: int) -> tuple[float, float]:
        words = self.client.words(driver + PLACE, 3)
        x, z = ((value - (1 << 32) if value >> 31 else value) / 256 for value in (words[0], words[2]))
        return x, z

    def back(self) -> None:
        self.hold("x", False)
        self.hold("sq", True)
        self.hold("down", True)
        self.rest(0.9)
        self.hold("down", False)
        self.hold("sq", False)
        self.hold("x", True)
        self.rest(0.4)

    def run(self) -> None:
        driver = self.client.word(DRIVERS + 4 * self.number)
        side, turn = (-150, 150, -50, 50)[self.number], 0
        self.hold("x", True)
        seen, since = self.place(driver), self.now()
        while not self.stop.is_set():
            x, z = self.place(driver)
            if math.dist((x, z), seen) > 120:
                seen, since = (x, z), self.now()
            elif self.now() - since > 1.0:  # against a wall: back off, then go on
                self.back()
                seen, since = self.place(driver), self.now()
                continue
            heading = self.client.word(driver + (HEADING & ~3)) >> 16 & 0xFFF
            goal = self.track.ahead(x, z, 900, side) if self.track.points else self.prey((x, z))
            wanted = round(math.atan2(goal[0] - x, goal[1] - z) * 2048 / math.pi) & 0xFFF
            off = (wanted - heading + 2048) % 4096 - 2048
            self.hold("left", off > 90)
            self.hold("right", off < -90)
            turn += 1
            if turn % 60 == 20 + 10 * self.number:
                self.press(f"tap o 6{person(self.number)}")


class Stage(filming.Film):
    """One run of the game, with its people at the controllers."""

    states: dict[str, Path] = {}  # by moment, shared by the runs
    scripts: dict[str, list[Event]] = {}  # by pair: what the autopilots pressed in the first take

    def __init__(self, people: int, start: Mapping[str, str], out: Path, size: tuple[int, int], port: int) -> None:
        self.takes, self.people, self.scale = out, people, size[0] / 1920
        super().__init__(ROOT / "build/agent/bin/ctr_port", out.parent / "runs" / f"people{people}",
                         disc=os.environ["PSXPORT_CTR_DISC"], settings=SETTINGS | dict(start), size=size, port=port)
        self.track: Track | None = None
        self.wait(600)
        self.send("key p tap")
        self.wait(520)  # until the main menu listens
        for number in range(1, people):  # a controller joins with its first press
            self.send(f"tap l1 6{person(number)}")
            self.wait(12)
        self.title = self.out / "title.state"
        self.send(f"state save {self.title}")

    def load(self, state: Path) -> None:
        if "loaded" not in (reply := self.send(f"state load {state}")):
            raise RuntimeError(f"{state.name}: {reply}")

    def release(self) -> None:
        for number in range(self.people):
            for button in BUTTONS:
                self.send(f"release {button}{person(number)}")

    def pilots(self, people: int, clock, touch: bool = False) -> list[Autopilot]:
        self.track = Track(self.client)
        crew = [Autopilot(self, number, clock) for number in range(min(people, self.people))]
        if touch:
            for pilot in crew:
                pilot.say = lambda line: self.placed(TOUCHES.get(line, line))
        for pilot in crew:
            pilot.start()
        return crew

    def dismiss(self, crew: list[Autopilot]) -> list[Event]:
        for pilot in crew:
            pilot.stop.set()
        for pilot in crew:
            pilot.join()
        return sorted((event for pilot in crew for event in pilot.pressed), key=lambda event: event[0])

    def moment(self, name: str) -> Path:
        if name not in self.states:
            moment = MOMENTS[name]
            self.load(self.title)
            self.wait(10)
            for step in RACES[moment.race][1]:
                *who, button, pictures = step.split()
                for number in range(self.people if who else 1):
                    self.send(f"tap {button} 6{person(number)}")
                    self.wait(8)
                self.wait(int(pictures))
            self.wait(260)
            if moment.level is not None:
                print(f"[trailer] {name}: {self.send(f'warp {moment.level}')}", flush=True)
                self.wait(420)
            crew = self.pilots(self.people, lambda: 0)
            self.wait(moment.drive)
            path = self.takes.parent / "runs" / f"{name}.state"
            self.send("pause")
            print(f"[trailer] {name}: {self.send(f'state save {path}')}", flush=True)
            self.send("play")
            self.dismiss(crew)
            self.release()
            self.states[name] = path
        return self.states[name]

    def placed(self, line: str) -> str:
        """A touch given for 1920x1080, at this film's size."""
        words = line.split()
        if words[0] == "touch" and words[2] != "up":
            words[3:5] = [str(round(int(word) * self.scale)) for word in words[3:5]]
        return " ".join(words)

    def shoot(self, name: str) -> None:
        take = TAKES[name]
        state = self.moment(take.moment)
        if name == "touch":  # the first touch only brings up the buttons, and they stay
            for _ in range(2):
                self.send(self.placed("touch 3 tap 960 330 4"))
                self.wait(60)
        self.load(state)
        self.wait(4)  # the picture that stood before the load is gone
        self.send("pause")
        self.load(state)
        for key, value in take.live.items():
            self.send(f"setires {value}" if key == "ires" else f"cvar {key} {value}")
        share = take.rate / 60
        pictures = round(take.pictures * share)
        first = self.client.frames()["total"]
        told = self.scripts.get(take.pair, []) if take.pair else []
        crew = [] if told else self.pilots(take.driven, lambda: round((self.client.frames()["total"] - first) / share), name == "touch")
        filming.FPS = take.rate
        events = [(max(2, round(at * share)), self.placed(line)) for at, line in (*take.events, *told)]
        path = self.take(name, pictures, [(1, "play"), *events])
        script = self.dismiss(crew)
        if take.pair and not told:
            self.scripts[take.pair] = script
        self.release()
        for key in take.live:
            self.send(f"setires {SETTINGS['ires']}" if key == "ires" else f"cvar {key}")
        if take.rate != 60:
            even = path.with_suffix(".even.mov")
            subprocess.run(["ffmpeg", "-loglevel", "error", "-y", "-i", str(path), "-vf", "fps=60", "-c:v", "libx264", "-preset", "veryfast",
                            "-crf", "8", "-pix_fmt", "yuv444p", "-c:a", "copy", str(even)], check=True)
            even.replace(path)
        path.replace(self.takes / path.name)


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("takes", nargs="*")
    parser.add_argument("--list", action="store_true")
    parser.add_argument("--out", type=Path, default=ROOT / "scratch/film/takes")
    parser.add_argument("--size", default="1920x1080", help="a smaller one for a trial")
    parser.add_argument("--port", type=int, default=6163, help="the control port, one for each game that runs at a time")
    options = parser.parse_args()
    wanted = options.takes or list(TAKES)
    if unknown := [name for name in wanted if name not in TAKES]:
        parser.error(f"no such take: {', '.join(unknown)}")
    if options.list:
        for name in wanted:
            print(f"{name:20} {TAKES[name].pictures / 60:4.1f} s  {TAKES[name].moment}")
        return 0
    width, height = map(int, options.size.split("x"))
    out = options.out.resolve()
    out.mkdir(parents=True, exist_ok=True)
    for run in sorted({run_of(name) for name in wanted}, key=lambda run: (run[0], bool(run[1]), run)):
        with Stage(run[0], dict(run[1]), out, (width, height), options.port) as stage:
            for name in wanted:
                if run_of(name) == run:
                    stage.shoot(name)
                    print(f"[trailer] {name}: done", flush=True)
    return 0


if __name__ == "__main__":
    sys.exit(main())
