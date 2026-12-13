#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""What each frame label of a clip really shows, against what the reader takes from the label's name.

A label plays until a frame whose script stops; what counts is which parts with texts are there, and not transparent,
on that frame. "@start" is where the clip rests before any label was played.

usage: label_check.py XML_FOLDER SCRIPT_FOLDER [MOVIE]
       label_check.py XML_FOLDER SCRIPT_FOLDER --start     clips that start without their texts (for hidden_clips.py)
       label_check.py XML_FOLDER SCRIPT_FOLDER --parts     parts that are missing until the clip around them gets a label
       label_check.py XML_FOLDER SCRIPT_FOLDER --own       clips the movie opens itself
XML: ffdec -swf2xml MOVIE.swf MOVIE.xml; scripts: ffdec -export script SCRIPT_FOLDER/MOVIE MOVIE.swf
"""
import pathlib
import re
import sys
import xml.etree.ElementTree as ET

PARTIAL = {'buildoffmatchpref', 'buildoffmarked', 'buildoffadd', 'buildoffactive', 'buildoffinfo', 'buildoffconfirm', 'buildoffcustomizehighlight', 'buildoff_mini'}


def hidden(label):  # is_hidden_label in src/reader.cpp
    l = label.lower()
    return l not in PARTIAL and (l in ('off', 'snapoff', 'hide', 'hidden', 'titleoff') or l.startswith('buildoff'))


def tags(node): return [x for k in node if k.tag in ('tags', 'subTags') for x in k]


def stops_of(folder):
    """sprite id -> frames whose script stops"""
    out = {}
    for file in folder.rglob('*.as'):
        source = file.read_text(encoding='utf-8', errors='replace')
        symbol = re.search(r'symbol="symbol(\d+)"', source)
        bodies = dict(re.findall(r'function (\w+)\(\)[^\n]*\n\s*\{(.*?)\n      \}', source, re.S))
        frames = set()
        for calls in re.findall(r'addFrameScript\(([^;]*)\);', source):
            for number, name in re.findall(r'(\d+),\s*this\.(\w+)', calls):
                if re.search(r'\bstop\(\)', bodies.get(name, '')): frames.add(int(number) + 1)
        out[symbol[1] if symbol else 'root'] = frames
    return out


def own_labels(folder):
    """Clips the movie's scripts open themselves, which the mod cannot see: names, and sprites that do it to themselves.
    ReBuildOn does not count: it only brings back what the program had opened."""
    names, selves = set(), set()
    for file in folder.rglob('*.as'):
        if 'scaleform' in file.parts: continue
        source = file.read_text(encoding='utf-8', errors='replace')
        for name, label in re.findall(r'(\w+)\.gotoAnd(?:Play|Stop)\("(\w+)"\)', source):
            if name != 'this' and not hidden(label) and label != 'ReBuildOn': names.add(re.sub(r'\d+', '#', name))
        for name, label in re.findall(r'\["(\w+?)" \+[^\]]*\]\.gotoAnd(?:Play|Stop)\("(\w+)"\)', source):
            if not hidden(label): names.add(re.sub(r'\d+', '#', name) + '#')
        symbol = re.search(r'symbol="symbol(\d+)"', source)
        if any(not hidden(l) for l in re.findall(r'(?<![.\w])(?:this\.)?gotoAnd(?:Play|Stop)\("(\w+)"\)', source)): selves.add(symbol[1] if symbol else 'root')
    return names, selves


def states(file, scripts):
    """path with "#" for numbers -> {label: {part: shown}}, with '@own' where the movie opens the clip itself"""
    root = tags(ET.parse(file).getroot())
    stops = stops_of(scripts / file.stem)
    names, selves = own_labels(scripts / file.stem)
    sprites = {t.get('spriteId'): tags(t) for t in root if t.get('type') == 'DefineSpriteTag'}
    texts = {t.get('characterID') or t.get('characterId') for t in root if t.get('type') == 'DefineEditTextTag'}
    holds = {}

    def has_text(char):
        if char in texts: return True
        if char not in holds:
            holds[char] = False
            holds[char] = any(has_text(t.get('characterId')) for t in sprites.get(char, []) if t.get('characterId') not in (None, '0') and 'hadow' not in (t.get('name') or ''))
        return holds[char]

    def rest(ts, sprite):
        depth, frames, labels, label = {}, [], {'@start': 1}, None
        for t in ts:
            kind = t.get('type', '')
            if kind.startswith('PlaceObject'):
                d = t.get('depth'); old = depth.get(d, {})
                new = dict(old) if t.get('placeFlagMove') == 'true' else {}
                new['char'] = t.get('characterId') if t.get('characterId') not in (None, '0') else old.get('char')
                new['name'] = t.get('name') or old.get('name')
                color = t.find('colorTransform')
                if color is not None: new['alpha'] = int(color.get('alphaMultTerm') or 256) if color.get('hasMultTerms') == 'true' else 256
                if t.get('placeFlagHasVisible') == 'true': new['visible'] = t.get('visible') != '0'
                depth[d] = new
            elif kind.startswith('RemoveObject'): depth.pop(t.get('depth'), None)
            elif kind == 'FrameLabelTag': labels[t.get('name')] = len(frames) + 1
            elif kind == 'ShowFrameTag':
                frames.append({e['name']: e.get('alpha', 256) > 8 and e.get('visible', True) for e in depth.values()
                               if e.get('name') and 'hadow' not in e['name'] and has_text(e['char'])})
        halt = sorted(stops.get(sprite, ()))
        return {name: frames[min(next((s for s in halt if s >= at), len(frames)), len(frames)) - 1] for name, at in labels.items() if frames}

    found = {}

    def walk(ts, sprite, path):
        key = re.sub(r'\d+', '#', path) or '_root'
        if key in found: return
        found[key] = rest(ts, sprite)
        if sprite in selves or key.rsplit('.', 1)[-1] in names: found[key]['@own'] = {}
        for t in ts:
            name, char = t.get('name'), t.get('characterId')
            if name and char in sprites and 'hadow' not in name and has_text(char): walk(sprites[char], char, f'{path}.{name}' if path else name)
    walk(root, 'root', '')
    return found


def main():
    folder, scripts = pathlib.Path(sys.argv[1]), pathlib.Path(sys.argv[2])
    option = sys.argv[3] if len(sys.argv) > 3 else ''
    for file in sorted(folder.glob('ui_*.xml')):
        if option and not option.startswith('--') and file.stem != option: continue
        for path, labels in sorted(states(file, scripts).items()):
            ever = any(any(parts.values()) for parts in labels.values())
            own = labels.pop('@own', None) is not None
            if option == '--own':
                if own: print(f'{file.stem}:{path}')
                continue
            if option == '--parts':
                start = labels.get('@start', {})
                kinds = {}
                for part, shown in start.items(): kinds.setdefault(re.sub(r'\d+', '#', part), []).append(shown or not any(p.get(part) for p in labels.values()))
                if not own and any(start.values()):
                    for part, shown in kinds.items():
                        if not any(shown): print(f'{file.stem}:{path}.{part}' if path != '_root' else f'{file.stem}:{part}')
                continue
            if option == '--start':
                if not own and ever and not any(labels.get('@start', {'': True}).values()): print(f'{file.stem}:{path}')
                continue
            for label, parts in labels.items():
                shown = sorted(n for n, s in parts.items() if s)
                if label == '@start': continue
                if hidden(label) and shown: print(f'{file.stem}: {path} "{label}" counts as hidden, shows {", ".join(shown)[:90]}')
                elif not hidden(label) and not shown and ever: print(f'{file.stem}: {path} "{label}" counts as shown, shows no text')


if __name__ == '__main__': main()
