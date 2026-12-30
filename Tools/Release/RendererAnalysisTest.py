"""Exact synthetic callback summaries for #183. No devices or recordings."""
import unittest
from unittest.mock import patch


def buffer(energy, peak):
    return dict(num_samples=4, channels=2, sample_rate=8000, finite=True,
                energy=energy, peak=peak)


def witness():
    # Two stereo frames per callback. The first generation is silent pre-roll.
    # A and B have one nonzero scalar each, in the same channel and frame.
    # In the shared generation (.25 + .125)^2 includes their cross term.
    voices = [
        dict(component=11, source_id=4, slot=0, start=41, release=42,
             event=dict(kind='feet', entity=3, generation=1, ordinal=2, side='left')),
        dict(component=12, source_id=5, slot=1, start=42, release=44,
             event=dict(kind='work', entity=8, generation=2, ordinal=1, side='right')),
    ]
    blocks = []
    for index, slots in enumerate(((), (0,), (0, 1), (1,), (1,), ())):
        generation = 40 + index
        wall = 1000000 + index * 250
        join = dict(device=7, generation=generation, clock_s=3 + index/4000)
        sources = []
        children = []
        for slot in slots:
            voice = voices[slot]
            peak = (.25, .125)[slot]
            sources.append(dict(**join, component=voice['component'], event=voice['event'].copy(),
                                source_id=voice['source_id'], **buffer(4*peak**2, 2*peak)))
            children.append(dict(**join, slot=slot, **buffer(peak**2, peak)))
        peak = sum(child['peak'] for child in children)
        blocks.append(dict(pre=dict(**join, frames=2, wall_us=wall),
                           post=dict(**join, frames=2, wall_us=wall+100),
                           main=dict(**join, sequence=index, received_frames=2*(index+1),
                                     wall_us=wall+50, **buffer(peak**2, peak)),
                           sources=sources, children=children, residual_peak=0))
    # Measured boundaries relative to the second callback, in microseconds.
    # Sample starts 0, 250, 500, 750. Equality advances to the next view.
    return dict(device=7, sample_rate=8000, channels=2, block_size=2,
                preroll_world=165, measured_world=225, measured_us=1000250,
                crossings_us=[250, 501, 750, 875], voices=voices, generations=blocks,
                submitted_frames='UNKNOWN', external_reserved=1, external_active=0,
                physical_streams=0)


class RendererAnalysisTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        from RendererAnalysis import analyze
        cls.analyze = staticmethod(analyze)

    def setUp(self):
        self.record = witness()
        self.blocks = self.record['generations']
        self.shared = self.blocks[2]

    def reject(self, row, **changes):
        for key, value in changes.items():
            with self.subTest(field=key, value=value), patch.dict(row, {key: value}):
                with self.assertRaises(ValueError):
                    self.analyze(self.record)

    def test_equal_and_opposite_children_cancel(self):
        # The second source has opposite polarity during overlap.
        self.shared['sources'][1].update(buffer(1/4, .5))
        self.shared['children'][1].update(buffer(1/16, .25))
        self.shared['main'].update(buffer(0, 0))

        result = self.analyze(self.record)
        self.assertEqual(result['main_energy'], 3/32)
        self.assertEqual(result['main_peak'], .25)
        self.assertEqual(result['child_energy'], {11: 1/8, 12: 3/32})

    def test_internal_counts_and_attribution(self):
        result = self.analyze(self.record)
        self.assertEqual(result['received_frames'], 8)
        self.assertEqual(result['received_floats'], 16)
        self.assertEqual(result['main_energy'], 15/64)
        self.assertEqual(result['main_peak'], .375)
        self.assertEqual(result['source_energy'], {11: .5, 12: 3/16})
        self.assertEqual(result['child_energy'], {11: 1/8, 12: 3/64})
        self.assertEqual(result['frames_by_view'],
                         dict(close=2, follow=4, town=0, overview=2))
        self.assertEqual(result['submitted_frames'], 'UNKNOWN')
        self.assertEqual(result['external_reserved'], 1)
        self.assertEqual(result['external_active'], 0)
        self.assertNotIn('delivered_frames', result)

    def test_independent_epochs_and_coverage(self):
        self.reject(self.record, measured_world=165, preroll_world=225,
                    measured_us=1000000, crossings_us=[250, 501, 750, 1001])
        self.reject(self.shared['pre'], frames=1, wall_us=self.shared['post']['wall_us']+1)
        self.reject(self.shared['post'], frames=3, generation=41)
        self.reject(self.shared['main'], wall_us=self.shared['post']['wall_us']+1,
                    sequence=1, received_frames=8)
        # Keep joins locally consistent while breaking sample-clock continuity.
        for start in (3.0, 3.25):
            record = witness()
            for offset, block in enumerate(record['generations'][2:]):
                for row in (block['pre'], block['post'], block['main'], *block['sources'], *block['children']):
                    row['clock_s'] = start + offset/4000
            with self.assertRaises(ValueError):
                self.analyze(record)

    def test_callback_geometry_and_energy(self):
        for name, row in [('main', self.shared['main']), ('source', self.shared['sources'][0]),
                          ('child', self.shared['children'][0])]:
            with self.subTest(callback=name):
                self.reject(row, num_samples=6, channels=1, sample_rate=16000, finite=False,
                            device=8, generation=43, clock_s=3, energy=float('nan'),
                            peak=float('inf'))
                self.reject(row, num_samples=3, energy=-1, peak=-1)
                with patch.dict(row, energy=0, peak=0), self.assertRaises(ValueError):
                    self.analyze(self.record)
                with patch.dict(row):
                    del row['num_samples']
                    with self.assertRaises(ValueError):
                        self.analyze(self.record)
        self.reject(self.shared, residual_peak=.25)
        self.reject(self.blocks[0]['main'], energy=1, peak=1)

    def test_missing_and_repeated_callbacks(self):
        for key in ('generations', 'sources', 'children'):
            index = 2 if key == 'generations' else 0
            for duplicate in (False, True):
                record = witness()
                blocks = record['generations']
                rows = blocks if key == 'generations' else blocks[2][key]
                if duplicate:
                    rows.insert(index, rows[index].copy())
                else:
                    rows.pop(index)
                with self.subTest(rows=key, duplicate=duplicate), self.assertRaises(ValueError):
                    self.analyze(record)
        for key in ('main', 'pre', 'post'):
            with self.subTest(missing=key), patch.dict(self.shared):
                del self.shared[key]
                with self.assertRaises(ValueError):
                    self.analyze(self.record)

    def test_identity_and_lifetime(self):
        source = self.shared['sources'][0]
        self.reject(source, source_id=5, component=12)
        self.reject(source['event'], entity=8, generation=2, side='right', ordinal=3)
        self.reject(self.shared['children'][0], slot=1)
        self.reject(self.record['voices'][0], release=None, start=42)
        self.reject(self.record['voices'][0], release=43)
        for kind in ('external', 'unknown'):
            record = witness()
            record['voices'][0]['event']['kind'] = kind
            for block in record['generations']:
                for row in block['sources']:
                    if row['component'] == 11:
                        row['event']['kind'] = kind
            with self.subTest(kind=kind), self.assertRaises(ValueError):
                self.analyze(record)

    def test_no_submission_or_speech_inference(self):
        self.reject(self.record, submitted_frames=8, physical_streams=1, external_active=1)
        self.reject(self.record, submitted_frames=0, delivered_frames=8, external_reserved=0)
        del self.record['submitted_frames']
        with self.assertRaises(ValueError):
            self.analyze(self.record)

    def test_isolated_observers(self):
        # Wiring only. The authorized launcher must independently check startup
        # isolation and inspect a fresh run for live callbacks and releases.
        from pathlib import Path
        source = Path(__file__).resolve().parents[2] / 'Source' / 'Genisis'
        probe = (source / 'Release' / 'RendererProbe.inl').read_text(encoding='utf-8')
        for token in ('SoundRendererCheck', 'DeterministicAudio', 'ProjectUserDir',
                      'OnAudioDeviceCreated', 'OnAudioDeviceDestroyed', 'SoundMixerGuard',
                      'RegisterSubmixBufferListener', 'UnregisterSubmixBufferListener',
                      'AddPreRenderDelegate', 'RemovePreRenderDelegate', 'AddPostRenderDelegate',
                      'RemovePostRenderDelegate', 'OnNewSubmixBuffer', 'OnNewBuffer',
                      'OnSourceReleased', 'FAudioCommandFence', 'submitted_frames=UNKNOWN'):
            self.assertIn(token, probe)
        self.assertLess(probe.index('SetSourceBufferListener('), probe.index('->Play('))
        for forbidden in ('OpenFileToWriteAudioTo(', 'RequestAudioDevice(', 'OpenAudioStream(',
                          'RenderAudio(', 'SaveArrayToFile(', 'CreateProc('):
            self.assertNotIn(forbidden, probe)


if __name__ == '__main__':
    unittest.main()
