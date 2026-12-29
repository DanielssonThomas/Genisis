"""Synthetic #183 arithmetic and evidence checks. No devices, providers or audio data."""
from pathlib import Path
import re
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

    renderer = {}
    if enabled:
        renderer.update(deterministic=True, module='NonRealtimeAudioRenderer',
                        platform='NonRealtime', initialized=True, writer=False,
                        submitted_frames=len(blocks) * 480)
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
                admissions=[], rejected=0, completed_voices=0, final_active=0, **renderer)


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


CROSSINGS_MS = (45003, 90006, 135009, 180152)


def crossing_pair():
    control, mix = capture(False), capture(True)
    stress(mix)
    # One fewer game frame after dispatch, with the same world and decision timeline.
    frames = mix['frames']
    del frames[200]
    for i, frame in enumerate(frames[200:], 200):
        frame['id'] = i
    for leg, wall_ms in enumerate(CROSSINGS_MS, 1):
        frames[4500*leg-1]['wall'] = wall_ms/1000

    # The final 162 ms hitch still needs a complete last mixer block.
    control['block_size'] = mix['block_size'] = 1024
    samples = CROSSINGS_MS[-1] * 48
    mix['blocks'] = [dict(mix['blocks'][0], index=index) for index in range(0, samples, 1024)]
    mix['submitted_frames'] = len(mix['blocks']) * mix['block_size']
    return control, mix


class SoundBudgetTest(unittest.TestCase):
    def test_speech_isolation(self):
        # Speech runs outside the UE mixer. Check both entry points even when
        # the route never starts or the user toggles voices after startup.
        source = Path(__file__).resolve().parents[2] / 'Source' / 'Genisis'
        storm = (source / 'StormView.cpp').read_text(encoding='utf-8')
        code = re.sub(r'//[^\n]*|/\*.*?\*/', '', storm, flags=re.S)
        code = re.sub(r'\s+', '', code)
        guard = re.escape('if(FParse::Param(FCommandLine::Get(),TEXT("SoundBudget")))')
        startup = code.split('voidAStormMode::BeginPlay(){', 1)[1].split('voidAStormMode::Tick(', 1)[0]
        self.assertRegex(startup, guard + r'\{?Voices=false;')
        speech = code.split('boolAStormMode::SpeechBusy(){', 1)[1]
        before_job = re.split(r'VoiceJob|Voice\.py|CreateTempFilename|CreateProc', speech, 1)[0]
        self.assertRegex(before_job, '^' + guard + r'(?:returnfalse;|\{(?:StopSpeech\(\);)?returnfalse;\})')
        self.assertIn('FParse::Param(FCommandLine::Get(),TEXT("NoSound"))', before_job)

    def test_renderer_preflight(self):
        # Structural guard only. No device is opened or queried by this test.
        source = Path(__file__).resolve().parents[2] / 'Source' / 'Genisis'
        probe = (source / 'Release' / 'SoundBudget.inl').read_text(encoding='utf-8')
        code = re.sub(r'//[^\n]*|/\*.*?\*/', '', probe, flags=re.S)
        code = re.sub(r'\s+', '', code)
        self.assertIn('GetModulePtr<IAudioDeviceModule>(TEXT("NonRealtimeAudioRenderer"))', code)
        self.assertIn('AudioDeviceHandle', code)
        for method in ('GetAudioDeviceModule', 'IsAudioMixerModule', 'GetAudioDevice',
                       'IsNonRealtime', 'GetAudioMixerPlatform', 'GetPlatformApi',
                       'IsInitialized', 'GetPlatformDeviceInfo', 'GetSampleRate',
                       'GetNumDeviceChannels', 'GetNumOutputFrames'):
            with self.subTest(method=method):
                self.assertIn(method + '()', code)
        self.assertRegex(code, r'GetMainAudioDevice(?:Handle|Raw)\(\)')
        self.assertIn('TEXT("NonRealtime")', code)
        self.assertNotRegex(code, r'(?:LoadModule\w*(?:<[^>]+>)?|RequestAudioDevice|OpenAudioStream|'
                                  r'OpenFileToWriteAudioTo|RenderAudio|SubmitBuffer)\(')
        # Even a healthy platform cannot certify the stock sink.
        self.assertIn('SoundBudgetBLOCKED:', code)
        for unknown in ('physicalstreams', 'writer', 'submittedframes'):
            self.assertIn(unknown, code.lower())
        self.assertNotIn('returnnullptr;', code)

    def test_isolated_renderer(self):
        from SoundBudget import report

        control, mix = crossing_pair()
        # Evidence from the running backend is required even if every admission
        # and every scheduled block looks valid. Unknown status must fail closed.
        for field, invalid in dict(deterministic=False, module='AudioMixerXAudio2',
                                   platform='XAudio2', initialized=False, writer=True,
                                   physical_streams=1, fallback=True, device='default',
                                   submitted_frames=0).items():
            with self.subTest(field=field), patch.dict(mix):
                for value in (invalid, None):
                    mix[field] = value
                    with self.assertRaises(ValueError, msg=f'{field}={value!r}'):
                        report(control, mix)
                del mix[field]
                with self.assertRaises(ValueError, msg=f'missing {field}'):
                    report(control, mix)

        # A stale sink can still have a complete sequence of mix requests.
        for delta in (-mix['block_size'], -1, 1, mix['block_size']):
            with self.subTest(delta=delta), patch.dict(mix, submitted_frames=mix['submitted_frames'] + delta):
                with self.assertRaises(ValueError):
                    report(control, mix)
        for field in ('render_ms', 'mixed_sources', 'peak', 'energy'):
            with self.subTest(block=field), patch.dict(mix['blocks'][42]):
                del mix['blocks'][42][field]
                with self.assertRaises(ValueError):
                    report(control, mix)
        with patch.dict(mix['blocks'][42], render_ms=0):
            with self.assertRaises(ValueError):
                report(control, mix)

    def test_first_crossings(self):
        from SoundBudget import report

        control, mix = crossing_pair()
        rows = report(control, mix)
        # Assign whole blocks by first sample. One starts at 90.005333... s.
        windows = list(zip(VIEWS, (0, *CROSSINGS_MS), CROSSINGS_MS))
        windows.append(('route', 0, CROSSINGS_MS[-1]))
        for view, start, end in windows:
            with self.subTest(view=view):
                baseline, measured = rows[view]['control'], rows[view]['mix']
                frames = 18000 if view == 'route' else 4500
                count = frames - int(start == 0)
                self.assertEqual(baseline['frames'], frames)
                self.assertEqual(baseline['seconds'], 180 if view == 'route' else 45)
                self.assertEqual(measured['frames'], count)
                elapsed = (end - start)/1000
                self.assertAlmostEqual(measured['seconds'], elapsed)
                self.assertAlmostEqual(measured['fps'], count/elapsed)
                self.assertAlmostEqual(measured['speed'], baseline['seconds']/elapsed)
                blocks = len(range(0, end*48, 1024)) - len(range(0, start*48, 1024))
                self.assertAlmostEqual(measured['render_ms'], blocks*.5/count)
                self.assertAlmostEqual(measured['audio_cpu_ms_per_s'], (blocks*.5 + count*.25)/elapsed)
                hitch = view in ('overview', 'route')
                self.assertEqual(measured['hitches'], int(hitch))
                self.assertEqual(measured['max_ms'], max(20 if start == 0 else 10, end % 1000 + 10))

    def test_incomplete_crossings(self):
        from SoundBudget import report

        control, mix = crossing_pair()
        frames, blocks = mix['frames'], mix['blocks']

        def reject(record, **changes):
            with self.subTest(fields=tuple(changes)), patch.dict(record, changes):
                with self.assertRaises(ValueError):
                    report(control, mix)

        reject(frames[4498], wall=45.001)
        reject(frames[4499], view='follow')
        reject(frames[4500], view='close')
        reject(mix, frames=[frame for frame in frames if frame.get('view') != 'town'])
        reject(mix, frames=frames[:-1])
        extra = dict(frames[-1], id=len(frames), wall=180.153)
        reject(mix, frames=[*frames, extra])
        reject(mix, blocks=blocks[:-1])
        reject(mix, blocks=[*blocks, dict(blocks[-1], index=len(blocks)*1024)])
        reject(mix, blocks=blocks[:2500] + blocks[2501:])
        reject(frames[-1], wall=180.003)
        reject(blocks[5], mixed_sources=13)
        # A category snapshot can reserve less than the protocol ceiling.
        with patch.dict(mix, admissions=[item for item in mix['admissions']
                                         if item['category'] in ('fire', 'external')]):
            reject(blocks[5], mixed_sources=2)
        reject(control['frames'][0], world=164)
        reject(control['frames'][0], wall=.001)
        reject(control['frames'][0], requests=1)
        reject(control['frames'][0], decisions=1)
        for view, start, end in zip(VIEWS, (0, *CROSSINGS_MS), CROSSINGS_MS):
            with self.subTest(view=view):
                silent = [dict(block, peak=0, energy=0, mixed_sources=0)
                          if start*48 <= block['index'] < end*48 else block
                          for block in blocks]
                reject(mix, blocks=silent)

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
        # At 400 ms the control has already reached 410 ms, while the
        # perturbed mix brackets frame 42 with 382 ms and 402 ms.
        reject(control['frames'][42], wall=.4)
        previous = mix['frames'][41]['wall']
        reject(mix['frames'][42], wall=previous)
        reject(mix['frames'][42], wall=previous-.001)
        with patch.dict(mix['frames'][42], wall=.4):
            self.assertEqual(report(control, mix)['route']['mix']['frames'], 18000)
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
