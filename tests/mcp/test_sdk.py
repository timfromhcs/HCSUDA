"""Exercise the MCP executable with an official Python SDK client."""

import json
import sys
from importlib.metadata import version
from pathlib import Path

import anyio
from mcp import StdioServerParameters


async def check_tools(client):
    listed = await client.list_tools()
    assert len(listed.tools) == 10
    status = await client.call_tool("hcsuda_status", {})
    assert json.loads(status.content[0].text)["product"] == "HCSUDA"


async def main():
    command = str(Path(sys.argv[1]).resolve())
    sdk_version = version("mcp")
    with anyio.fail_after(20):
        if sdk_version.startswith("1."):
            from mcp import ClientSession
            from mcp.client.stdio import stdio_client

            async with stdio_client(StdioServerParameters(command=command)) as (read, write):
                async with ClientSession(read, write) as client:
                    initialized = await client.initialize()
                    assert initialized.protocolVersion == "2025-11-25"
                    await check_tools(client)
        else:
            from mcp import Client

            for args, protocol in (
                ([], "2025-11-25"),
                (["--experimental-mcp-2026"], "2026-07-28"),
            ):
                target = StdioServerParameters(command=command, args=args)
                async with Client(target) as client:
                    assert client.protocol_version == protocol
                    assert client.server_info.name == "hcsbridge-mcp"
                    await check_tools(client)
    print(f"MCP_SDK_SMOKE_PASS sdk={sdk_version}")


anyio.run(main)
