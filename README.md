# 宝石消消乐 · C++ V5.0

北京交通大学《数据结构综合实训》小组项目

代码仓库  https://github.com/MrNazar-096/gem-match

## 启动游戏

完整交付包请先解压，再双击 Game/GemMatch.exe。Windows 10 或 11 的 x64 桌面环境可运行，程序采用静态 C++ 运行库。宝石和动画由 GDI+ 绘制，短提示音由程序合成。无需联网或安装外部资源包。

- 单击一颗宝石，再单击相邻宝石，或沿行、列拖动。再次点击已选宝石可取消选择。
- H 键或“提示”高亮一对可消除的相邻宝石。R 键或“重新开始”重置棋盘。
- “音效”按钮开关提示音。播放消除动画期间请等待本回合结束。
- 每步仅扣一次。连锁每轮得分为 20 × 本轮消除数 × 轮次。30 步结束后总分至少 3000 分获胜。
- 无路时自动重排，分数与剩余步数不变。

## 从源码编译

打开 Source/GemMatch.sln。需要 Visual Studio 的“使用 C++ 的桌面开发”工作负载及 Windows SDK。使用 Release、x64 配置，选择“生成解决方案”。本机验证使用 Visual Studio 18、MSVC 14.51、Windows SDK 10.0.26100.0。工程为 Visual Studio 2022 配置了 v143 工具集分支。
两个项目均使用 C++17。GemMatch 为游戏，Tests 为独立控制台测试程序。生成目录为与 Source 同级的 Game。仅含源代码的仓库副本需先生成两个项目。

在 x64 Native Tools 命令提示符中，从项目根目录也可执行

    msbuild Source\GemMatch.sln /p:Configuration=Release /p:Platform=x64

## 验证与复盘

在项目根目录打开 PowerShell 运行

    .\Game\Tests.exe
    .\Game\GemMatch.exe --replay | Out-Null

正常输出以 TOTAL 17 PASS 结束。第二条命令在当前可写目录输出 start.png、first.png、second.png、win.png、loss.png、hint.png，同名图片会被覆盖。建议在独立目录中生成复盘图。该模式使用固定数据且静音，不打开交互窗口。

## 模块

Game.h 定义棋盘、手写容器和回合记录。Game.cpp 实现匹配、查路、补位和洗牌。GameController.cpp 管理回合与得分。GameView.cpp 提供界面和复盘入口。Fixture.h 和 Tests.cpp 提供固定输入及自动化验证。
