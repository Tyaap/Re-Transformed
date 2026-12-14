# Names a render probe file's samples (SlRenderProbe.h, SART_RENDER_PROBE) from the game's .map file and prints
# where the render thread's time goes in the benchmark window:
#   python tests/render_probe.py <probe file> [<map file>] [--top N]
# The Direct3D calls (counts, redundant calls and time a frame) first, then the samples: by the function the
# thread was in (outside the game: the module), the game function each sample outside the game was called from,
# and inclusive (a function counted once a sample when it is anywhere on the stack). Then the GPU's time by pass
# (G lines): in the order the frame draws them, with the target, the depth buffer and the game code that set it.
import bisect
import collections
import os
import re
import sys


def demangle(name):
    # "?Name@Class@Space@@..." -> "Space::Class::Name"; good enough to read
    if name.startswith('_'):
        return name[1:].split('@')[0]
    if not name.startswith('?'):
        return name
    body = name[1:].split('@@')[0]
    parts = [p for p in body.split('@') if p]
    if not parts:
        return name
    special = {'?0': '{ctor}', '?1': '{dtor}'}
    first = parts[0]
    for key, value in special.items():
        if first.startswith(key):
            first = value + first[len(key):]
    return '::'.join(list(reversed(parts[1:])) + [first])


def read_map(path):
    preferred = 0x400000
    symbols = []
    pattern = re.compile(r'^\s*[0-9a-fA-F]{4}:[0-9a-fA-F]{8}\s+(\S+)\s+([0-9a-fA-F]{8})\s+f?\s')
    with open(path, errors='replace') as f:
        for line in f:
            if 'Preferred load address is' in line:
                preferred = int(line.split()[-1], 16)
            m = pattern.match(line)
            if m:
                symbols.append((int(m.group(2), 16), m.group(1)))
    symbols.sort()
    return preferred, [a for a, _ in symbols], [demangle(n) for _, n in symbols]


FORMATS = {20: 'R8G8B8', 21: 'A8R8G8B8', 22: 'X8R8G8B8', 23: 'R5G6B5', 25: 'A1R5G5B5', 26: 'A4R4G4B4', 28: 'A8',
           31: 'A2B10G10R10', 32: 'A8B8G8R8', 34: 'G16R16', 35: 'A2R10G10B10', 36: 'A16B16G16R16', 50: 'L8', 51: 'A8L8',
           70: 'D16L', 71: 'D32', 73: 'D15S1', 75: 'D24S8', 77: 'D24X8', 79: 'D24X4S4', 80: 'D16', 82: 'D32F', 83: 'D24FS8',
           111: 'R16F', 112: 'G16R16F', 113: 'A16B16G16R16F', 114: 'R32F', 115: 'G32R32F', 116: 'A32B32G32R32F'}


def fmt(value):
    if value == 0:
        return '-'
    if value in FORMATS:
        return FORMATS[value]
    if value > 0xFFFF:
        return ''.join(chr((value >> s) & 0xFF) for s in (0, 8, 16, 24))
    return str(value)


def main():
    argv = sys.argv[1:]
    top = 30
    if '--top' in argv:
        i = argv.index('--top')
        top = int(argv[i + 1])
        del argv[i:i + 2]
    args = argv
    probe = args[0]
    here = os.path.dirname(os.path.abspath(__file__))
    map_path = args[1] if len(args) > 1 else os.path.join(here, '..', 'build', 'PcDx9', 'Release', 'ASN_App_PcDx9_Final.map')
    preferred, addresses, names = read_map(map_path)

    exe = 0
    modules = {}
    samples = []
    callers_of_states = []
    gpu = []
    discards = []
    with open(probe) as f:
        for line in f:
            if line.startswith('# exe'):
                exe = int(line.split()[2], 16)
            elif line.startswith('M '):
                _, base, name = line.split(None, 2)
                modules[int(base, 16)] = name.strip()
            elif line.startswith('S '):
                parts = line.split()
                samples.append((int(parts[1], 16), int(parts[2], 16), [int(p, 16) for p in parts[3:]]))
            elif line.startswith('G '):
                p = line.split()
                gpu.append(dict(kind=int(p[1]), ordinal=int(p[2]), w=int(p[3]), h=int(p[4]), target=int(p[5], 16),
                                depth=int(p[6], 16), callers=[int(c, 16) for c in p[7:10] if int(c, 16) != 0],
                                ms=float(p[10]), draws=float(p[11]), prims=float(p[12]), clears=float(p[13]),
                                seen=float(p[14]), index=float(p[15])))
            elif line.startswith('C '):
                parts = line.split()
                callers_of_states.append((float(parts[2]), int(parts[1], 16)))
            elif line.startswith('D '):
                p = line.split()
                discards.append((int(p[1]), float(p[2])))
            if line.startswith('#') or line.startswith('A ') or line.startswith('R ') or line.startswith('L '):
                print(line.rstrip())

    def name_of(address):
        rebased = address - exe + preferred
        i = bisect.bisect_right(addresses, rebased) - 1
        return names[i] if i >= 0 else '?%08x' % address

    in_exe = lambda a: exe <= a < exe + 0x2000000
    if discards:
        print('\n== discard locks by buffer size (locks a frame, KB a frame)')
        for size, count in sorted(discards, key=lambda d: -d[0] * d[1])[:top]:
            print('%9d bytes  %7.1f  %9.1f' % (size, count, size * count / 1024.0))
    if callers_of_states:
        print('\n== SetRenderState callers (calls a frame)')
        named = collections.Counter()
        for calls, address in callers_of_states:
            named[name_of(address) if in_exe(address) else '%08x' % address] += calls
        for key, calls in named.most_common(top):
            print('%9.1f  %s' % (calls, key))

    flat = collections.Counter()
    outside = collections.Counter()
    inclusive = collections.Counter()
    for module, eip, callers in samples:
        if module == exe:
            where = name_of(eip)
        else:
            where = '[' + modules.get(module, '%08x' % module) + ']'
        flat[where] += 1
        if module != exe and callers:
            outside[where + ' <- ' + name_of(callers[0])] += 1
        seen = {where}
        for c in callers:
            seen.add(name_of(c))
        for s in seen:
            inclusive[s] += 1
    n = max(1, len(samples))
    for title, counter in (('where the thread was', flat), ('outside the game, called from', outside), ('inclusive', inclusive)):
        print('\n== %s (%% of %d samples)' % (title, len(samples)))
        for key, count in counter.most_common(top):
            print('%6.2f  %s' % (100.0 * count / n, key))

    if gpu:
        kinds = ['start', 'target', 'stretch', 'readback', 'resume']
        print('\n== GPU by pass (ms a frame; in frame order; seen: share of the frames with it)')
        print('%7s %6s %6s %6s %5s  %-9s %-11s %-10s %s' % ('ms', 'draws', 'kprims', 'seen', 'index', 'kind', 'size',
                                                            'target', 'depth  <- set by'))
        for g in sorted(gpu, key=lambda g: g['index']):
            if g['ms'] < 0.005 and g['draws'] < 1:
                continue
            by = ' < '.join(name_of(c) for c in g['callers'][:2])
            print('%7.3f %6.1f %6.1f %6.2f %5.1f  %-9s %-11s %-10s %-6s <- %s' % (
                g['ms'], g['draws'], g['prims'] / 1000.0, g['seen'], g['index'], kinds[g['kind']] + ('#%d' % g['ordinal'] if g['ordinal'] else ''),
                '%dx%d' % (g['w'], g['h']), fmt(g['target']), fmt(g['depth']), by))
        print('%7.3f total of the passes listed' % sum(g['ms'] for g in gpu))


if __name__ == '__main__':
    main()
