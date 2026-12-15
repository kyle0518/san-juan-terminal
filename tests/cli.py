"""Play through the real single-key interface as well as seeded CPU matches."""

import os
from pathlib import Path
import re
import select
import signal
import termios
from subprocess import PIPE, Popen, run
import sys
from time import monotonic, sleep

GAME = Path(sys.argv[1]).resolve()
ANSI = re.compile(r"\x1b\[[0-9;]*[mHJ]")


def invoke(*args, keys="", expected=0):
    proc = run([GAME, *map(str, args)], input=keys, capture_output=True, text=True, timeout=5)
    assert proc.returncode == expected, (args, proc.stderr, proc.stdout[-400:])
    assert not proc.stderr or expected != 0, proc.stderr
    return proc.stdout


def verify_scores(text, players):
    rows = re.findall(r"Player (\d+): buildings=(\d+) points=(\d+) hand=(\d+) goods=(\d+)", text)
    assert len(rows) == players, text[-500:]
    scores = {}
    maximum = 0
    for seat, built, points, hand, goods in rows:
        scores[seat] = (int(points), int(hand) + int(goods))
        maximum = max(maximum, int(built))
        assert 0 <= int(goods) <= int(built)
    assert maximum == 12
    winners = [seat for seat in scores if scores[seat] == max(scores.values())]
    assert "Winner(s): " + " ".join(winners) + "\n" in text, (winners, text[-500:])


def play(players, seed, escape=False, difficulty="normal"):
    """Make ordinary choices from prompts; no in-process control or game hooks."""
    proc = Popen([GAME, "--play", "--seed", str(seed), "--players", str(players),
                  "--difficulty", difficulty, "--rollouts", "3"],
                 stdout=PIPE, stdin=PIPE, stderr=PIPE)
    transcript = ""
    events = 0
    roles = []
    tried = False
    deadline = monotonic() + 15
    try:
        while True:
            remaining = deadline - monotonic()
            if remaining < 0 or not select.select([proc.stdout], [], [], remaining)[0]:
                raise AssertionError("Prompt stalled: " + transcript[-600:])
            data = os.read(proc.stdout.fileno(), 65536)
            if not data:
                break
            transcript += ANSI.sub("", data.decode())
            lines = transcript.splitlines()
            prompt = lines[-1]
            # A prompt is flushed before the next read. In a long table the
            # terminal may deliver part of the line in an earlier read.
            if not transcript.endswith("\n"):
                continue
            key = None
            if prompt == "Please choose a role:":
                role_line = transcript.rsplit("Available roles:\n", 1)[1].splitlines()[0]
                choices = re.findall(r"\(([1-5])\)", role_line)
                preferred = str(len(roles) % 5 + 1)
                key = preferred if preferred in choices else choices[0]
                roles.append(key)
            elif prompt.startswith(("Do you want to choose", "Cost after discounts:", "Library:")):
                key = "y"
            elif prompt.startswith("Please select a card to build"):
                options = re.findall(r"\(([\da-z])\)=(\d+)", lines[-2])
                assert options, transcript[-800:]
                key = min(options, key=lambda pair: int(pair[1]))[0] if not tried else "0"
                tried = True
            elif prompt.startswith(("Please choose one card to discard", "You need to select one",
                                    "Pay ")):
                key = "1"
            elif prompt.startswith(("Choose one empty", "Choose one building", "Please choose one card to put",
                                    "Crane:", "Black market:")):
                key = "0"
            elif prompt.startswith("This round ends."):
                tried = False
                key = "\x1b" if escape else " "
            elif prompt.startswith("Press any key"):
                key = " "
            if key:
                proc.stdin.write(key.encode())
                proc.stdin.flush()
                events += 1
        assert proc.wait(timeout=2) == 0, proc.stderr.read().decode()
        assert not proc.stderr.read()
        assert roles and events > 5
        if escape:
            assert "This round ends." in transcript and "Winner(s)" not in transcript
        else:
            verify_scores(transcript, players)
            assert int(re.search(r"Player 1: buildings=(\d+)", transcript)[1]) > 1
            assert "SCORE BREAKDOWN" in transcript
        return set(roles)
    finally:
        if proc.poll() is None:
            proc.kill()
            proc.wait()
        proc.stdin.close()
        proc.stdout.close()
        proc.stderr.close()


def check_tty():
    # A genuine terminal must accept a single key without Enter and restore
    # its line buffering and echo if interrupted while blocked on input.
    for interrupt in (False, True):
        master, slave = os.openpty()
        before = termios.tcgetattr(slave)
        proc = Popen([GAME], stdin=slave, stdout=slave, stderr=PIPE)
        try:
            end = monotonic() + 3
            while termios.tcgetattr(slave)[3] & termios.ICANON:
                assert monotonic() < end, "terminal did not enter single-key mode"
                sleep(.01)
            if interrupt:
                proc.send_signal(signal.SIGINT)
            else:
                os.write(master, b"0")
            assert proc.wait(timeout=3) == (-signal.SIGINT if interrupt else 0)
            assert termios.tcgetattr(slave) == before
            assert not proc.stderr.read()
        finally:
            if proc.poll() is None:
                proc.kill()
                proc.wait()
            proc.stderr.close()
            os.close(slave)
            os.close(master)


def check_trace():
    trace = invoke("--demo", "--trace", "--players", 2, "--seed", 42)
    phases = re.findall(r"^Round (\d+) \| Player (\d+) \| (\w+)", trace, re.M)
    seen = {}
    for turn, player, role in phases:
        history = seen.setdefault(int(turn), [])
        assert int(player) == 1 + ((int(turn) - 1 + len(history)) % 2)
        assert role not in history
        history.append(role)
    assert phases[-1][2] == "Builder"
    assert all(len(roles) == 3 for roles in list(seen.values())[:-1])
    assert trace == invoke("--demo", "--trace", "--players", 2, "--seed", 42)


def check_shortcuts_and_payment():
    args = ("--play", "--players", 2)
    output = invoke(*args, keys="?/1@11!=:99\nQnQy")
    for expected in ("HOW TO PLAY", "printed cost", "Produces indigo.", "RECENT ACTIONS",
                     "SCORE BREAKDOWN", "Invalid choice", "Leave this game"):
        assert expected in output, (expected, output[-500:])
    assert "Winner(s):" not in output
    # Pick a legal two-card payment using only what this platform's deal prints.
    for seed in range(32):
        preview = invoke(*args, "--seed", seed, keys="11y")
        choices = re.findall(r"\((\d)\)=([23])", preview)
        if choices:
            break
    assert choices
    choice = choices[0][0]
    cancelled = invoke(*args, "--seed", seed, keys="11y" + choice + "y10")
    assert "Pay " in cancelled and cancelled.count("Buildable (key") == 2
    hands = re.findall(r"HAND  \{printed cost\}\n((?:\(.*\n)+)", cancelled)
    assert len(hands) >= 2 and hands[-1] == hands[-2]
    assert "Winner(s):" not in cancelled


def check_expert():
    for n in (2, 3, 4):
        args = ("--demo", "--players", n, "--seed", 23, "--rollouts", 3,
                "--expert-seat", n, "--difficulty", "tactical")
        plain = invoke(*args)
        assert plain == invoke(*args)
        verify_scores(plain, n)
        stats = invoke(*args, "--ai-stats")
        assert re.sub(r"^Search .*\n", "", stats, flags=re.M) == plain
        decisions = re.findall(r"Search P(\d+) (\w+) candidates=(\d+) rollouts=(\d+)", stats)
        assert {d[1] for d in decisions} == {"role", "build"}
        for seat, _, choices, sims in decisions:
            assert int(seat) == n
            assert int(sims) == (3 * int(choices) if int(choices) > 1 else 0)
        verify_scores(invoke("--demo", "--players", n, "--seed", 123,
                             "--difficulty", "expert", "--rollouts", "2"), n)


def main():
    check_tty()
    check_trace()
    check_shortcuts_and_payment()
    check_expert()
    assert "--demo" in invoke("--help")
    for args in (("--players", 1), ("--players", 5), ("--seed", -1),
                 ("--seed", "4294967296"), ("--difficulty", "unknown"),
                 ("--demo", "--play"), ("--trace",), ("--rollouts", 0), ("--rollouts", 65),
                 ("--demo", "--players", 2, "--expert-seat", 3), ("--expert-seat", 1),
                 ("--demo", "--difficulty", "expert", "--expert-seat", 2), ("--ai-stats",), ("--players",), ("--unknown",)):
        invoke(*args, expected=2)
    assert "Options" in invoke(keys="0")
    assert "minimum number of players is 2" in invoke(keys="233300")
    assert "Difficulty: Practice" in invoke(keys="21100")
    assert "Please choose one card" in invoke("--play", keys="")
    assert "Please choose a role" in invoke("--play", keys="1")
    matches = 0
    for players in (2, 3, 4):
        for difficulty in ("normal", "easy", "practice"):
            for seed in (0, 1, 3, 7, 12, 22, 42, 88, 99, 4294967295):
                args = ("--demo", "--players", players, "--seed", seed, "--difficulty", difficulty)
                output = invoke(*args)
                assert "\x1b" not in output and "Press any key" not in output
                verify_scores(output, players)
                if seed == 42:
                    assert output == invoke(*args)
                matches += 1
    seen = set()
    for players in (2, 3, 4):
        seen.update(play(players, 42))
    play(2, 7, escape=True)
    play(3, 71, difficulty="expert")
    assert seen == set("12345"), seen
    print(f"{matches} legacy CPU matches, Expert budget/rotation, 4 full human-seat games, shortcuts, payment cancellation and TTY: OK")


if __name__ == "__main__":
    main()
