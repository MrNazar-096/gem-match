# 宝石消消乐 V4.0

解压整个文件夹后，双击 web/index.html 即可演示。网页内含逻辑、图形与音效，不依赖 Python 或外部素材。演示请用本包内的文件，之前的在线分享页不会随本地更新。

## Python 版

在本 README 所在的 source 目录打开终端。推荐使用 Python 3.12 和独立虚拟环境。

```sh
python -m pip install -r requirements.txt
python main.py
```

Python 版依赖 pygame-ce（兼容 Python 3.14，代码中仍 import pygame）。网页和下方流程测试都不需要安装 pygame。

## 玩法与实现

- 8×8 棋盘，六种宝石。点击两个上下左右相邻的格子，网页版也能滑动。三颗及以上同色连成直线即可消除。无效交换恢复原位，不扣步。
- 有效交换扣一步，每轮得分为去重格数 × 20 × 轮次。轮次从 1 开始。第 30 步所有连锁结束后才按总分结算，达到 3000 分获胜。提前达标仍可继续操作。R 键重开，网页版也有按钮。
- 仍有步数却找不到有效交换时，最多重排原有颜色 60 次，仍无解时重新生成。只换棋盘，保留分数和剩余步数。最后一步不洗牌。
- board.py 管棋盘和算法，main.py 管事件和计分。Python 使用 deque，网页使用数组队列，每一项代表一轮匹配。connected_gems 是 Python 的辅助 BFS 函数。
- 网页独立运行。最高连锁、滑动、提示、特效和音效是网页功能。结算动画期间请等待本次操作结束后再重开。

## 复测

在 source 目录分别执行以下命令。Python 测试使用标准库，网页逻辑测试使用 Node.js 内置模块。

```sh
python -B -m unittest discover -s tests -v
node tests/test_web.cjs
```

结果和测试边界见 tests/regression-v4.md。本包为 V4 代码与合并版材料（PPT、设计文档已按 V4 规则改齐）；已签字的 test-record.docx 为原 20 条记录，与 V4 自动化测试分开报告。GitHub 仓库（https://github.com/MrNazar-096/gem-match）已同步更新至 V4。versions/v1 和 versions/v2 原样保留，当前运行入口不在其中。
