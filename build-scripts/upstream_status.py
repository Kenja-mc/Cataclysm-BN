#!/usr/bin/env python3
"""Rewrite one tracker issue with the upstream commits that main lacks.

Git ancestry decides what is unmerged, so merging upstream clears the list. The issue names only
the commits that need the owner's decision: balance changes, item data the fork folded, and number
ranges of options. Upstream is only fetched, never written to. A closed tracker stops the updates.
"""
import argparse
import html
import json
import re
import subprocess

UPSTREAM = "cataclysmbn/Cataclysm-BN"
TRACKER = "<!-- overhaul-upstream-status -->"
BALANCE = re.compile(r"\b(?:re)?balanc(?:e|ed|es|ing)\b|\bnerf(?:s|ed)?\b|\bbuff(?:s|ed)?\b", re.I)
OPTION_RANGE = r"^\s*-?[0-9][0-9.]*(\s*,\s*-?[0-9][0-9.]*)+\s*[,;)]*\s*$"
FOLDED_PATHS = (
    "data/json/items/armor/jewelry.json",
    "data/json/item_variants.json",
    "data/json/obsoletion",
    "data/json/items/battery.json",
    "data/json/items/containers.json",
    "data/json/items/book/misc.json",
    "data/json/items/fluff.json",
)
MAX_ROWS = 60
MERGE_DUE_COMMITS = 100


def run(*command, stdin=None):
    return subprocess.run(command, input=stdin, text=True, check=True, stdout=subprocess.PIPE).stdout


def commits(revisions, *selection):
    output = run("git", "log", "--no-merges", "--format=%H%x09%s", revisions, *selection)
    return [line.split("\t", 1) for line in output.splitlines()]


def safe(subject):
    printable = "".join(ch for ch in subject if ch.isprintable())[:200]
    unlinked = re.sub(r"\(#([0-9]+)\)", r"(PR \1)", printable).replace("@", "").replace("#", "")
    return html.escape(unlinked).replace("`", "&#96;")


def section(title, rows):
    if not rows:
        return ""
    lines = [f"- [`{sha[:10]}`](https://github.com/{UPSTREAM}/commit/{sha}) <code>{safe(subject)}</code>"
             for sha, subject in rows[:MAX_ROWS]]
    if len(rows) > MAX_ROWS:
        lines.append(f"- and {len(rows) - MAX_ROWS} more")
    return f"\n### {title} ({len(rows)})\n\n" + "\n".join(lines) + "\n"


def report(base, head):
    revisions = f"{base}..{head}"
    unmerged = commits(revisions)
    due = "A merge is due." if len(unmerged) >= MERGE_DUE_COMMITS else "Merge weekly."
    balance = [row for row in unmerged if BALANCE.search(row[1])]
    folded = commits(revisions, "--", *FOLDED_PATHS)
    ranges = commits(revisions, "-G", OPTION_RANGE, "--", "src/options.cpp")
    return (
        f"{TRACKER}\n\n"
        f"**{len(unmerged)} upstream commits are not in `main`.** {due}\n\n"
        "CI rewrites this list every day. Everything not named here merges without a decision.\n"
        + section("Balance changes: accept or reject", balance)
        + section("Folded item data: fold new items and add migrations", folded)
        + section("Option ranges: check the limits", ranges)
    )


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--base", default="origin/main")
    parser.add_argument("--head", default="upstream/main")
    parser.add_argument("--repo", help="repository that holds the tracker issue")
    parser.add_argument("--issue", type=int, help="tracker issue to rewrite; omit to print the report")
    args = parser.parse_args()
    if args.issue is None:
        print(report(args.base, args.head))
        return
    if not args.repo or args.repo.lower() == UPSTREAM.lower():
        parser.error("--issue needs a --repo that is not the upstream")
    tracker = json.loads(run("gh", "issue", "view", str(args.issue), "--repo", args.repo,
                             "--json", "state"))
    if tracker["state"] != "OPEN":
        print(f"Tracker #{args.issue} is closed; nothing updated")
        return
    run("gh", "issue", "edit", str(args.issue), "--repo", args.repo, "--body-file", "-",
        stdin=report(args.base, args.head))
    print(f"Updated tracker #{args.issue}")


if __name__ == "__main__":
    main()
