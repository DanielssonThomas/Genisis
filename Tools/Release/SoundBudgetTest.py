"""Synthetic #183 arithmetic and evidence checks. No devices, providers or audio data."""
import unittest
from unittest.mock import patch


VIEWS = ('close', 'follow', 'town', 'overview')
# Protocol stress limits, in components, rendered voices, virtual loops,
# dispatches/frame, dispatches/rolling second and occlusion queries/frame.
LIMITS = {
    'feet': (4, 4, 0, 2, 12, 0),
    'work': (3, 3, 0, 1, 6, 0),
    'fire': (2, 1, 1, 1, 2, 0),
    'wildlife': (2, 2, 0, 1, 4, 0),
    'region': (3, 2, 1, 1, 3, 0),
    'external': (1, 1, 0, 1, 1, 0),
}


def capture(enabled):
    # 100 Hz, 480 samples/block. Boundary rows precede the measured intervals.
    frames = [dict(id=0, wall=0, world=165)]
    blocks = []
    for i in range(1, 18001):
        frame = dict(id=i, wall=i/100, world=165+i/100, view=VIEWS[(i-1)//4500],
                     game_ms=4, simulation_ms=1, rss_mib=512, available_mib=6000,
                     board_free_mib=2048, decisions=i//100, eligible_mask=0,
                     requests=0, arrivals=0, completed=0, decoded=0, validated=0,
                     failed=0, queue_age_s=0, replay_tokens=0)
        if enabled:
            frame.update(audio_ms=.25, audio_mib=8, cache_mib=2)
            blocks.append(dict(index=(i-1)*480, mixed_sources=1, peak=.25,
                               energy=1, render_ms=.5))
        frames.append(frame)

    return dict(revision='a'*40, build='Development-1', host='fixture', pair=1,
                route='sound-views', camera='fixed-path-1', roster='initial-30',
                seed=731, adults=30, settings='1920x1080-medium-100-vsync0',
                policy='offline', offline_lock=True, rate=1, warmup_s=60,
                backend='nonrealtime' if enabled else 'NoSound',
                physical_streams=0, fallback=False, dropped=0,
                device='internal' if enabled else None, sample_rate=48000,
                channels=2, block_size=480, frames=frames, blocks=blocks,
                storage_bytes=dict(loose=128, staged=96, compressed=64,
                                   diagnostic=32, external=None),
                admissions=[], rejected=0, completed_voices=0, final_active=0)


def stress(mix):
    # Simultaneous category peaks, then additional attempts in the same second.
    # External is an abstract reservation only. No speech runs.
    for category, (active, rendered, virtual, starts, rolling, queries) in LIMITS.items():
        remaining = rolling
        for frame in range(95, 95 + (rolling + starts - 1)//starts):
            count = min(starts, remaining)
            mix['admissions'].append(dict(frame=frame, category=category, active=active,
                                          rendered=rendered, virtual=virtual,
                                          starts=count, queries=queries))
            remaining -= count
    mix.update(rejected=4, completed_voices=12)


class SoundBudgetTest(unittest.TestCase):
    def test_matched_budget(self):
        from SoundBudget import report

        control, mix = capture(False), capture(True)
        stress(mix)
        # Within each 100 frames use 94 x 10, 4 x 12 and 2 x 20 ms.
        # Shorten the first 28 frames to keep each leg exactly 45 s.
        for index in range(1, 18001, 100):
            wall_ms = (index-1)*10
            for offset, duration in enumerate([9]*28 + [10]*66 + [12]*4 + [20]*2):
                wall_ms += duration
                mix['frames'][index+offset]['wall'] = wall_ms/1000

        rows = report(control, mix)
        self.assertEqual(set(rows), {'route', *VIEWS})
        for view, row in rows.items():
            with self.subTest(view=view):
                self.assertEqual(row['frames'], 18000 if view == 'route' else 4500)
                self.assertEqual(row['result'], 'PROFILE')
                self.assertIsNone(row['control']['render_ms'])
                self.assertEqual(row['control']['p99_ms'], 10)
                self.assertEqual(row['delta']['p99_ms'], 10)
                self.assertEqual(row['delta']['requests'], 0)
                self.assertIsNone(row['relative_pct']['requests'])
                self.assertEqual(row['relative_pct']['p95_ms'], 20)
                for key, value in dict(p95_ms=12, p99_ms=20, max_ms=20, hitches=0,
                                       fps=100, speed=1, game_ms=4, simulation_p95_ms=1,
                                       audio_ms=.25, render_ms=.5, render_ms_per_block=.5,
                                       audio_cpu_ms_per_s=75, rss_mib=512, available_mib=6000,
                                       board_free_mib=2048, audio_mib=8, cache_mib=2,
                                       decisions=180 if view == 'route' else 45,
                                       requests=0, arrivals=0, completed=0, decoded=0,
                                       validated=0, failed=0, eligible_mask=0, queue_age_s=0,
                                       replay_tokens=0).items():
                    self.assertAlmostEqual(row['mix'][key], value, msg=key)
        route = rows['route']
        self.assertEqual(route['storage_bytes'], mix['storage_bytes'])
        self.assertEqual((route['rejected'], route['completed_voices']), (4, 12))
        for category, expected in {**LIMITS, 'ue': (14, 12, 2, 6, 27, 0),
                                   'combined': (15, 13, 2, 7, 28, 0)}.items():
            self.assertEqual(tuple(route['peaks'][category]), expected, category)

        # A later reservation cannot inflate the earlier simultaneous UE peak.
        external = next(item for item in mix['admissions'] if item['category'] == 'external')
        with patch.dict(external, frame=400):
            separate = report(control, mix)['route']
            self.assertEqual(tuple(separate['peaks']['combined']), (14, 12, 2, 6, 27, 0))

        # A pre-existing failure must remain attributed to the control arm.
        with patch.dict(control['frames'][1], available_mib=4000):
            baseline = report(control, mix)
            self.assertEqual(baseline['close']['control']['available_mib'], 4000)
            self.assertEqual(baseline['close']['control']['breaches'], ['available_mib'])
            self.assertEqual(baseline['close']['mix']['breaches'], [])
            self.assertEqual(baseline['town']['control']['breaches'], [])

        def reject(record, **changes):
            with self.subTest(fields=tuple(changes)), patch.dict(record, changes):
                with self.assertRaises(ValueError):
                    report(control, mix)

        for key in ('revision', 'build', 'host', 'route', 'camera', 'roster', 'settings'):
            reject(mix, **{key: 'different'})
        missing = mix['frames'][42].pop('audio_ms')
        with self.assertRaises(ValueError):
            report(control, mix)
        mix['frames'][42]['audio_ms'] = missing
        for change in (dict(pair=2), dict(seed=732), dict(adults=31), dict(policy='strict'),
                       dict(rate=5), dict(warmup_s=59), dict(offline_lock=False),
                       dict(backend='NoSound'), dict(physical_streams=1), dict(fallback=True),
                       dict(dropped=1), dict(rejected=0), dict(completed_voices=0),
                       dict(final_active=1), dict(blocks=[]), dict(frames=mix['frames'][:-1])):
            reject(mix, **change)
        reject(control, backend='nonrealtime')
        reject(control['frames'][42], requests=1)
        reject(mix['frames'][42], id=41)
        reject(mix['frames'][42], wall=.4)
        reject(mix['frames'][42], audio_ms=float('nan'))
        reject(mix['frames'][42], view='unknown')
        reject(mix['blocks'][42], index=0)
        for key in ('peak', 'energy', 'mixed_sources'):
            blocks = [dict(block, **{key: 0}) for block in mix['blocks'][:4500]]
            reject(mix, blocks=blocks + mix['blocks'][4500:])
        reject(mix, blocks=mix['blocks'][:-1])
        reject(mix, admissions=[])
        for category in LIMITS:
            peak = next(item for item in mix['admissions'] if item['category'] == category)
            for key in ('active', 'rendered', 'virtual', 'starts', 'queries'):
                reject(peak, **{key: peak[key]+1})
            # Same rolling second as frame 95 but across a fixed bin boundary.
            extra = dict(peak, frame=150, starts=1)
            reject(mix, admissions=[*mix['admissions'], extra])
