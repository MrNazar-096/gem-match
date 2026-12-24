"""宝石消消乐核心算法（纯逻辑，不依赖图形库，便于测试与答辩讲解）

数据结构映射：
- 棋盘：二维数组 board[row][col]，值为宝石颜色编号 0~COLORS-1
- 匹配检测：行/列扫描找连续 >=3 的同色段
- 连通块查找：BFS（队列）找与某格连通的同色宝石
- 下落：每列栈式压缩（非空元素下沉，顶部随机补充）
- 级联：队列逐轮处理消除，直到无新匹配
"""
import random
from collections import deque

ROWS, COLS, COLORS = 8, 8, 6


def new_board(rng=random):
    """生成初始棋盘：保证无现成三连，且至少存在一步可消除的交换。"""
    while True:
        board = [[rng.randrange(COLORS) for _ in range(COLS)] for _ in range(ROWS)]
        if find_matches(board):
            continue
        if has_move(board):
            return board


def find_matches(board):
    """扫描行与列，返回所有构成三连及以上的格子集合 {(r,c),...}。"""
    matched = set()
    for r in range(ROWS):  # 行扫描
        run = 1
        for c in range(1, COLS + 1):
            if c < COLS and board[r][c] == board[r][c - 1] and board[r][c] is not None:
                run += 1
            else:
                if run >= 3:
                    matched.update((r, c - k) for k in range(1, run + 1))
                run = 1
    for c in range(COLS):  # 列扫描
        run = 1
        for r in range(1, ROWS + 1):
            if r < ROWS and board[r][c] == board[r - 1][c] and board[r][c] is not None:
                run += 1
            else:
                if run >= 3:
                    matched.update((r - k, c) for k in range(1, run + 1))
                run = 1
    return matched


def connected_gems(board, start):
    """BFS（队列）查找与 start 连通的同色宝石集合。"""
    color = board[start[0]][start[1]]
    seen, queue = {start}, deque([start])
    while queue:
        r, c = queue.popleft()
        for dr, dc in ((1, 0), (-1, 0), (0, 1), (0, -1)):
            nr, nc = r + dr, c + dc
            if 0 <= nr < ROWS and 0 <= nc < COLS and (nr, nc) not in seen \
                    and board[nr][nc] == color:
                seen.add((nr, nc))
                queue.append((nr, nc))
    return seen


def apply_gravity(board, rng=random):
    """下落：每列非空宝石下沉（栈式压缩），顶部随机补充新宝石。"""
    for c in range(COLS):
        column = [board[r][c] for r in range(ROWS) if board[r][c] is not None]
        missing = ROWS - len(column)
        column = [rng.randrange(COLORS) for _ in range(missing)] + column
        for r in range(ROWS):
            board[r][c] = column[r]
    return board


def resolve_cascade(board, rng=random):
    """级联消除：队列逐轮处理，返回 (总消除数, 级联轮数, 每轮消除集合列表)。"""
    total, rounds, history = 0, 0, []
    queue = deque([find_matches(board)])
    while queue:
        matched = queue.popleft()
        if not matched:
            break
        rounds += 1
        total += len(matched)
        history.append(matched)
        for r, c in matched:
            board[r][c] = None
        apply_gravity(board, rng)
        queue.append(find_matches(board))
    return total, rounds, history


def try_swap(board, a, b):
    """尝试交换相邻两格；若交换后无匹配则换回。返回是否成功。"""
    (r1, c1), (r2, c2) = a, b
    if abs(r1 - r2) + abs(c1 - c2) != 1:
        return False
    board[r1][c1], board[r2][c2] = board[r2][c2], board[r1][c1]
    if find_matches(board):
        return True
    board[r1][c1], board[r2][c2] = board[r2][c2], board[r1][c1]
    return False


def has_move(board):
    """检测是否存在一步可消除的交换（遍历模拟交换）。"""
    for r in range(ROWS):
        for c in range(COLS):
            for dr, dc in ((0, 1), (1, 0)):
                nr, nc = r + dr, c + dc
                if nr < ROWS and nc < COLS:
                    board[r][c], board[nr][nc] = board[nr][nc], board[r][c]
                    ok = bool(find_matches(board))
                    board[r][c], board[nr][nc] = board[nr][nc], board[r][c]
                    if ok:
                        return True
    return False


def score_for(eliminated, cascade_round):
    """计分：每颗 20 分，级联轮次倍增（第 n 轮 ×n），与网页最终版一致。"""
    return eliminated * 20 * cascade_round


def shuffle_board(board, rng=random):
    """死局时打乱原来的 64 颗宝石，返回新棋盘，不改动传入的棋盘。"""
    gems = [gem for row in board for gem in row]
    for _ in range(60):
        rng.shuffle(gems)
        candidate = [gems[i:i + COLS] for i in range(0, len(gems), COLS)]
        # 先排除现成三连，再试探能否通过下一次交换形成三连。
        if not find_matches(candidate) and has_move(candidate):
            return candidate
    # 60 次重排均未通过双重校验，重新生成，颜色数量可能改变。
    return new_board(rng)
