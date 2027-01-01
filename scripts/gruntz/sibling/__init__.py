"""gruntz.sibling - compare retail's functions with the other builds we hold.

    gruntz sibling --set-root DIR
        Record where the build files are, once for every worktree.

    gruntz sibling root
        Print the recorded folder(s), for a script.

    gruntz sibling status [--rescan]
        Which builds of config/siblings.toml were found under the root.

    gruntz sibling find <rva|mangled-name>
        One retail function across every build: where its bytes occur
        unchanged, where the same instructions stand with other numbers in
        them (same-shape: another class layout), and where another version
        stands and how it differs (same-mix, changed).

    gruntz sibling census [--unmatched] [--tsv PATH]
        The same for every labelled function (or only MAX < 100), and the
        counts per build.

    gruntz sibling diff <rva|mangled-name> <build> [--at ADDRESS]
                        [--context N]
        Retail's version beside that build's, as normalised disassembly,
        with the numbers that differ marked.

    gruntz sibling ours [<rva|mangled-name> ...]
        The functions below 100 whose code as WE compile it is another
        build's version, or nearer to one than to retail's.

    gruntz sibling check <unit> [--function NAME]
        Which builds contain the bytes OUR object for that unit compiles to.

The build files live outside the repo: --root DIR, $GRUNTZ_SIBLINGS or the
recorded folder, in this order. They are read as data and never executed. Usage and limits:
docs/tooling/sibling.md.

rc: 0 answered, 1 answered with a difference (a build is missing, a function
differs), 2 a prerequisite is missing.
"""

from __future__ import annotations

import sys

from gruntz.manifest import unit_name


def main(argv=None) -> int:
    import argparse

    ap = argparse.ArgumentParser(
        prog="gruntz sibling", description=__doc__,
        formatter_class=argparse.RawDescriptionHelpFormatter)
    common = argparse.ArgumentParser(add_help=False)
    common.add_argument("--root", action="append",
                        help="folder holding the build files (repeatable; "
                             "default: $GRUNTZ_SIBLINGS, else the folder "
                             "--set-root recorded)")
    common.add_argument("--rescan", action="store_true",
                        help="walk the root again instead of using the index")
    tabled = argparse.ArgumentParser(add_help=False)
    tabled.add_argument("--jobs", type=int, default=8,
                        help="builds compared in parallel (default 8)")
    tabled.add_argument("--refresh", action="store_true",
                        help="recompute the cached tables")
    ap.add_argument("--set-root", action="append", metavar="DIR",
                    help="record the folder that holds the build files in the "
                         "repository's git directory, for every worktree "
                         "(repeatable)")
    sub = ap.add_subparsers(dest="verb")
    sub.add_parser("root", parents=[common], help="print the folder(s) in use")

    sub.add_parser("status", parents=[common],
                   help="which configured builds were found")

    f = sub.add_parser("find", parents=[common, tabled],
                       help="one function across every build")
    f.add_argument("function", help="retail RVA or mangled name")

    c = sub.add_parser("census", parents=[common, tabled],
                       help="every function across every build")
    c.add_argument("--unmatched", action="store_true",
                   help="only functions whose MAX is below 100")
    c.add_argument("--tsv", metavar="PATH",
                   help="write the table there; print only the counts")

    d = sub.add_parser("diff", parents=[common, tabled],
                       help="retail's version beside one build's")
    d.add_argument("function", help="retail RVA or mangled name")
    d.add_argument("build", help="a key of config/siblings.toml")
    d.add_argument("--at", metavar="ADDRESS",
                   help="compare with the code at this address of the build "
                        "instead of the located counterpart")
    d.add_argument("--context", type=int, metavar="N",
                   help="only the rows that differ and N rows around each")
    d.add_argument("--width", type=int, default=46,
                   help="width of the left column (default 46)")

    o = sub.add_parser("ours", parents=[common, tabled],
                       help="which other version our compiled code is")
    o.add_argument("functions", nargs="*",
                   help="retail RVAs or mangled names (default: every "
                        "function below MAX 100)")

    k = sub.add_parser("check", parents=[common],
                       help="which builds contain our compiled bytes")
    k.add_argument("unit", type=unit_name, help="a unit of build/objdiff/base")
    k.add_argument("--function", metavar="NAME",
                   help="only functions whose symbol contains NAME")
    k.add_argument("--min-bytes", type=int, default=None,
                   help="fewest fixed bytes worth searching (default 24)")

    args = ap.parse_args(argv)
    if args.set_root or args.verb in (None, "root"):
        if args.verb is None and not args.set_root:
            ap.error("name a verb, or --set-root DIR")
        from gruntz.sibling import builds
        try:
            if args.set_root:
                print(f"[sibling] recorded in {builds.set_roots(args.set_root)}")
            if args.verb == "root":
                found = builds.roots(args.root)
                print("\n".join(map(str, found)) or builds.find([], [])[1][0],
                      file=sys.stdout if found else sys.stderr)
                return 0 if found else 2
        except builds.ConfigError as error:
            print(f"[sibling] {error}", file=sys.stderr)
            return 2
        if args.verb is None:
            return 0
    if args.verb == "check" and args.min_bytes is None:
        from gruntz.sibling.mask import MIN_COMPARE
        args.min_bytes = MIN_COMPARE
    from gruntz.sibling.verbs import run
    return run(args.verb, args)
