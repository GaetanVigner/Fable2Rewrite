"""Launch-means rank test: each launch's mean of its steady periods (the dip period left out, as tools/frame_lows.py
does), then Mann-Whitney between launches, the first variant against each other one.
  python launch_means.py <runs file> <log folder> [<Any360 checkout>]"""
import sys, re, statistics, pathlib
sys.path.insert(0, str(pathlib.Path(sys.argv[3] if len(sys.argv) > 3 else 'F:/Any360/any360') / 'tools'))
import frame_lows as fl
runs, logs = sys.argv[1], pathlib.Path(sys.argv[2])
by = {}
for line in open(runs):
    m = re.match(r'=== (.*) \((.*)\)$', line.strip())
    if m:
        periods, _ = fl.launch(logs / m.group(2), 1500)
        if periods:
            dip = min(periods, key=lambda q: q['p1'])
            by.setdefault(m.group(1), []).append([q for q in periods if q is not dip])
keys = ('fps', 'p10', 'p1', 'cpu', 'gpu')
def means(v, k):
    out = []
    for ps in by[v]:
        vals = [q[k] for q in ps if q.get(k) is not None]
        if vals: out.append(statistics.mean(vals))
    return out
names = list(by)
for v in names:
    print(v, len(by[v]), 'launches:', ', '.join(f"{k} {statistics.mean(means(v,k)):.1f}" for k in keys if means(v,k)))
for v in names[1:]:
    print(f'{names[0]} against {v}: launch means ' + ', '.join(f'{k} z {fl.z_score(means(names[0],k), means(v,k)):+.2f}' for k in keys))
