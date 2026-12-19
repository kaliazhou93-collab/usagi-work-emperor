# 打工皇帝乌萨奇 · 夜市十二班

上任第一天，先烤玉米。🌽

乌萨奇揭下了夜市的皇冠告示。想戴上皇冠，得先把十二个班上完。第一摊要看准火候，到了月台要接货，忙起来还得记单、送货、踩节拍。视频里那台黄色的小喵机，就是这款游戏最初开摊的地方。

![乌萨奇完成一单后交班的像素动画](media/handoff.gif)

[看 16 秒小喵机实拍](media/demo.mp4)

## 开摊

在仓库首页点 **Code → Download ZIP**。解压后，双击 `index.html` 即可离线玩。喜欢用 Game Boy Color 模拟器的玩家，也可以直接打开 [usagi.gbc](usagi.gbc)。这是游戏卡带文件；实拍里的小喵机使用内置游戏版本。

| 想做什么 | 在网页上怎么按 |
| --- | --- |
| 从头开摊、翻开场剧情 | 按 A（键盘 Z 或空格） |
| 从封面或剧情直接选班 | 按 B（键盘 X），用方向键选班，按 A 确认 |
| 玩当前这一班 | 看开工提示，使用方向键和 A、B。也可直接点屏幕下方的按键 |

## 改游戏

`src/game.c` 里是十二班的顺序、订单目标和玩法。`src/tiles/` 是编译时直接使用的像素图块、文字和角色数据。网页使用 binjgb 运行同一份游戏卡带。

在 Windows 安装 GBDK-2020 和 Python 3 后，在解压目录打开**本地 PowerShell**。把示例路径换成自己的 GBDK 安装目录。

```powershell
.\build.ps1 -GbdkRoot 'C:\gbdk'
```

构建会同时更新 `usagi.gbc` 和网页试玩数据。已安装 Node.js 的开发者可以运行下面的通关检查。

```powershell
node .\src\check.cjs
```

本作是《吉伊卡哇》角色乌萨奇的同人小游戏。网页模拟器 binjgb 的[来源](emulator/source.txt)和[许可证](emulator/LICENSE)随仓库附上。
