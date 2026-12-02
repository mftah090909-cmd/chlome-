#!/usr/bin/env python3
import argparse, datetime, os, re
from xml.sax.saxutils import quoteattr

def tree(paths):
    root = {}
    for path in paths:
        parts = path.split("/")
        node = root
        for part in parts[:-1]:
            node = node.setdefault(part, {})
        node[parts[-1]] = None
    return root

def emit(node, depth, out):
    for name in sorted(node):
        pad = "\t" * depth
        if isinstance(node[name], dict):
            out.append(f"{pad}<dir targ_name={quoteattr(name)}>")
            emit(node[name], depth + 1, out)
            out.append(f"{pad}</dir>")
        else:
            out.append(f"{pad}<file targ_name={quoteattr(name)} />")

def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--out", required=True)
    ap.add_argument("--content-id", required=True)
    ap.add_argument("files", nargs="+")
    args = ap.parse_args()
    if not re.fullmatch(r"[A-Z0-9]{6}-[A-Z0-9]{9}_00-[A-Z0-9]{16}", args.content_id):
        ap.error("content ID must match PS4 format: 6-9_00-16 (36 characters)")
    paths = []
    for raw in args.files:
        path = raw.replace("\\", "/")
        if path.startswith("/") or ".." in path.split("/"):
            ap.error(f"unsafe package path: {raw}")
        if not os.path.isfile(raw):
            ap.error(f"package input does not exist or is not a file: {raw}")
        paths.append(path)
    if len(set(paths)) != len(paths):
        ap.error("duplicate package paths are not allowed")
    timestamp = datetime.datetime.now().strftime("%Y-%m-%d %H:%M:%S")
    lines = [
        '<?xml version="1.0"?>',
        '<psproject xmlns:xsd="http://www.w3.org/2001/XMLSchema" xmlns:xsi="http://www.w3.org/2001/XMLSchema-instance" fmt="gp4" version="1000">',
        "\t<volume>", "\t\t<volume_type>pkg_ps4_app</volume_type>",
        "\t\t<volume_id>PS4VOLUME</volume_id>", f"\t\t<volume_ts>{timestamp}</volume_ts>",
        f'\t\t<package content_id={quoteattr(args.content_id)} passcode="00000000000000000000000000000000" storage_type="digital50" app_type="full" />',
        '\t\t<chunk_info chunk_count="1" scenario_count="1">',
        '\t\t\t<chunks>', '\t\t\t\t<chunk id="0" layer_no="0" label="Chunk #0" />', '\t\t\t</chunks>',
        '\t\t\t<scenarios default_id="0">', '\t\t\t\t<scenario id="0" type="sp" initial_chunk_count="1" label="Scenario #0">0</scenario>', '\t\t\t</scenarios>',
        '\t\t</chunk_info>', '\t</volume>', '\t<files img_no="0">'
    ]
    for path in paths:
        lines.append(f"\t\t<file targ_path={quoteattr(path)} orig_path={quoteattr(path)} />")
    lines += ["\t</files>", "\t<rootdir>"]
    emit(tree(paths), 2, lines)
    lines += ["\t</rootdir>", "</psproject>"]
    with open(args.out, "w", newline="\n") as f:
        f.write("\n".join(lines) + "\n")

if __name__ == "__main__":
    main()
