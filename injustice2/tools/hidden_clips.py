#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Writes src/hidden_clips.inc: clips that begin on their "Off" frame, so what is in them cannot be seen until the
game plays another label. Clips that neither open nor hold a text are left out.

usage: hidden_clips.py SCREEN_MAP > src/hidden_clips.inc      (the output of screen_map.py)
"""
import re
import sys

movies, name = {}, ''
for line in open(sys.argv[1], encoding='utf-8'):
    if line.startswith('## '):
        name = line.split()[1]
        root = re.search(r'root labels: Off@1\b', line)
        movies[name] = ([('_root', 'B')] if root else [], [])
    elif match := re.match(r'  (\w) (\S+)(?: x\d+)?(?: : ([^,\s]+))?', line):
        kind, path, first = match.groups()
        if 'hadow' in path: continue
        if kind == 'T': movies[name][1].append(path)
        elif first == 'Off': movies[name][0].append((path, kind))
print('// Made by tools/hidden_clips.py; do not edit. Names only, "#" is a number.')
for name, (clips, texts) in movies.items():
    for clip, kind in clips:
        if kind == 'B' or any(t.startswith(clip + '.') for t in texts): print(f'"{name}:{clip}",')
