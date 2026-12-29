"""Check internal callback summaries for #183, independently of stock acceptance.

The configured module names the requested implementation. The device manager's
Realtime flag describes the incoming container before the platform override.
The actual NonRealtime platform needs separate verification. Received frames
here measure main-submix callbacks before mute, platform pop or writer access.
They establish neither submission nor physical delivery.
"""
from bisect import bisect_right
from math import fsum, isclose, sqrt

from SoundBudget import LIMITS, VIEWS, number


def _require(condition, message):
    if not condition:
        raise ValueError(message)


def _fields(row, names):
    _require(type(row) is dict and row.keys() == set(names.split()), 'Invalid callback record')


def _integer(row, key):
    return number(row, key, integer=True)


def _array(row, key):
    values = row[key]
    _require(type(values) is list, f'Invalid {key}')
    return values


def _event(row):
    event = row['event']
    _fields(event, 'kind entity generation ordinal side')
    kind = event['kind']
    _require(kind in LIMITS and kind not in ('external', 'ue', 'combined'), 'Invalid source kind')
    _require(event['side'] in ('left', 'right'), 'Invalid side')
    return (kind, _integer(event, 'entity'), _integer(event, 'generation'),
            _integer(event, 'ordinal'), event['side'])


def _lifetimes(voices, first, last):
    components = {}
    events = set()
    for voice in voices:
        _fields(voice, 'component source_id slot start release event')
        component = _integer(voice, 'component')
        _integer(voice, 'source_id')
        _integer(voice, 'slot')
        event = _event(voice)
        start = _integer(voice, 'start')
        release = _integer(voice, 'release')
        _require(component not in components and event not in events, 'Repeated admission')
        _require(first < start <= release < last, 'Missing idle or release boundary')
        components[component] = voice
        events.add(event)
    _require(components, 'Missing admissions')
    return components


def _measurements(record, blocks, size, rate):
    _require(_integer(record, 'preroll_world') == 165 and
             _integer(record, 'measured_world') == 225, 'Invalid world epochs')
    start = _integer(record, 'measured_us')
    ends = _array(record, 'crossings_us')
    _require(len(ends) == len(VIEWS) and all(type(t) is int for t in ends)
             and all(a < b for a, b in zip([0] + ends, ends)), 'Invalid view crossings')
    # Keep whole covering blocks. Equality puts a block in the following view.
    boundaries = [t * rate for t in ends]
    duration = size * 1_000_000
    views = {}
    for index, block in enumerate(blocks):
        wall = _integer(block['pre'], 'wall_us')
        if wall < start:
            continue
        if not views:
            _require(wall == start and index > 0, 'Missing measurement boundary')
        elapsed = len(views) * duration
        if elapsed >= boundaries[-1]:
            _require((wall - start) * rate >= boundaries[-1], 'Incomplete wall coverage')
            break
        _require((wall - start) * rate < boundaries[-1], 'Incomplete sample coverage')
        views[index] = VIEWS[bisect_right(boundaries, elapsed)]
    else:
        raise ValueError('Missing drain boundary')
    return views


def _join(row, device, generation, clock):
    _require(_integer(row, 'device') == device and _integer(row, 'generation') == generation
             and number(row, 'clock_s') == clock, 'Callback outside generation')


def _buffer(row, channels, rate, size):
    count = _integer(row, 'num_samples')
    _require(_integer(row, 'channels') == channels and _integer(row, 'sample_rate') == rate
             and count == channels * size and row['finite'] is True, 'Invalid callback layout')
    energy = number(row, 'energy')
    peak = number(row, 'peak')
    _require((peak > 0) == (energy > 0), 'Peak and energy disagree')
    _require(peak * peak <= energy <= count * peak * peak, 'Inconsistent buffer energy')
    return energy, peak


def _attribution(block, active, join, layout):
    sources = {}
    children = {}
    slots = {voice['slot']: component for component, voice in active.items()}
    ids = {voice['source_id'] for voice in active.values()}
    _require(len(slots) == len(ids) == len(active), 'Overlapping slot or source lifetime')
    for row in _array(block, 'sources'):
        _fields(row, 'device generation clock_s num_samples channels sample_rate finite '
                     'energy peak component source_id event')
        _join(row, *join)
        component = _integer(row, 'component')
        _require(component in active and component not in sources, 'Unexpected source')
        voice = active[component]
        _require(_integer(row, 'source_id') == voice['source_id'] and _event(row) == _event(voice),
                 'Source identity mismatch')
        sources[component] = _buffer(row, *layout)
        _require(sources[component][0] > 0, 'Silent required source')
    for row in _array(block, 'children'):
        _fields(row, 'device generation clock_s num_samples channels sample_rate finite '
                     'energy peak slot')
        _join(row, *join)
        component = slots[_integer(row, 'slot')]
        _require(component not in children, 'Repeated child')
        children[component] = _buffer(row, *layout)
        _require(children[component][0] > 0, 'Silent required child')
    _require(sources.keys() == children.keys() == active.keys(), 'Missing callback')
    return sources, children


def _mix(main, children):
    if not children:
        _require(main == (0, 0), 'Non-silent idle buffer')
        return
    if len(children) == 1:
        _require(main == next(iter(children.values())), 'Singleton mismatch')
    # Overlapping signals have cross terms. Check triangle bounds while the
    # independently computed samplewise residual witnesses the actual sum.
    for values, observed in (([sqrt(e) for e, p in children.values()], sqrt(main[0])),
                             ([p for e, p in children.values()], main[1])):
        total = fsum(values)
        _require(0 < observed <= total and observed >= 2 * max(values) - total,
                 'Inconsistent mix')


def analyze(record):
    """Return measured internal counts only for a complete synthetic witness."""
    try:
        return _analyze(record)
    except (KeyError, TypeError, OverflowError) as error:
        raise ValueError('Malformed renderer witness') from error


def _analyze(record):
    _fields(record, 'device sample_rate channels block_size preroll_world measured_world '
                    'measured_us crossings_us voices generations submitted_frames '
                    'external_reserved external_active physical_streams')
    _require(record['submitted_frames'] == 'UNKNOWN' and _integer(record, 'physical_streams') == 0
             and _integer(record, 'external_reserved') == LIMITS['external'][0]
             and _integer(record, 'external_active') == 0, 'Unsupported output or speech claim')
    device = _integer(record, 'device')
    channels = _integer(record, 'channels')
    rate = _integer(record, 'sample_rate')
    size = _integer(record, 'block_size')
    _require(channels and rate and size, 'Invalid device geometry')
    blocks = _array(record, 'generations')
    _require(len(blocks) >= 3, 'Missing startup, measurement or drain')
    views = _measurements(record, blocks, size, rate)
    first = _integer(blocks[0]['pre'], 'generation')
    origin = number(blocks[0]['pre'], 'clock_s')
    voices = _lifetimes(_array(record, 'voices'), first, first + len(blocks) - 1)
    frames = dict.fromkeys(VIEWS, 0)
    sources = {component: [] for component in voices}
    children = {component: [] for component in voices}
    controls = set()
    energies = []
    peak = 0
    previous = 0
    for index, block in enumerate(blocks):
        _fields(block, 'pre post main sources children residual_peak')
        pre, main, post = block['pre'], block['main'], block['post']
        generation = first + index
        clock = number(pre, 'clock_s')
        _require(isclose(clock - origin, index * size / rate, rel_tol=0, abs_tol=0.5 / rate),
                 'Discontinuous sample clock')
        join = device, generation, clock
        for marker in (pre, post):
            _fields(marker, 'device generation clock_s wall_us frames')
            _join(marker, *join)
            _require(_integer(marker, 'frames') == size, 'Unexpected render size')
        _fields(main, 'device generation clock_s wall_us sequence received_frames '
                      'num_samples channels sample_rate finite energy peak')
        _join(main, *join)
        _require(previous <= _integer(pre, 'wall_us') <= _integer(main, 'wall_us')
                 <= _integer(post, 'wall_us'), 'Overlapping callbacks')
        previous = post['wall_us']
        _require(_integer(main, 'sequence') == index and
                 _integer(main, 'received_frames') == (index + 1) * size, 'Main count mismatch')
        layout = channels, rate, size
        energy, maximum = _buffer(main, *layout)
        active = {key: voice for key, voice in voices.items()
                  if voice['start'] <= generation <= voice['release']}
        generated, routed = _attribution(block, active, join, layout)
        _require(number(block, 'residual_peak') == 0, 'Unexplained residual')
        _mix((energy, maximum), routed)
        if index in views:
            if len(active) == 1:
                controls.update(active)
            frames[views[index]] += main['num_samples'] // channels
            energies.append(energy)
            peak = max(peak, maximum)
            for component in active:
                sources[component].append(generated[component][0])
                children[component].append(routed[component][0])

    # A crossing can skip a view entirely. Preserve its zero for review.
    _require(controls == voices.keys(), 'Missing measured singleton control')
    received = sum(frames.values())
    return dict(received_frames=received, received_floats=received * channels,
                main_energy=fsum(energies), main_peak=peak, frames_by_view=frames,
                source_energy={key: fsum(values) for key, values in sources.items()},
                child_energy={key: fsum(values) for key, values in children.items()},
                submitted_frames=record['submitted_frames'],
                external_reserved=record['external_reserved'], external_active=record['external_active'])
