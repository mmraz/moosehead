#!/usr/bin/env python3
"""Keep MUD client connections open while the game is replaced."""
import argparse
import asyncio
import contextlib
import os
import socket
import sys
from pathlib import Path


class Session:
    def __init__(self, proxy, reader, writer):
        self.proxy, self.reader, self.writer = proxy, reader, writer
        self.backend = None
        self.port = None
        self.resumed = asyncio.Event()
        self.finished = asyncio.Event()

    async def open_backend(self, token=None):
        loop = asyncio.get_running_loop()
        deadline = loop.time() + 30
        while True:
            sock = None
            peer_file = None
            try:
                addresses = await loop.getaddrinfo(self.proxy.host, self.proxy.port,
                                                    family=socket.AF_INET, type=socket.SOCK_STREAM)
                address = addresses[0][4]
                with socket.socket(socket.AF_INET, socket.SOCK_DGRAM) as route:
                    route.connect(address)
                    local_ip = route.getsockname()[0]
                sock = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
                sock.setblocking(False)
                sock.bind((local_ip, 0))
                local_port = sock.getsockname()[1]
                peer_file = self.proxy.peers / f"{local_ip}_{local_port}"
                peer = self.writer.get_extra_info("peername")
                # Only the game and proxy can access this shared directory.
                fd = os.open(peer_file, os.O_WRONLY | os.O_CREAT | os.O_TRUNC, 0o600)
                with os.fdopen(fd, "w") as fp:
                    fp.write(f"{peer[0]} {peer[1]}\n")
                await asyncio.wait_for(loop.sock_connect(sock, address), 5)
                reader, writer = await asyncio.open_connection(sock=sock)
                break
            except (OSError, asyncio.TimeoutError):
                if sock:
                    sock.close()
                if peer_file:
                    peer_file.unlink(missing_ok=True)
                if loop.time() >= deadline:
                    raise
                await asyncio.sleep(1)
        self.backend = writer
        self.port = writer.get_extra_info("sockname")[1]
        if token:
            try:
                writer.write(f"@mhs-restore:{token}\n".encode())
                await writer.drain()
                marker = f"@MHS-RESTORED:{token}\n\r".encode()
                data = await asyncio.wait_for(reader.readuntil(marker), 30)
                # The greeting and normal login output are useful to the player;
                # the private restore marker is not.
                self.writer.write(data[:-len(marker)])
                await self.writer.drain()
            except Exception:
                writer.close()
                with contextlib.suppress(Exception):
                    await writer.wait_closed()
                raise
        else:
            try:
                greeting = await asyncio.wait_for(reader.read(4096), 30)
                if not greeting:
                    raise ConnectionError("game closed before its greeting")
                self.writer.write(greeting)
                await self.writer.drain()
            except Exception:
                writer.close()
                with contextlib.suppress(Exception):
                    await writer.wait_closed()
                raise
        return reader, writer

    async def client_to_game(self, writer):
        while data := await self.reader.read(65536):
            await self.proxy.active.wait()
            writer.write(data)
            await writer.drain()

    async def game_to_client(self, reader):
        while data := await reader.read(65536):
            self.writer.write(data)
            await self.writer.drain()

    async def run(self):
        try:
            while True:
                await self.proxy.active.wait()
                if not self.proxy.paused:
                    break
            self.proxy.opening += 1
            self.proxy.opening_done.clear()
            try:
                reader, writer = await self.open_backend()
            finally:
                self.proxy.opening -= 1
                if self.proxy.opening == 0:
                    self.proxy.opening_done.set()
            while True:
                tasks = [asyncio.create_task(self.client_to_game(writer)),
                         asyncio.create_task(self.game_to_client(reader))]
                done, pending = await asyncio.wait(tasks, return_when=asyncio.FIRST_COMPLETED)
                for task in done:
                    if task.exception():
                        print(f"proxy stream failed: {task.exception()}", file=sys.stderr, flush=True)
                for task in pending:
                    task.cancel()
                await asyncio.gather(*tasks, return_exceptions=True)
                if not self.proxy.paused:
                    break
                old_port = self.port
                writer.close()
                with contextlib.suppress(Exception):
                    await writer.wait_closed()
                await self.proxy.resume.wait()
                token = self.proxy.tokens.get(old_port)
                try:
                    reader, writer = await self.open_backend(token)
                except Exception:
                    if token is None:
                        self.writer.write(b"\n\rUnable to reconnect to the game. Please reconnect.\n\r")
                        await self.writer.drain()
                        break
                    try:
                        reader, writer = await self.open_backend()
                        token = None
                        self.writer.write(b"\n\rYour session could not be restored.\n\r")
                    except Exception:
                        self.writer.write(b"\n\rUnable to reconnect to the game. Please reconnect.\n\r")
                        await self.writer.drain()
                        break
                if token is None:
                    # The old connection was still logging in or creating a character.
                    self.writer.write(b"\xff\xfc\x01\n\rPlease log in again.\n\r")
                    await self.writer.drain()
                self.resumed.set()
        except Exception as exc:
            print(f"proxy session ended: {type(exc).__name__}: {exc}", file=sys.stderr, flush=True)
        finally:
            if self.backend:
                self.backend.close()
            self.writer.close()
            with contextlib.suppress(Exception):
                await self.writer.wait_closed()
            self.proxy.sessions.discard(self)
            self.finished.set()


class Proxy:
    def __init__(self, host, port, handoff_dir):
        self.host, self.port = host, port
        self.handoff_dir = Path(handoff_dir)
        self.peers = self.handoff_dir / "peers"
        self.peers.mkdir(parents=True, exist_ok=True, mode=0o700)
        for stale in self.peers.iterdir():
            if stale.is_file():
                stale.unlink()
        self.sessions = set()
        self.opening = 0
        self.opening_done = asyncio.Event()
        self.opening_done.set()
        self.paused = False
        self.active = asyncio.Event()
        self.active.set()
        self.resume = asyncio.Event()
        self.tokens = {}

    async def accept(self, reader, writer):
        session = Session(self, reader, writer)
        self.sessions.add(session)
        await session.run()

    async def control(self, reader, writer):
        try:
            command = (await asyncio.wait_for(reader.readline(), 5)).strip()
            if command == b"pause":
                if self.paused:
                    result = "already paused"
                else:
                    self.paused = True
                    self.resume.clear()
                    self.active.clear()
                    # Wait for connections already being established to reach
                    # the game before requesting the world snapshot.
                    await asyncio.wait_for(self.opening_done.wait(), 65)
                    for session in list(self.sessions):
                        session.resumed.clear()
                        with contextlib.suppress(OSError):
                            session.writer.write(b"\n\rThe game is updating; please wait.\n\r")
                    result = "paused"
            elif command == b"cancel":
                if not self.paused:
                    result = "not paused"
                else:
                    self.paused = False
                    self.tokens = {}
                    self.resume.set()
                    self.active.set()
                    result = "cancelled"
            elif command == b"resume":
                if not self.paused:
                    result = "not paused"
                else:
                    entries = (self.handoff_dir / "sessions").read_text().splitlines()
                    self.tokens = {}
                    for entry in entries:
                        port, token, _name = entry.split()
                        if token != "-":
                            self.tokens[int(port)] = token
                    sessions = [session for session in self.sessions if session.backend]
                    for session in sessions:
                        if session.backend:
                            session.backend.close()
                    self.resume.set()
                    # Wait concurrently: a failed connection must not delay
                    # every other player's restoration.
                    async def wait_for_session(session):
                        resumed = asyncio.create_task(session.resumed.wait())
                        finished = asyncio.create_task(session.finished.wait())
                        done, pending = await asyncio.wait(
                            [resumed, finished], timeout=90,
                            return_when=asyncio.FIRST_COMPLETED)
                        for task in pending:
                            task.cancel()
                        await asyncio.gather(*pending, return_exceptions=True)
                        if not done:
                            session.writer.close()
                            return False
                        return session.resumed.is_set()
                    outcomes = await asyncio.gather(*(wait_for_session(session) for session in sessions))
                    self.paused = False
                    self.active.set()
                    (self.handoff_dir / "sessions").unlink(missing_ok=True)
                    failures = outcomes.count(False)
                    result = "resumed" if not failures else f"error: {failures} session(s) could not reconnect"
            elif command == b"status":
                result = "paused" if self.paused else "running"
            else:
                result = "unknown command"
        except Exception as exc:
            result = f"error: {exc}"
        writer.write((result + "\n").encode())
        with contextlib.suppress(Exception):
            await writer.drain()
        writer.close()
        with contextlib.suppress(Exception):
            await writer.wait_closed()


async def serve(args):
    proxy = Proxy(args.host, args.port, args.handoff_dir)
    control = Path(args.control)
    control.unlink(missing_ok=True)
    control.parent.mkdir(parents=True, exist_ok=True)
    admin = await asyncio.start_unix_server(proxy.control, str(control))
    os.chmod(control, 0o600)
    game = await asyncio.start_server(proxy.accept, args.listen, args.listen_port)
    async with admin, game:
        await asyncio.gather(admin.serve_forever(), game.serve_forever())


async def command(path, action):
    reader, writer = await asyncio.open_unix_connection(path)
    writer.write((action + "\n").encode())
    await writer.drain()
    response = (await reader.readline()).decode().strip()
    print(response)
    writer.close()
    await writer.wait_closed()
    if response not in {"paused", "resumed", "running", "cancelled"}:
        raise SystemExit(1)


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("action", nargs="?", choices=["serve", "pause", "resume", "cancel", "status"], default="serve")
    parser.add_argument("--host", default=os.getenv("MHS_GAME_HOST", "moosehead-upstream"))
    parser.add_argument("--port", type=int, default=4000)
    parser.add_argument("--listen", default="0.0.0.0")
    parser.add_argument("--listen-port", type=int, default=4000)
    parser.add_argument("--handoff-dir", default="/data/handoff")
    parser.add_argument("--control", default="/run/mhs/control.sock")
    args = parser.parse_args()
    if args.action == "serve":
        asyncio.run(serve(args))
    else:
        asyncio.run(command(args.control, args.action))


if __name__ == "__main__":
    main()
