#!/usr/bin/env python3
"""The order in which the game loads its kingdoms, from its own tables, put into the list of the package (nx2j order).

SystemData/WorldList.szs says for every kingdom which files each state of its story needs (Scenario1 ...: read under the
black screen of the way there) and which more it may need (WorldResource: read while the player plays), and the game
loads them in the order of these tables, except what the kingdom before had too. With that the read-ahead knows the way
into a kingdom nobody has played to yet. It adds one session through all the kingdoms and one for each other state, all
older than the sessions somebody played, which know what else is read. After a played session is added with nx2j order
it need not run again: the list keeps what it has.

    python3 games/mario-odyssey/kingdoms.py
"""
import struct
import sys
from pathlib import Path

GAME = Path(__file__).resolve().parent
sys.path.insert(0, str(GAME.parents[1]))
from engines.nintendoware import files  # noqa: E402
from nx2jaguar import order  # noqa: E402
from nx2jaguar.project import Project, ProjectError  # noqa: E402


def pieces(index):
    """{file: its pieces}"""
    d, at, first, found = index.read_bytes(), 20, 0, {}
    for _ in range(struct.unpack_from("<I", d, 16)[0]):
        _, size, kind, length = struct.unpack_from("<QQII", d, at)
        at += 24 + length
        if kind == 1:
            n = -(-size // order.PIECE)
            found[d[at - length:at].decode()] = range(first, first + n)
            first += n
    return found


def session(kingdoms, state, where):
    """What a way through these kingdoms reads, each in that state of its story."""
    read, before = [], set()
    for k in kingdoms:
        names = dict.fromkeys(f"{f['Name']}.{f['Ext']}" for table in (state, "WorldResource") for f in k[table])
        read += [p for name in names if name not in before for p in where.get(name, ())]
        before = set(names)
    return tuple(read)


def main():
    project = Project.load(GAME)
    romfs, index, out = project.path("romfs"), project.path("romfs_index"), project.output("romfs_order")
    if not romfs or not index.is_file():
        raise ProjectError("the RomFS and its index are needed (nx2j images)")
    tables = dict(files.sarc(files.yaz0((romfs / "SystemData/WorldList.szs").read_bytes())))
    kingdoms, where, image = files.tree(tables["WorldResource.byml"]), pieces(index), order.belongs_to(index)
    made = [session([k], state, where) for k in kingdoms for state in sorted(k) if state[:8] == "Scenario" and state != "Scenario1"]
    made.append(session(kingdoms, "Scenario1", where))
    order.write(out, order.merge([*made, *(order.read(out, image) if out.is_file() else ())]), image)


if __name__ == "__main__":
    try:
        main()
    except ProjectError as e:
        sys.exit(f"kingdoms: {e}")
