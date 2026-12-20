"""One local Surge practice session, one UDP peer and one dash cooldown.

The game checks the destination and busy state before submitting an intent.
The server accepts no client time, cooldown or proposed verdict. The random
run token isolates sessions on loopback. It cannot attest to a local process.
"""
import argparse
import hmac
import json
import os
from pathlib import Path
import re
import select
import socket
import time


HOST = "127.0.0.1"
PROFILES = ("direct", "fixed", "jitter", "return")
UP_MS = (5, 95, 30, 70, 85, 15, 55, 45)
DOWN_MS = (5, 55, 15, 45, 50, 10, 35, 25)
MS = 1_000_000
SECOND = 1_000_000_000
COOLDOWN_NS = 4 * SECOND
TIMEOUT_NS = 300 * SECOND
MAX_REQUESTS = 2048
MAX_PACKETS = 8192
MAX_BYTES = 128
IDENTIFIER = re.compile(r"[a-f0-9]{32}")
REQUEST = re.compile(
    rb"D1 ([a-f0-9]{32}) ([a-f0-9]{32}) ([A-F0-9]{32}) ([1-9][0-9]{0,3}) (0|[1-9][0-9]{0,9})"
)


def delays(profile, n):
    """The test harness chooses each path before the game starts."""
    if type(n) is not int or n < 1:
        raise ValueError("Invalid request number")
    if profile == "direct":
        return 0, 0
    if profile == "fixed":
        return 50, 30
    if profile == "jitter":
        return UP_MS[(n - 1) % len(UP_MS)], 30
    if profile == "return":
        return 50, DOWN_MS[(n - 1) % len(DOWN_MS)]
    raise ValueError("Unknown path profile")


class Clock:
    """A 4 s cooldown begins at a successful grant, including at equality."""

    def __init__(self):
        self.deadline_ns = 0
        self._last = 0

    def decide(self, at_ns):
        if type(at_ns) is not int or at_ns < self._last:
            raise ValueError("Expected monotonic server nanoseconds")
        self._last = at_ns
        if at_ns < self.deadline_ns:
            return "C"
        self.deadline_ns = at_ns + COOLDOWN_NS
        return "G"


class Session:
    """Bounded stop-and-wait protocol. A duplicate cannot consume a grant."""

    def __init__(self, trial, profile, token):
        if (not IDENTIFIER.fullmatch(trial) or not IDENTIFIER.fullmatch(token)
                or profile not in PROFILES):
            raise ValueError("Invalid server configuration")
        self.trial = trial
        self.profile = profile
        self._token = token.encode("ascii")
        self.peer = self.session = self.pending = None
        self.cache = {}
        self.clock = Clock()
        self.received = self.duplicates = self.dropped = self.grants = 0

    def receive(self, data, address, recv_ns):
        """Return a cached reply if appropriate. Fresh decisions use advance()."""
        self.received += 1
        msg = REQUEST.fullmatch(data) if len(data) <= MAX_BYTES and address[0] == HOST else None
        if (not msg or not hmac.compare_digest(msg[1], self._token)
                or msg[2].decode("ascii") != self.trial):
            self.dropped += 1
            return
        session = msg[3].decode("ascii")
        n, seq = int(msg[4]), int(msg[5])
        if (n > MAX_REQUESTS or seq > 2**31 - 1 or
                (self.peer is not None and (self.peer != address or self.session != session))):
            self.dropped += 1
            return
        if n in self.cache:
            old_seq, verdict = self.cache[n]
            if seq != old_seq:
                self.dropped += 1
                return
            self.duplicates += 1
            return data + b" " + verdict.encode("ascii")
        if self.pending is not None:
            if (n, seq) == (self.pending["n"], self.pending["seq"]):
                self.duplicates += 1  # Coalesce while the original reply is queued.
            else:
                self.dropped += 1
            return
        if n != len(self.cache) + 1 or (n > 1 and seq <= self.cache[n - 1][0]):
            self.dropped += 1
            return
        self.peer, self.session = address, session
        up, down = delays(self.profile, n)
        self.pending = dict(trial=self.trial, session=session, profile=self.profile, n=n, seq=seq,
                            recv_ns=recv_ns, up_ms=up, down_ms=down, eligible_ns=recv_ns + up * MS)

    def advance(self, now_ns, send, journal):
        """Adjudicate on the actual server clock after the modeled inbound delay."""
        row = self.pending
        if row is None:
            return None
        if "decision_ns" not in row:
            now = now_ns()
            if now < row["eligible_ns"]:
                return row["eligible_ns"]
            before = self.clock.deadline_ns
            verdict = self.clock.decide(now)
            row.update(before_ns=before, decision_ns=now, verdict=verdict, after_ns=self.clock.deadline_ns)
        due = row["decision_ns"] + row["down_ms"] * MS
        if now_ns() < due:
            return due
        n, seq, verdict = row["n"], row["seq"], row["verdict"]
        suffix = f" {self.trial} {self.session} {n} {seq} {verdict}".encode("ascii")
        send(b"D1 " + self._token + suffix, self.peer)
        row["reply_ns"] = now_ns()
        journal.write(json.dumps(row, separators=(",", ":")) + "\n")
        journal.flush()
        self.cache[n] = (seq, verdict)
        self.grants += int(verdict == "G")
        self.pending = None
        return None

    def summary(self, clean):
        return dict(trial=self.trial, profile=self.profile, session=self.session,
                    received=self.received, decisions=len(self.cache), grants=self.grants,
                    denials=len(self.cache) - self.grants, duplicates=self.duplicates,
                    dropped=self.dropped, clean=clean and self.pending is None)


def publish(path, data):
    # Publish a complete object to the collector polling the ready file.
    temp = path.with_suffix(".part")
    with temp.open("x", encoding="ascii", newline="\n") as out:
        json.dump(data, out, separators=(",", ":"))
        out.write("\n")
    if os.name == "nt":
        temp.rename(path)  # On Windows rename refuses to replace existing files.
    else:
        os.link(temp, path)
        temp.unlink()


def serve(folder, state):
    stop = folder / "stop"
    if any((folder / name).exists() for name in ("ready.json", "stop", "server-end.json")):
        raise ValueError("Expected a fresh server directory")
    with (folder / "server.jsonl").open("x", encoding="ascii", newline="\n") as journal, \
            socket.socket(socket.AF_INET, socket.SOCK_DGRAM) as sock:
        if hasattr(socket, "SO_EXCLUSIVEADDRUSE"):
            sock.setsockopt(socket.SOL_SOCKET, socket.SO_EXCLUSIVEADDRUSE, 1)
        sock.bind((HOST, 0))
        sock.setblocking(False)
        epoch = time.monotonic_ns()

        def now_ns():
            return time.monotonic_ns() - epoch

        publish(folder / "ready.json", dict(host=HOST, port=sock.getsockname()[1],
                                            pid=os.getpid(), trial=state.trial, profile=state.profile))
        clean = False
        while now_ns() < TIMEOUT_NS and state.received < MAX_PACKETS:
            due = state.advance(now_ns, sock.sendto, journal)
            if stop.exists():
                clean = True
                break
            wait = .05 if due is None else min(.05, max(0, due - now_ns()) / SECOND)
            if not select.select([sock], [], [], wait)[0]:
                continue
            try:
                data, address = sock.recvfrom(MAX_BYTES + 1)
            except BlockingIOError:
                continue
            except OSError as exc:
                if getattr(exc, "winerror", None) != 10040:  # Windows rejects oversized UDP reads.
                    raise
                state.received += 1
                state.dropped += 1
                continue
            cached = state.receive(data, address, now_ns())
            if cached is not None:
                sock.sendto(cached, address)
        end = state.summary(clean)
        publish(folder / "server-end.json", end)
        return end["clean"]


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("folder", type=Path)
    parser.add_argument("trial")
    parser.add_argument("profile", choices=PROFILES)
    args = parser.parse_args()
    session = Session(args.trial, args.profile, os.environ.pop("SURGE_DASH_TOKEN", ""))
    raise SystemExit(0 if serve(args.folder, session) else 2)
