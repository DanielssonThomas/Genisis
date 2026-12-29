"""Synthetic calibration only. These dimensions have no gameplay meaning."""
import unittest
from Dwelling import Box, contact, opening, sweep, report_path, crossings, capture_gaps


def panel(x, left, right, bottom=0, top=210):
    a, b = (x, left, bottom), (x, right, bottom)
    c, d = (x, right, top), (x, left, top)
    return [(a, b, c), (c, d, a)]


class Calibration(unittest.TestCase):
    def setUp(self):
        self.body = Box((-20, -22, 0), (20, 22, 170))
        self.start = self.body.shift((-130, 0, 0))
        self.door = panel(-100, -130, -40) + panel(-100, 40, 130) + panel(-100, -40, 40, 190)
        self.trace = dict(seed=731, frame=18, seconds=3, pose="walk", actor=3,
                          room="0.main", location=[-130, 0, 0])

    def test_reject_stalled_walk_and_missing_axe(self):
        # House217C. A changed render root alone cannot establish offline movement.
        seen = dict(sleep_query=True, motion_inside=True, paused_reload=True, matched_poses=True,
                    offline_approach_cm=-216, offline_departure_cm=0)
        room = dict(observed=seen, equipment={"pole": {"load": 1}})
        self.assertEqual(capture_gaps(room), ["offline_departure_cm", "axe"])
        seen["offline_departure_cm"] = -100
        self.assertEqual(capture_gaps(room), ["axe"])
        room["equipment"]["axe"] = {"bounds": vars(self.body)}
        self.assertEqual(capture_gaps(room), [])

    def test_bay_approach_retains_actual_board(self):
        board = [((-94, -37.4, 8), (40, 37.4, 8), (40, -37.4, 8)),
                 ((-94, -37.4, 8), (-94, 37.4, 8), (40, 37.4, 8))]
        self.assertEqual(opening(self.door + board), (0, 8))
        self.assertEqual(opening(self.door + board, -96), (80, 190))

    def test_clear_path_and_bad_wall(self):
        self.assertEqual(opening(self.door), (80, 190))
        self.assertEqual(report_path(self.trace, self.start, self.body, {"shell": self.door}), [])
        hits = report_path(self.trace, self.start, self.body, {"wall": panel(-63, -50, 50)})
        self.assertEqual(len(hits), 1)
        for key, value in self.trace.items():
            self.assertEqual(hits[0][key], value)
        self.assertEqual(hits[0]["obstacle"], "wall")
        self.assertEqual(hits[0]["witness"][0], -63)

    def test_furniture_overlap_and_contact(self):
        self.assertTrue(contact(self.body, Box((19, 0, 12), (67, 25, 30))))
        self.assertFalse(contact(self.body, Box((20, 0, 12), (67, 25, 30))))
        self.assertFalse(contact(self.body, Box((-5, -5, 171), (5, 5, 200))))

    def test_obstructed_door(self):
        rack = panel(-150, -95, 95, 16, 24)
        self.assertEqual(opening(self.door + rack), (0, 16))
        self.assertTrue(report_path(self.trace, self.body.shift((-244, 0, 0)),
                                    self.body, {"rack": rack}))

    def test_actors_passing(self):
        self.assertTrue(sweep(self.start, self.body, self.body, self.start))
        self.assertFalse(sweep(self.start, self.body, self.body.shift((0, 45, 0)),
                               self.start.shift((0, 45, 0))))
        # Same swept footprint, with a constant separation.
        self.assertFalse(sweep(self.start, self.body, self.start.shift((55, 0, 0)),
                               self.body.shift((55, 0, 0))))

    def test_rendered_face_crossings(self):
        wall = panel(-100, -130, 130)
        edge = [((-101, 2, 70), (-99, 2, 70), (-99, 8, 95))]
        self.assertEqual(len(crossings(self.trace, edge, {"wall": wall})), 1)
        actor = [((-99, 2, 70), (-95, 2, 70), (-95, 8, 95))]
        self.assertEqual(crossings(self.trace, actor, {"wall": wall}), [])
        hits = crossings(self.trace, edge, {"actor.4": wall})
        self.assertEqual(hits[0]["obstacle"], "actor.4")
        self.assertEqual(hits[0]["witness"], (-100, 5, 82.5))
        self.assertEqual(hits[0]["actor"], 3)

    def test_triangle_bounds_alone_are_insufficient(self):
        corner = [((0, 0, 30), (100, 0, 30), (0, 100, 30))]
        outside = self.body.shift((80, 80, 0))
        self.assertEqual(report_path(self.trace, outside, outside, {"bed": corner}), [])
        self.assertTrue(report_path(self.trace, self.body, self.body, {"bed": corner}))


if __name__ == "__main__":
    unittest.main()
