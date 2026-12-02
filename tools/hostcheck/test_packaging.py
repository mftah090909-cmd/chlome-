#!/usr/bin/env python3
import pathlib, re, subprocess, tempfile, xml.etree.ElementTree as ET

CONTENT_ID = "IV0000-CHLM00001_00-CHLOMEBROWSER001"
assert len(CONTENT_ID) == 36
assert re.fullmatch(r"[A-Z0-9]{6}-[A-Z0-9]{9}_00-[A-Z0-9]{16}", CONTENT_ID)

root = pathlib.Path(__file__).resolve().parents[2]
with tempfile.TemporaryDirectory(prefix="chlome-gp4-test-") as td:
    work = pathlib.Path(td)
    (work / "eboot.bin").write_bytes(b"fake-eboot")
    (work / "sce_sys").mkdir()
    (work / "sce_sys" / "param.sfo").write_bytes(b"fake-sfo")
    gp4 = work / "test.gp4"
    cmd = ["python3", str(root / "tools" / "make_gp4.py"), "--out", str(gp4),
           "--content-id", CONTENT_ID, "eboot.bin", "sce_sys/param.sfo"]
    subprocess.run(cmd, cwd=work, check=True)
    doc = ET.parse(gp4).getroot()
    pkg = doc.find("./volume/package")
    assert pkg is not None and pkg.attrib["content_id"] == CONTENT_ID
    rootdir = doc.find("./rootdir")
    assert rootdir is not None
    eboot = rootdir.find("./file[@targ_name='eboot.bin']")
    sce_sys = rootdir.find("./dir[@targ_name='sce_sys']")
    param = sce_sys.find("./file[@targ_name='param.sfo']") if sce_sys is not None else None
    assert eboot is not None, "eboot.bin must be represented as a file in rootdir"
    assert param is not None, "nested SFO must be represented as a file under sce_sys"
    print("ok: PS4 content ID is exactly 36 characters")
    print("ok: GP4 XML parses")
    print("ok: rootdir distinguishes files from directories")

print("All packaging checks passed.")
