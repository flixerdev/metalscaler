"""Check the game-free deferred D3D11 test. The colored FX plane is synthetic."""
import sys
from pathlib import Path

from command_trace import records
from attribution import verify_pixels


def stripes(*colors):
    return b"".join(bytes.fromhex(c) * 640 for c in colors) * 1080


def check_run(run, masked):
    drive = run / "prefix/drive_c"
    with (drive / "consumer.log").open() as stream:
        lines = stream.readlines()
    states = [line.strip() for line in lines if line.startswith("proof blend ")]
    expected_state = (f"proof blend epoch=7553 independent={int(masked)} a2c=0 "
                      f"samples=abcd1235 rt0=15/0/0 rt1={0 if masked else 15}/0/0 eligible=1")
    if states != [expected_state]:
        raise ValueError(f"Incorrect inherited blend state in {run}")
    consumers = records(lines, 1)
    epochs = range(7553, 7565)
    if list(consumers) != [(7553, i) for i in epochs]:
        raise ValueError("Missing or reordered test decision")
    native = stripes("804020ff", "802010ff", "204060ff")
    fx = stripes("00ff00ff", "407f00ff", "204060ff")
    hud = stripes("00000000", "40000080", "204060ff")
    tiles = drive / "MetalScalerTiles"
    expected = set()
    for i in epochs:
        phase = (i - 7553) % 3
        c = consumers[7553, i]["consumer"]
        ticket = [(1, 0, 0, 0), (2, i, 0, 16200), (1, i, 4, 16200)][phase]
        if (c.stamp != i or c.serial != i - 7552 or c[5:] != ticket):
            raise ValueError(f"Incorrect GPU choice at {i}")
        # The ring archives the initial set and each source change only.
        if i != 7553 and phase == 0:
            continue
        paths = [tiles / f"proof-{i}-{n}.rgba" for n in range(4)]
        expected.update(paths)
        planes = [p.read_bytes() for p in paths]
        color = fx if phase == 1 else native
        if planes != [color, color, native, hud]:
            raise ValueError(f"Unexpected synthetic pixels at {i}")
        verify_pixels("reconstructed" if phase == 1 else "native", *planes)
    if set(tiles.glob("proof-*.rgba")) != expected:
        raise ValueError("Unexpected proof planes")
    print(run, len(epochs), "ordered stamps,", len(expected) // 4, "exact RGBA sets")


if __name__ == "__main__":
    if len(sys.argv) != 3:
        sys.exit("Usage: check_consumer_win.py DEFAULT_RUN MASKED_RUN")
    check_run(Path(sys.argv[1]), False)
    check_run(Path(sys.argv[2]), True)
