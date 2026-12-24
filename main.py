"""宝石消消乐图形界面（pygame）

运行：pip install pygame 后执行 python main.py
玩法：点击一颗宝石，再点击相邻宝石交换；三连及以上消除得分，
走完 30 步并完成最后一轮连锁后，累计至少 3000 分获胜。R 键重开。
"""
import pygame
import board as B

CELL, TOP = 64, 90
W, H = B.COLS * CELL, B.ROWS * CELL + TOP
COLORS_RGB = [(231, 76, 60), (52, 152, 219), (46, 204, 113),
              (241, 196, 15), (155, 89, 182), (230, 126, 34)]
MAX_MOVES, TARGET = 30, 3000


def draw(screen, board, selected, score, moves, font, message=""):
    screen.fill((30, 30, 46))
    title = font.render(f"得分 {score} / {TARGET}    剩余步数 {moves}", True, (255, 255, 255))
    screen.blit(title, (16, 18))
    if message:
        screen.blit(font.render(message, True, (241, 196, 15)), (16, 50))
    for r in range(B.ROWS):
        for c in range(B.COLS):
            x, y = c * CELL, TOP + r * CELL
            pygame.draw.rect(screen, (45, 45, 66), (x + 2, y + 2, CELL - 4, CELL - 4), border_radius=10)
            color = COLORS_RGB[board[r][c]]
            pygame.draw.circle(screen, color, (x + CELL // 2, y + CELL // 2), CELL // 2 - 8)
            pygame.draw.circle(screen, (255, 255, 255), (x + CELL // 2 - 8, y + CELL // 2 - 8), 6)
            if selected == (r, c):
                pygame.draw.rect(screen, (255, 255, 255), (x + 2, y + 2, CELL - 4, CELL - 4), 3, border_radius=10)
    pygame.display.flip()


def main():
    pygame.init()
    screen = pygame.display.set_mode((W, H))
    pygame.display.set_caption("宝石消消乐")
    font = pygame.font.SysFont(["microsoftyahei", "simhei", "notosanscjksc"], 24)
    board, selected, score, moves, message = B.new_board(), None, 0, MAX_MOVES, ""
    clock = pygame.time.Clock()
    running = True
    while running:
        draw(screen, board, selected, score, moves, font, message)
        for event in pygame.event.get():
            if event.type == pygame.QUIT:
                running = False
            elif event.type == pygame.KEYDOWN and event.key == pygame.K_r:
                board, selected, score, moves, message = B.new_board(), None, 0, MAX_MOVES, ""
            elif event.type == pygame.MOUSEBUTTONDOWN and moves > 0:
                x, y = event.pos
                if y < TOP:
                    continue
                cell = ((y - TOP) // CELL, x // CELL)
                if selected is None:
                    selected = cell
                elif cell == selected:
                    selected = None
                else:
                    if B.try_swap(board, selected, cell):
                        moves -= 1
                        total, rounds, history = B.resolve_cascade(board)
                        gained = sum(B.score_for(len(m), i + 1) for i, m in enumerate(history))
                        score += gained
                        message = f"消除 {total} 颗，级联 {rounds} 轮，+{gained} 分"
                        # 还有下一步时才需要可玩的棋盘。洗牌不重置分数和步数。
                        if moves > 0 and not B.has_move(board):
                            board = B.shuffle_board(board)
                            message = "无可消除步，已自动洗牌"
                    else:
                        message = "交换无效：未形成三连"
                    selected = None
        # 达标后还能继续得分，最后一步的所有连锁都计入总分。
        if moves <= 0:
            if score >= TARGET:
                message = "恭喜获胜！按 R 再来一局"
            else:
                message = "步数用完，未达目标。按 R 重开"
        clock.tick(30)
    pygame.quit()


if __name__ == "__main__":
    main()
