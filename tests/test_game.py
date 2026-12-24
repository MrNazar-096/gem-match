"""在 source 运行 python -B -m unittest discover -s tests -v。无需 pygame。"""
import random
import sys
import unittest
from pathlib import Path
from types import SimpleNamespace as Event
from unittest.mock import MagicMock, patch

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
import board as B

# 仅替代窗口、时钟、绘图和输入设备，保留 main() 的判断和计分逻辑。
pg = MagicMock(QUIT=1, MOUSEBUTTONDOWN=2, KEYDOWN=3, K_r=4)
with patch.dict(sys.modules, pygame=pg):
    import main


def clicks(a, b):
    return [Event(type=2, pos=(c * main.CELL + 32, main.TOP + r * main.CELL + 32))
            for r, c in (a, b)]


def pairs():
    for r in range(8):
        for c in range(8):
            if c < 7:
                yield (r, c), (r, c + 1)
            if r < 7:
                yield (r, c), (r + 1, c)


def first_move(board):
    for a, b in pairs():
        if B.try_swap([row[:] for row in board], a, b):
            return clicks(a, b)
    raise AssertionError("无可走步")


def dead_board():
    return [[(r + c) % 6 for c in range(8)] for r in range(8)]


class GameTests(unittest.TestCase):
    def play(self, seed, policy):
        saved = random.getstate()
        self.addCleanup(random.setstate, saved)
        random.seed(seed)
        frames = []

        def capture(screen, board, selected, score, moves, font, message):
            self.assertFalse(B.find_matches(board))
            self.assertTrue(all(None not in row for row in board))
            frames.append(([r[:] for r in board], score, moves, message))

        def events():
            self.assertLess(len(frames), 36)
            return policy(frames)

        with patch.object(main, 'draw', capture), patch.object(pg.event, 'get', events):
            main.main()
        return frames

    def one_turn(self, a, b):
        return self.play(1, lambda f: clicks(a, b) if len(f) == 1 else [Event(type=1)])

    def test_openings(self):
        rng = random.Random(1234)
        for _ in range(200):
            x = B.new_board(rng)
            self.assertFalse(B.find_matches(x))
            self.assertTrue(B.has_move(x))

    def test_invalid(self):
        f = self.one_turn((0, 0), (0, 1))
        self.assertEqual(f[0][:3], f[1][:3])
        self.assertIn("无效", f[1][3])

    def test_combo(self):
        f = self.one_turn((2, 5), (2, 6))
        self.assertEqual(f[1][1:3], (180, 29))
        self.assertIn('2 轮', f[1][3])

    def test_full_games(self):
        def policy(frames):
            # 第 31 次正常交换应被锁定，再用 R 重置。
            if len(frames) == 32:
                return [Event(type=3, key=4)]
            if len(frames) == 33:
                return [Event(type=1)]
            return first_move(frames[-1][0])

        for seed, score in [(3, 4220), (134, 3000), (48, 2980)]:
            with self.subTest(seed=seed):
                f = self.play(seed, policy)
                self.assertEqual([a[2] for a in f[:31]], list(range(30, -1, -1)))
                if seed == 3:
                    self.assertEqual(f[19][1:3], (3000, 11))
                    self.assertNotIn('获胜', f[19][3])
                    self.assertEqual(f[20][1:3], (3180, 10))
                self.assertEqual(f[30][1:3], (score, 0))
                self.assertIn('获胜' if score >= 3000 else '未达目标', f[30][3])
                self.assertEqual(f[30], f[31])
                self.assertEqual(f[32][1:], (0, 30, ''))

    def test_edges_and_rollback(self):
        dead = dead_board()
        self.assertFalse(B.has_move(dead))
        self.assertEqual(len(list(pairs())), 112)
        for a, b in pairs():
            self.assertFalse(B.try_swap(dead, a, b))
            self.assertEqual(dead, dead_board())

    def test_cross(self):
        x = dead_board()
        cells = {(3, 3), (2, 3), (4, 3), (3, 2), (3, 4)}
        for r, c in cells:
            x[r][c] = 0
        self.assertEqual(B.find_matches(x), cells)
        self.assertEqual(B.score_for(len(B.find_matches(x)), 1), 100)

    def test_shuffle_preserves_colors(self):
        x = dead_board()
        with patch.object(B, 'new_board', side_effect=AssertionError("不应重建")):
            y = B.shuffle_board(x, random.Random(0))
        self.assertEqual(x, dead_board())
        self.assertCountEqual(sum(x, []), sum(y, []))
        self.assertTrue(B.has_move(y))
        self.assertFalse(B.find_matches(y))

    def test_shuffle_fallback(self):
        rng = random.Random(1)
        with patch.object(rng, 'shuffle', return_value=None) as stuck:
            y = B.shuffle_board(dead_board(), rng)
        self.assertEqual(stuck.call_count, 60)
        self.assertFalse(B.find_matches(y))
        self.assertTrue(B.has_move(y))

    def test_dead_after_swap(self):
        # 补入 0、1、2，令第一行恢复为死局。让真实主循环决定是否洗牌。
        x = dead_board()
        x[0][:4] = [0, 0, 3, 0]
        gravity = B.apply_gravity
        refill = Event(randrange=lambda n, seq=iter((0, 1, 2)): next(seq))

        def fill(board, rng):
            gravity(board, refill)
            self.assertEqual(board, dead_board())

        with patch.object(B, 'new_board', return_value=x), patch.object(B, 'apply_gravity', fill):
            with patch.object(B, 'shuffle_board', wraps=B.shuffle_board) as shuffle:
                f = self.one_turn((0, 2), (0, 3))
                shuffle.assert_called_once()
        self.assertEqual(f[1][1:3], (60, 29))
        self.assertIn('洗牌', f[1][3])
        self.assertTrue(B.has_move(f[1][0]))

    def test_no_shuffle_at_end(self):
        x = B.new_board(random.Random(1))
        with patch.object(main, 'MAX_MOVES', 1), patch.object(B, 'new_board', return_value=x):
            with patch.object(B, 'has_move', side_effect=AssertionError('终局不需要查死局')):
                f = self.one_turn((2, 5), (2, 6))
                self.assertEqual(f[1][2], 0)


if __name__ == '__main__':
    unittest.main()
