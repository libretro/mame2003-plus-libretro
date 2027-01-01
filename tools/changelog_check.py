#!/usr/bin/env python3
import argparse
import collections
import concurrent.futures
import os
import re
import shlex
import subprocess
import sys

NEW_SECTIONS = ('New games', 'New Clones', 'New Hacks')
FIXED_SECTION = 'Games fixed and now working'
MISC_SECTION = 'Misc Changes'
NOT_A_DRIVER = 0x4000
SOUND_SECTIONS = ('Games now with sound', 'Games now with improved sound',
                  'Games now with sound sample support', 'Games supporting new and improved samples')
MATURE = ' * Mature *'


def c_string(text):
    out = []
    for piece in re.findall(r'"((?:[^"\\]|\\.)*)"', text):
        out.append(piece.encode('latin-1', 'replace').decode('unicode_escape') if '\\' in piece else piece)
    return ''.join(out)


def split_fields(text):
    fields, depth, quote, current, i = [], 0, False, '', 0
    while i < len(text):
        c = text[i]
        if quote:
            current += c
            if c == '\\':
                current += text[i + 1]
                i += 1
            elif c == '"':
                quote = False
        elif c == '"':
            quote = True
            current += c
        elif c in '({':
            depth += 1
            current += c
        elif c in ')}':
            depth -= 1
            current += c
        elif c == ',' and depth == 0:
            fields.append(current.strip())
            current = ''
        else:
            current += c
        i += 1
    fields.append(current.strip())
    return fields


def preprocess(cc, root, path):
    flags = ['-E', '-P', '-w', '-D__LIBRETRO__', '-DPI=3.1415927', '-DM_PI=3.1415927']
    for include in ('.', 'src', 'src/includes', 'src/cpu/m68000', 'src/mame2003', 'src/libretro-common/include', 'src/lib/mame-chd', 'src/lib/zlib'):
        flags.append('-I' + os.path.join(root, include))
    result = subprocess.run(cc + flags + [path], cwd=root, capture_output=True, text=True, errors='replace')
    if result.returncode:
        raise SystemExit('%s failed on %s:\n%s' % (' '.join(cc), path, result.stderr[-2000:]))
    return result.stdout


def game_drivers(text):
    for match in re.finditer(r'const\s+struct\s+GameDriver\s+driver_(\w+)\s*=\s*\{', text):
        start = i = match.end()
        depth, quote = 1, False
        while depth:
            c = text[i]
            if quote:
                if c == '\\':
                    i += 1
                elif c == '"':
                    quote = False
            elif c == '"':
                quote = True
            elif c == '{':
                depth += 1
            elif c == '}':
                depth -= 1
            i += 1
        yield match.group(1), split_fields(text[start:i - 1])


def flags_value(text):
    text = re.sub(r'\b0[xX]([0-9a-fA-F]+)[uUlL]*\b', lambda m: str(int(m.group(1), 16)), text)
    text = re.sub(r'\b(\d+)[uUlL]+\b', r'\1', text)
    if not re.fullmatch(r'[\d\s()|&^~+<>-]*', text):
        raise SystemExit('cannot read the flags "%s"' % text)
    return eval(text)


def load_sets(root, cc):
    names = re.findall(r'&driver_(\w+)\b', preprocess(cc, root, os.path.join('src', 'driver.c')).split('drivers[]', 1)[-1])
    names = [n for n in dict.fromkeys(names) if n != '0']
    files = []
    for folder, _, items in os.walk(os.path.join(root, 'src')):
        for item in items:
            if item.endswith('.c'):
                path = os.path.join(folder, item)
                with open(path, encoding='latin-1') as source:
                    if 'GAME' in source.read():
                        files.append(os.path.relpath(path, root))
    found = {}
    with concurrent.futures.ThreadPoolExecutor(os.cpu_count() or 4) as pool:
        for text in pool.map(lambda path: preprocess(cc, root, path), sorted(files)):
            for name, fields in game_drivers(text):
                found[name] = fields
    built = set(names)
    sets = {}
    for name in names:
        if name not in found:
            raise SystemExit('src/driver.c lists %s, but no driver file defines it' % name)
        fields = found[name]
        if flags_value(fields[11]) & NOT_A_DRIVER:
            continue    # a BIOS root, not a game: no changelog line
        parent = re.sub(r'^&driver_', '', fields[1])
        # a parent counts only if it is a game the core builds: a BIOS root (NOT_A_DRIVER) is no parent
        if parent not in built or parent not in found or flags_value(found[parent][11]) & NOT_A_DRIVER:
            parent = ''
        sets[name] = {
            'desc': c_string(fields[4]),
            'parent': parent,
            'company': c_string(fields[6]),
            'working': not flags_value(fields[11]) & 0x0008,
        }
    return sets


def load_table(path, sets, errors):
    held = {}
    count = 0
    for number, line in enumerate(open(path, encoding='utf-8'), 1):
        fields = line.split()
        if not fields:
            continue
        if len(fields) != 3 or fields[1] not in ('good', 'preliminary', 'broken'):
            errors.append('%s:%d: expected "<0.78 name> good|preliminary|broken <name now or ->"' % (path, number))
            continue
        old, status, now = fields
        count += 1
        if now == '-':
            continue
        if now not in sets:
            errors.append('%s:%d: the 0.78 set %s is %s, which the core does not have: put its name now in the table' % (path, number, old, now))
        elif now in held:
            errors.append('%s:%d: %s is already the 0.78 set %s' % (path, number, now, held[now][0]))
        else:
            held[now] = (old, status)
    return held, count


def section_of(name):
    return name.split(' (')[0]


def sort_key(line):
    return (line[2:].casefold(), line)


def check(changelog, sets, held):
    errors = []
    era = {}
    for name, entry in sets.items():
        if not entry['working']:
            era[name] = 'not working'
        elif name not in held:
            era[name] = 'new'
        elif held[name][1] == 'good':
            era[name] = 'worked'
        else:
            era[name] = held[name][1]
    by_desc = collections.defaultdict(list)
    for name, entry in sets.items():
        by_desc[entry['desc']].append(name)
    misc = []
    new_lines = collections.defaultdict(list)
    fixed_lines = collections.defaultdict(list)
    sections = collections.defaultdict(list)
    section = None
    lines = open(changelog, encoding='utf-8').read().split('\n')
    for number, line in enumerate(lines, 1):
        where = '%s:%d: ' % (changelog, number)
        if line.startswith('## '):
            section = section_of(line[3:])
            continue
        if not line.startswith('* ') or section is None:
            continue
        sections[section].append(line)
        if section == MISC_SECTION:
            misc.append(line)
        if section in NEW_SECTIONS:
            desc = line[2:]
            if desc.endswith(MATURE):
                desc = desc[:-len(MATURE)]
            names = by_desc.get(desc)
            if not names:
                errors.append(where + 'no set in the core is named "%s"' % desc)
                continue
            new = [n for n in names if era[n] == 'new']
            if not new:
                errors.append(where + '"%s" is %s (%s), not a new set' % (desc, ', '.join(names), ', '.join(sorted({era[n] for n in names}))))
                continue
            for name in new:
                new_lines[name].append(number)
            entry = sets[new[0]]
            if section != 'New Hacks':
                hack = re.search(r'\bhack\b', entry['desc'] + ' ' + entry['company'], re.I)
                want = 'New Hacks' if hack else ('New Clones' if entry['parent'] else 'New games')
                if want != section:
                    errors.append(where + '%s belongs in %s' % (new[0], want))
        elif section == FIXED_SECTION:
            match = re.fullmatch(r'\* (.+) - Romset `(\w+)`', line)
            if not match:
                errors.append(where + 'expected "* <name of the set> - Romset `<romset>`"')
                continue
            desc, name = match.groups()
            if name not in sets:
                errors.append(where + 'the core has no set %s' % name)
                continue
            fixed_lines[name].append(number)
            if sets[name]['desc'] != desc:
                errors.append(where + 'the driver names %s "%s"' % (name, sets[name]['desc']))
            if era[name] not in ('preliminary', 'broken'):
                errors.append(where + '%s is %s, not a 0.78 set that did not work' % (name, era[name]))
        elif section in SOUND_SECTIONS:
            if '`' in line or ' - Romset' in line:
                errors.append(where + 'the sound sections take the name of the game only')
    for section, items in sections.items():
        if section in NEW_SECTIONS + (FIXED_SECTION,):
            if items != sorted(items, key=sort_key):
                errors.append('%s: the lines of "%s" are not in alphabetical order' % (changelog, section))
            for line, count in collections.Counter(items).items():
                if count > 1:
                    errors.append('%s: "%s" is in "%s" %d times' % (changelog, line, section, count))
    for name in sorted(sets):
        if era[name] == 'new' and not new_lines[name]:
            errors.append('%s: new set %s "%s" has no line' % (changelog, name, sets[name]['desc']))
        if era[name] == 'preliminary' and not fixed_lines[name]:
            errors.append('%s: %s "%s" did not work in 0.78 and has no line in %s' % (changelog, name, sets[name]['desc'], FIXED_SECTION))
        if len(new_lines[name]) + len(fixed_lines[name]) > 1:
            errors.append('%s: %s is on more than one line (%s)' % (changelog, name, ', '.join(map(str, new_lines[name] + fixed_lines[name]))))
    renames = 0
    for name, (old, status) in sorted(held.items(), key=lambda item: item[1][0]):
        if status != 'good' or old == name:
            continue
        renames += 1
        pair = (re.compile(r'`%s`' % re.escape(old)), re.compile(r'`%s`' % re.escape(name)))
        if not any(pair[0].search(line) and pair[1].search(line) for line in misc):
            errors.append('%s: the 0.78 set %s is now %s: %s needs a line with `%s` and `%s`' % (changelog, old, name, MISC_SECTION, old, name))
    counts = collections.Counter(era.values())
    counts['renamed 0.78 sets that worked'] = renames
    counts['lines in ' + ', '.join(NEW_SECTIONS)] = sum(len(sections[s]) for s in NEW_SECTIONS)
    counts['lines in ' + FIXED_SECTION] = len(sections[FIXED_SECTION])
    return errors, counts


CODE_PATHS = ('src/', 'jni/', 'Makefile')


def git(root, *args):
    return subprocess.run(['git'] + list(args), cwd=root, capture_output=True, text=True, errors='replace')


def commits_without_lines(root, base):
    errors = []
    if git(root, 'rev-parse', '--git-dir').returncode != 0:
        return errors, 'not a git checkout: the commits since %s were not checked' % base[:8]
    if git(root, 'cat-file', '-e', base + '^{commit}').returncode != 0:
        errors.append('tools/changelog_base.txt: commit %s is not in this checkout (a shallow clone?); fetch the full history' % base[:8])
        return errors, None
    listed = git(root, 'rev-list', '--no-merges', '--reverse', base + '..HEAD')
    commits = listed.stdout.split()
    for commit in commits:
        files = git(root, 'diff-tree', '--no-commit-id', '--name-only', '-r', commit).stdout.split('\n')
        if 'CHANGELOG.md' in files:
            continue
        if any(f.startswith(CODE_PATHS) for f in files):
            subject = git(root, 'log', '-1', '--format=%s', commit).stdout.strip()
            errors.append('commit %s "%s" changes the code but not CHANGELOG.md: give it its lines, then set tools/changelog_base.txt to the last commit checked' % (commit[:8], subject))
    return errors, '%d commits since %s' % (len(commits), base[:8])


def main():
    root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
    parser = argparse.ArgumentParser(description='Check the game lists of CHANGELOG.md against the sets the core builds and the sets of MAME 0.78.')
    parser.add_argument('--cc', default=os.environ.get('CC', 'cc'), help='the C compiler used to preprocess the drivers (default: $CC or cc)')
    parser.add_argument('--changelog', default=os.path.join(root, 'CHANGELOG.md'))
    parser.add_argument('--table', default=os.path.join(root, 'tools', 'changelog_mame078.txt'))
    parser.add_argument('--base', help='check the commits after this one (default: the commit in tools/changelog_base.txt)')
    args = parser.parse_args()
    base = args.base
    if not base:
        with open(os.path.join(root, 'tools', 'changelog_base.txt')) as f:
            base = f.read().strip()
    sets = load_sets(root, shlex.split(args.cc))
    errors = []
    held, count = load_table(args.table, sets, errors)
    more, counts = check(args.changelog, sets, held)
    errors += more
    more, commits_note = commits_without_lines(root, base)
    errors += more
    print('sets in the core: %d, sets in MAME 0.78: %d' % (len(sets), count))
    for key in ('not working', 'worked', 'broken', 'preliminary', 'new', 'renamed 0.78 sets that worked'):
        print('  %-12s %d' % (key, counts[key]))
    for key in sorted(k for k in counts if k.startswith('lines in ')):
        print('%s: %d' % (key, counts[key]))
    if commits_note:
        print(commits_note)
    for error in errors:
        print(error)
    print('%d errors' % len(errors))
    return 1 if errors else 0


if __name__ == '__main__':
    sys.exit(main())
