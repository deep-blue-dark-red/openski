# canopy.py LAT LON HALF_KM [OUT.tif SURVEY...] : what stands on the ground, measured by lidar, for `--import ... --surface OUT.tif`.
#   uv run --with rasterio --with "laspy[lazrs]" --with pyproj python -I tools/canopy.py 43.595 -110.85 4.2
#   uv run --with rasterio --with "laspy[lazrs]" --with pyproj python -I tools/canopy.py 43.595 -110.85 4.2 surface.tif WY_NConverse_5_2020 WY_NConverse_3_2020
# USGS publishes the ground as rasters, which the import reads by itself, but the trees only as points. The first form lists the surveys in the public bucket
# usgs-lidar-public and how much of the square each one covers. The second takes their points, thinned to about one a metre, and keeps the highest in every 2 m
# cell; a survey only fills in what those before it did not see. Points that a survey has marked as buildings go into OUT.roofs.tif, from which the import measures the houses. Downloads are kept in ~/Library/Caches/ski-terrain-importer/points, so it can be stopped and started again.
import concurrent.futures as cf, http.client, io, json, math, os, sys, threading, time, urllib.request
from urllib.parse import urlsplit
UA = {'User-Agent': 'ski-terrain-importer/1.0'}; BUCKET = 'https://s3-us-west-2.amazonaws.com/usgs-lidar-public/'; CACHE = os.path.expanduser('~/Library/Caches/ski-terrain-importer/points'); CELL = 2.0; R = 6378137.0; THREADS = 32; mine_ = threading.local()

def get(url, tries=8):
    u = urlsplit(url) # every thread keeps its connection: far from the bucket, setting one up takes longer than fetching a piece
    for k in range(tries):
        try:
            c = getattr(mine_, 'to', {}).get(u.netloc) or http.client.HTTPSConnection(u.netloc, timeout=40); c.request('GET', u.path, headers=UA); r = c.getresponse(); d = r.read()
            if r.status != 200: raise OSError('%s: HTTP %d' % (url, r.status))
            mine_.to = {u.netloc: c}; return d
        except Exception:
            mine_.to = {}
            if k + 1 == tries: raise
            time.sleep(min(20, 1.5 ** k))
def cached(survey, path):
    f = os.path.join(CACHE, survey, path.replace('/', '_'))
    if os.path.exists(f): return open(f, 'rb').read()
    d = get(BUCKET + survey + '/' + path); os.makedirs(os.path.dirname(f), exist_ok=True); t = f + '.%d.part' % os.getpid()
    with open(t, 'wb') as o: o.write(d)
    os.replace(t, f); return d
def surveys(lat, lon, half): # a survey can surround a place without covering it, so look at its outline and not only at its extent
    def rings(c): return [c] if isinstance(c[0][0], (int, float)) else [r for x in c for r in rings(x)]
    dl = half / 111200; dn = dl / math.cos(math.radians(lat)); N = 30; P = [(lon + dn * (2 * i / (N - 1) - 1), lat + dl * (2 * j / (N - 1) - 1)) for j in range(N) for i in range(N)]
    for f in json.loads(get('https://usgs.entwine.io/boundaries/resources.geojson'))['features']:
        S = rings(f['geometry']['coordinates']); x = [p[0] for r in S for p in r]; y = [p[1] for r in S for p in r]
        if min(x) > lon + dn or max(x) < lon - dn or min(y) > lat + dl or max(y) < lat - dl: continue
        n = 0
        for u, v in P:
            odd = False
            for r in S:
                for a, b in zip(r, r[1:]): odd ^= (a[1] > v) != (b[1] > v) and u < (b[0] - a[0]) * (v - a[1]) / (b[1] - a[1]) + a[0]
            n += odd
        if n: print('%-50s covers %3.0f%%, %.1f billion points in all' % (f['properties']['name'], 100 * n / len(P), f['properties']['count'] / 1e9))

def main(lat, lon, half, out, names):
    import laspy, numpy as np, rasterio; from pyproj import Transformer; from rasterio.transform import from_origin
    utm = 26900 + int((lon + 180) // 6) + 1; toU = Transformer.from_crs(3857, utm, always_xy=True); toM = Transformer.from_crs(utm, 3857, always_xy=True); cx, cy = Transformer.from_crs(4326, utm, always_xy=True).transform(lon, lat)
    n = int(2 * half / CELL); x0 = round((cx - half) / CELL) * CELL; y1 = round((cy + half) / CELL) * CELL; top = np.full((n, n), -1e9, np.float32); roof = top.copy(); k = 1 / math.cos(math.radians(lat))
    c = (np.arange(0, n, 8) + 4) * CELL; gx, gy = np.meshgrid(x0 + c, y1 - c); MX, MY = toM.transform(gx.ravel(), gy.ravel())
    for survey in names:
        e = json.loads(cached(survey, 'ept.json')); B = e['bounds']; size = B[3] - B[0]; deep = max(0, math.ceil(math.log2(size / e['span'] / k / 1.15))) # the level at which points are about a metre apart
        blank = (top > -1e8).reshape(n // 8, 8, n // 8, 8).mean((1, 3)).ravel() < .5 if n % 8 == 0 else np.ones(len(MX), bool); need = [set() for _ in range(deep + 1)] # the pieces of each level that lie over something not seen yet
        for d in range(deep + 1): s = size / 2 ** d; need[d] = set(zip(((MX[blank] - B[0]) // s).astype(int).tolist(), ((MY[blank] - B[1]) // s).astype(int).tolist()))
        def hit(key): d, a, b, _ = map(int, key.split('-')); return d <= deep and (a, b) in need[d]
        nodes, todo, done = {}, ['0-0-0-0'], set(); seen = (top > -1e8) | (roof > -1e8); mine = np.full(n * n, -1e9, np.float32); house = mine.copy(); t = time.time()
        with cf.ThreadPoolExecutor(THREADS) as ex:
            while todo:
                for j in ex.map(lambda q: json.loads(cached(survey, 'ept-hierarchy/' + q + '.json')), todo): nodes.update({q: c for q, c in j.items() if hit(q)})
                done |= set(todo); todo = [q for q, c in nodes.items() if c == -1 and q not in done]
            thick = [0] * (deep + 1) # surveys differ in how many points a level holds, so take only as many levels as it needs for about one point a square metre
            for q, c in nodes.items():
                if c > 0: thick[int(q.split('-')[0])] += c
            area = max(1, len(need[deep])) * (size / 2 ** deep / k) ** 2; enough = next((d for d in range(deep + 1) if sum(thick[:d + 1]) >= area), deep)
            want = sorted((q for q, c in nodes.items() if c > 0 and int(q.split('-')[0]) <= enough), key=lambda q: int(q.split('-')[0])); print('%s: %d pieces, %.0f million points' % (survey, len(want), sum(nodes[q] for q in want) / 1e6), flush=True)
            def piece(q): # decoded here, so that only the few numbers that are needed stay in memory
                with laspy.open(io.BytesIO(cached(survey, 'ept-data/' + q + '.laz'))) as f: L = f.read()
                kind = np.asarray(L.classification); ok = ~np.isin(kind, (7, 9, 13, 14, 15, 16, 17, 18)) # neither water, wires nor noise
                X, Y = toU.transform(np.asarray(L.x)[ok], np.asarray(L.y)[ok]); i = ((X - x0) / CELL).astype(np.int64); j = ((y1 - Y) / CELL).astype(np.int64); z = np.asarray(L.z)[ok].astype(np.float32); m = (i >= 0) & (j >= 0) & (i < n) & (j < n); return j[m] * n + i[m], z[m], kind[ok][m] == 6
            for a in range(0, len(want), 240): # in batches: a result waiting to be used holds memory
                for at, z, b in ex.map(piece, want[a:a + 240]): np.maximum.at(mine, at[~b], z[~b]); np.maximum.at(house, at[b], z[b])
                print('  %d of %d, %.0f s' % (min(a + 240, len(want)), len(want), time.time() - t), flush=True)
        top = np.where(seen, top, mine.reshape(n, n)); roof = np.where(seen, roof, house.reshape(n, n)); print('  %.0f%% of the square seen, %d spots of it roofs' % (100 * ((top > -1e8) | (roof > -1e8)).mean(), (roof > -1e8).sum()), flush=True)
    for f, a in ((out, top), (os.path.splitext(out)[0] + '.roofs.tif', roof)):
        if f != out and not (a > -1e8).any(): continue
        with rasterio.open(f, 'w', driver='GTiff', width=n, height=n, count=1, dtype='float32', crs=utm, transform=from_origin(x0, y1, CELL, CELL), nodata=-9999, compress='deflate', tiled=True) as o: o.write(np.where(a > -1e8, a, -9999).astype(np.float32), 1)
        print('wrote ' + f)

a = sys.argv[1:]
if len(a) >= 5: main(float(a[0]), float(a[1]), float(a[2]) * 1000, a[3], a[4:])
elif len(a) == 3: surveys(float(a[0]), float(a[1]), float(a[2]) * 1000)
else: sys.exit('usage: canopy.py LAT LON HALF_KM lists the surveys; canopy.py LAT LON HALF_KM OUT.tif SURVEY... measures')
