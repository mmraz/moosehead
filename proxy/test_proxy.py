import asyncio
import tempfile
import unittest
from pathlib import Path
from proxy import Proxy


class ProxyTest(unittest.IsolatedAsyncioTestCase):
    async def asyncSetUp(self):
        self.directory = tempfile.TemporaryDirectory()
        self.backends = []
        self.peer_ports = []

        async def game(reader, writer):
            self.backends.append(writer)
            self.peer_ports.append(writer.get_extra_info("peername")[1])
            writer.write(b"Welcome\n")
            await writer.drain()
            try:
                while line := await reader.readline():
                    if line.startswith(b"@mhs-restore:"):
                        token = line.strip().split(b":", 1)[1]
                        writer.write(b"Restored\n@MHS-RESTORED:" + token + b"\n\r")
                    else:
                        writer.write(b"echo: " + line)
                    await writer.drain()
            finally:
                writer.close()

        self.game = await asyncio.start_server(game, "127.0.0.1", 0)
        port = self.game.sockets[0].getsockname()[1]
        self.proxy = Proxy("127.0.0.1", port, self.directory.name)
        self.listener = await asyncio.start_server(self.proxy.accept, "127.0.0.1", 0)
        self.control = await asyncio.start_server(self.proxy.control, "127.0.0.1", 0)
        self.client, self.writer = await asyncio.open_connection(
            "127.0.0.1", self.listener.sockets[0].getsockname()[1])
        self.assertEqual(await asyncio.wait_for(self.client.readline(), 2), b"Welcome\n")

    async def asyncTearDown(self):
        self.writer.close()
        await self.writer.wait_closed()
        for writer in self.backends:
            writer.close()
        for server in (self.listener, self.control, self.game):
            server.close()
            await server.wait_closed()
        self.directory.cleanup()

    async def admin(self, command):
        reader, writer = await asyncio.open_connection("127.0.0.1", self.control.sockets[0].getsockname()[1])
        writer.write(command + b"\n")
        await writer.drain()
        response = await asyncio.wait_for(reader.readline(), 5)
        writer.close()
        await writer.wait_closed()
        return response

    async def test_forwards_game_input_and_output(self):
        self.writer.write(b"look\n")
        await self.writer.drain()
        self.assertEqual(await asyncio.wait_for(self.client.readline(), 2), b"echo: look\n")

    async def test_retains_connection_and_restores_session(self):
        self.assertEqual(await self.admin(b"pause"), b"paused\n")
        token = "0123456789abcdef0123456789abcdef"
        Path(self.directory.name, "sessions").write_text(f"{self.peer_ports[0]} {token} Player\n")
        self.assertEqual(await self.admin(b"resume"), b"resumed\n")
        output = await asyncio.wait_for(self.client.readuntil(b"Restored\n"), 2)
        self.assertIn(b"game is updating", output)
        self.assertNotIn(token.encode(), output)
        self.writer.write(b"look\n")
        await self.writer.drain()
        self.assertEqual(await asyncio.wait_for(self.client.readline(), 2), b"echo: look\n")

    async def test_creation_session_returns_to_login(self):
        self.assertEqual(await self.admin(b"pause"), b"paused\n")
        Path(self.directory.name, "sessions").write_text(f"{self.peer_ports[0]} - -\n")
        self.assertEqual(await self.admin(b"resume"), b"resumed\n")
        output = await asyncio.wait_for(self.client.readuntil(b"Please log in again.\n\r"), 2)
        self.assertIn(b"\xff\xfc\x01", output)
        self.assertIn(b"Welcome\n", output)

    async def test_cancel_continues_existing_session(self):
        self.assertEqual(await self.admin(b"pause"), b"paused\n")
        self.assertEqual(await self.admin(b"cancel"), b"cancelled\n")
        await asyncio.wait_for(self.client.readuntil(b"please wait.\n\r"), 2)
        self.writer.write(b"look\n")
        await self.writer.drain()
        self.assertEqual(await asyncio.wait_for(self.client.readline(), 2), b"echo: look\n")

    async def test_pause_waits_for_connection_being_opened(self):
        accepted, release = asyncio.Event(), asyncio.Event()
        game_connections = []

        async def slow_game(reader, writer):
            game_connections.append(writer)
            accepted.set()
            await release.wait()
            writer.write(b"Welcome\n")
            await writer.drain()
            await reader.read()
            writer.close()

        game = await asyncio.start_server(slow_game, "127.0.0.1", 0)
        proxy = Proxy("127.0.0.1", game.sockets[0].getsockname()[1], self.directory.name)
        listener = await asyncio.start_server(proxy.accept, "127.0.0.1", 0)
        control = await asyncio.start_server(proxy.control, "127.0.0.1", 0)
        reader, writer = await asyncio.open_connection("127.0.0.1", listener.sockets[0].getsockname()[1])
        await asyncio.wait_for(accepted.wait(), 2)
        admin_reader, admin_writer = await asyncio.open_connection("127.0.0.1", control.sockets[0].getsockname()[1])
        admin_writer.write(b"pause\n")
        await admin_writer.drain()
        result = asyncio.create_task(admin_reader.readline())
        await asyncio.sleep(.05)
        self.assertFalse(result.done())
        release.set()
        self.assertEqual(await asyncio.wait_for(result, 2), b"paused\n")
        writer.close()
        admin_writer.close()
        await writer.wait_closed()
        await admin_writer.wait_closed()
        # Python 3.12+ waits for active connections in server.wait_closed().
        # The paused proxy still owns its backend, so close both ends first.
        for session in list(proxy.sessions):
            session.writer.close()
            if session.backend:
                session.backend.close()
        for connection in game_connections:
            connection.close()
        for server in (listener, control, game):
            server.close()
            await asyncio.wait_for(server.wait_closed(), 2)
