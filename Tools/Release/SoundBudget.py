"""Compare one offline NoSound / diagnostic pair. PROFILE carries no rollout approval."""
from bisect import bisect_right
from collections import defaultdict, deque
from math import fsum, isfinite
from re import fullmatch


VIEWS = ('close', 'follow', 'town', 'overview')
SECONDS = 45
NS = 1_000_000_000
COUNTERS = ('requests', 'arrivals', 'completed', 'decoded', 'validated', 'failed', 'replay_tokens')
LIMITS = {
    # Components, rendered, virtual, starts/frame, starts/second, queries/frame.
    'feet': (4, 4, 0, 2, 12, 0),
    'work': (3, 3, 0, 1, 6, 0),
    'fire': (2, 1, 1, 1, 2, 0),
    'wildlife': (2, 2, 0, 1, 4, 0),
    'region': (3, 2, 1, 1, 3, 0),
    'external': (1, 1, 0, 1, 1, 0),
    'ue': (14, 12, 2, 6, 27, 0),
    'combined': (15, 13, 2, 7, 28, 0),
}


def number(row, key, integer=False):
    value = row[key]
    if type(value) is int or (not integer and type(value) is float and isfinite(value)):
        if value >= 0:
            return value
    raise ValueError(f'Invalid {key}')


def validate(capture, enabled):
    if not fullmatch('[a-fA-F0-9]{40}', capture['revision']):
        raise ValueError('Missing revision')
    for key in ('build', 'host', 'camera', 'roster', 'settings'):
        if not isinstance(capture[key], str) or not capture[key].strip():
            raise ValueError(f'Missing {key}')
    expected = dict(route='sound-views', seed=731, adults=30, policy='offline',
                    offline_lock=True, rate=1, warmup_s=60, physical_streams=0,
                    fallback=False, dropped=0, final_active=0,
                    backend='nonrealtime' if enabled else 'NoSound',
                    device='internal' if enabled else None)
    if enabled:
        expected.update(deterministic=True, module='NonRealtimeAudioRenderer',
                        platform='NonRealtime', initialized=True, writer=False)
    for key, value in expected.items():
        if type(capture[key]) is not type(value) or capture[key] != value:
            raise ValueError(f'Unexpected {key}')
    for key in ('sample_rate', 'channels', 'block_size', 'pair'):
        if not number(capture, key, integer=True):
            raise ValueError(f'Missing {key}')
    for key in ('loose', 'staged', 'compressed', 'diagnostic', 'external'):
        if key != 'external' or capture['storage_bytes'][key] is not None:
            number(capture['storage_bytes'], key, integer=True)
    for key in ('frames', 'blocks', 'admissions'):
        if not isinstance(capture[key], list):
            raise ValueError(f'Invalid {key}')
    if enabled:
        submitted = number(capture, 'submitted_frames', integer=True)
        if submitted != len(capture['blocks']) * capture['block_size']:
            raise ValueError('Sink submissions disagree with rendered frames')
    for key in ('rejected', 'completed_voices'):
        if bool(number(capture, key, integer=True)) != enabled:
            raise ValueError(f'Unexpected {key}')
    if bool(capture['blocks']) != enabled or bool(capture['admissions']) != enabled:
        raise ValueError('Missing mix or unexpected control activity')


def budget(capture):
    # Each category row describes simultaneous occupancy on that frame only.
    by_frame = defaultdict(dict)
    for item in capture['admissions']:
        frame = number(item, 'frame', integer=True)
        category = item['category']
        if not 0 < frame < len(capture['frames']) or category not in LIMITS or category in ('ue', 'combined'):
            raise ValueError('Invalid admission frame or category')
        if category in by_frame[frame]:
            raise ValueError('Duplicate category snapshot')
        counts = tuple(number(item, key, integer=True)
                       for key in ('active', 'rendered', 'virtual', 'starts', 'queries'))
        if counts[1] + counts[2] > counts[0]:
            raise ValueError('Voices exceed reserved components')
        by_frame[frame][category] = counts

    peaks = {name: (0,) * 6 for name in LIMITS}
    windows = {name: deque() for name in LIMITS}
    for frame, rows in sorted(by_frame.items()):
        wall = round(capture['frames'][frame]['wall'] * NS)
        rows['combined'] = tuple(map(sum, zip(*rows.values())))
        external = rows.get('external', (0,) * 5)
        rows['ue'] = tuple(a - b for a, b in zip(rows['combined'], external))
        for name, (active, rendered, virtual, starts, queries) in rows.items():
            window = windows[name]
            while window and window[0] <= wall - NS:
                window.popleft()
            if starts > LIMITS[name][3]:
                raise ValueError(f'Excess {name} starts')
            window.extend([wall] * starts)
            sample = (active, rendered, virtual, starts, len(window), queries)
            if any(value > cap for value, cap in zip(sample, LIMITS[name])):
                raise ValueError(f'Exceeded {name} budget at frame {frame}')
            peaks[name] = tuple(map(max, peaks[name], sample))
    for name in ('ue', 'external'):
        active, rendered, _, starts, _, _ = peaks[name]
        if not (active and rendered and starts):
            raise ValueError(f'Missing {name} reservation or dispatch')
    return peaks


def intervals(capture, enabled):
    frames = capture['frames']
    base = frames[0]
    if number(base, 'id', True) or number(base, 'wall') or number(base, 'world') != 165:
        raise ValueError('Invalid route boundary')
    # Boundary counters are optional, but the offline route starts at zero.
    for key in (*COUNTERS, 'decisions', 'eligible_mask', 'queue_age_s'):
        if key in base and number(base, key, key != 'queue_age_s'):
            raise ValueError(f'Unexpected boundary {key}')
    leg = 0
    previous = base
    metrics = ['game_ms', 'simulation_ms', 'rss_mib', 'available_mib', 'board_free_mib']
    if enabled:
        metrics.extend(('audio_ms', 'audio_mib', 'cache_mib'))
    for i, frame in enumerate(frames[1:], 1):
        wall = number(frame, 'wall')
        if number(frame, 'id', True) != i or round(wall * NS) <= round(previous['wall'] * NS):
            raise ValueError(f'Invalid frame sequence at {i}')
        if (number(frame, 'world') < previous['world'] or
                number(frame, 'decisions', True) < previous.get('decisions', 0)):
            raise ValueError(f'Decreasing counters at {i}')
        if any(number(frame, key, True) for key in COUNTERS) or number(frame, 'queue_age_s'):
            raise ValueError(f'Provider work at {i}')
        if number(frame, 'eligible_mask', True) >= 1 << capture['adults']:
            raise ValueError(f'Eligibility exceeds roster at {i}')
        if not enabled and any(frame.get(key) is not None for key in ('audio_ms', 'audio_mib', 'cache_mib')):
            raise ValueError(f'Unexpected NoSound counters at {i}')
        for key in metrics:
            number(frame, key)
        if leg >= len(VIEWS) or frame['view'] != VIEWS[leg]:
            raise ValueError(f'Unexpected view or duration at {i}')
        # Switch views after the first crossing. Charge the entire hitch to this view.
        if wall >= (leg + 1) * SECONDS:
            yield frame['view'], base, frames[base['id'] + 1:i + 1]
            leg += 1
            base = frame
        previous = frame
    if leg != len(VIEWS):
        raise ValueError('Incomplete route')
    yield 'route', frames[0], frames[1:]


def render_cost(capture, crossings, reserved):
    rate, size = capture['sample_rate'], capture['block_size']
    # Compare first samples to observed crossings in integer sample-nanoseconds.
    ends = [round(wall * NS) * rate for wall in crossings]
    costs = {view: [] for view in VIEWS}
    audible = set()
    for i, block in enumerate(capture['blocks']):
        index = number(block, 'index', True)
        leg = bisect_right(ends, index * NS)
        if index != i * size or leg >= len(VIEWS):
            raise ValueError(f'Unexpected render index at block {i}')
        view = VIEWS[leg]
        render_ms = number(block, 'render_ms')
        if not render_ms:
            raise ValueError(f'Missing render CPU time at block {i}')
        costs[view].append(render_ms)
        sources = number(block, 'mixed_sources', True)
        if sources > reserved:
            raise ValueError(f'Mix exceeds UE reservation at block {i}')
        peak = number(block, 'peak')
        energy = number(block, 'energy')
        if sources and peak and energy:
            audible.add(view)
    if len(capture['blocks']) * size * NS < ends[-1] or audible != set(VIEWS):
        raise ValueError('Incomplete or silent render coverage')
    costs['route'] = [cost for view in VIEWS for cost in costs[view]]
    return costs


def summarize(base, frames, costs):
    n = len(frames)
    elapsed = frames[-1]['wall'] - base['wall']
    # Round timestamps to ns before differencing to avoid false threshold breaches.
    previous = round(base['wall'] * NS)
    durations = []
    eligible = 0
    for frame in frames:
        end = round(frame['wall'] * NS)
        durations.append((end - previous) / 1e6)
        previous = end
        eligible |= frame['eligible_mask']
    durations.sort()
    simulation = sorted(frame['simulation_ms'] for frame in frames)
    result = dict(frames=n, seconds=elapsed, fps=n / elapsed, speed=(frames[-1]['world'] - base['world']) / elapsed,
                  p95_ms=durations[(95*n-1)//100], p99_ms=durations[(99*n-1)//100],
                  max_ms=durations[-1], hitches=sum(t > 100 for t in durations),
                  game_ms=fsum(f['game_ms'] for f in frames) / n,
                  simulation_p95_ms=simulation[(95*n-1)//100],
                  rss_mib=max(f['rss_mib'] for f in frames),
                  available_mib=min(f['available_mib'] for f in frames),
                  board_free_mib=min(f['board_free_mib'] for f in frames),
                  decisions=frames[-1]['decisions'] - base.get('decisions', 0),
                  eligible_mask=eligible, queue_age_s=frames[-1]['queue_age_s'],
                  **{key: frames[-1][key] for key in COUNTERS})
    if costs:
        command = fsum(f['audio_ms'] for f in frames)
        render = fsum(costs)
        result.update(audio_ms=command/n, render_ms=render/n, render_ms_per_block=render/len(costs),
                      audio_cpu_ms_per_s=(command + render)/elapsed,
                      audio_mib=max(f['audio_mib'] for f in frames),
                      cache_mib=max(f['cache_mib'] for f in frames))
    else:
        result.update(audio_ms=None, render_ms=None, render_ms_per_block=None,
                      audio_cpu_ms_per_s=None, audio_mib=None, cache_mib=None)
    maximum = dict(p95_ms=16.7, p99_ms=33.3, simulation_p95_ms=2, hitches=0)
    minimum = dict(fps=60, speed=.99, board_free_mib=1536, available_mib=4096)
    result['breaches'] = [k for k, limit in maximum.items() if result[k] > limit]
    result['breaches'].extend(k for k, limit in minimum.items() if result[k] < limit)
    return result


def report(control, mix):
    """Return descriptive B-A comparisons. Missing or inconsistent evidence raises ValueError."""
    try:
        validate(control, False)
        validate(mix, True)
        for key in ('revision', 'build', 'host', 'camera', 'roster', 'settings', 'pair',
                    'sample_rate', 'channels', 'block_size'):
            if not control[key] or control[key] != mix[key]:
                raise ValueError(f'Unmatched {key}')
        control_windows = list(intervals(control, False))
        mix_windows = list(intervals(mix, True))
        crossings = [frames[-1]['wall'] for view, _, frames in mix_windows if view != 'route']
        peaks = budget(mix)
        costs = render_cost(mix, crossings, peaks['ue'][1])
        rows = {}
        for enabled, windows in ((False, control_windows), (True, mix_windows)):
            for view, base, frames in windows:
                row = rows.setdefault(view, dict(result='PROFILE'))
                row['mix' if enabled else 'control'] = summarize(base, frames, costs.get(view) if enabled else None)
        for row in rows.values():
            if row['control']['frames'] == row['mix']['frames']:
                row['frames'] = row['control']['frames']
            delta, relative = {}, {}
            for key, value in row['control'].items():
                if key in ('breaches', 'eligible_mask'):
                    continue
                delta[key] = row['mix'][key] - value if value is not None else None
                relative[key] = 100 * delta[key] / value if value else None
            row.update(delta=delta, relative_pct=relative)
        rows['route'].update(peaks=peaks, storage_bytes=mix['storage_bytes'].copy(),
                             rejected=mix['rejected'], completed_voices=mix['completed_voices'])
        return rows
    except (KeyError, IndexError, TypeError, OverflowError) as error:
        raise ValueError(f'Malformed sound evidence: {error}') from error
