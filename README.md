# FPS

基于 **Unreal Engine 5.1** 的第一人称射击练习项目，使用蓝图与 C++ 混合开发，正在从单人玩法扩展到多人联机。

## 项目内容

- 玩家移动、武器拾取与切换、射击、换弹、弹药和生命值 UI。
- AI 敌人的行为树、导航追踪、攻击，以及按玩家距离调整逻辑执行频率的 LOD 机制。
- 主菜单创建 Listen Server 房间、通过 IP 地址加入房间的基础联机逻辑。
- Actor 对象池及子弹复用逻辑。

## 开发环境

- Windows、Unreal Engine 5.1。
- Visual Studio 2022，安装 C++ 游戏开发工具及 Windows SDK。
- Git LFS：蓝图、地图等二进制资源通过 LFS 管理。

## 打开项目

```bash
git lfs install
git clone https://github.com/haimian-code/FPS.git
cd FPS
git lfs pull
```

1. 右键 `FPS.uproject`，生成 Visual Studio 项目文件。
2. 打开解决方案，使用 `Development Editor / Win64` 编译 `FPS` 项目。
3. 用 UE 5.1 打开 `FPS.uproject`，从主菜单进入游戏。

主要代码位于 `Source/FPS/AI` 和 `Source/FPS/Pooling`；玩家、武器及 UI 逻辑主要位于 `Content` 下的蓝图中。战斗地图为 `Content/Scrapopolis/Levels/Level_Scrapopolis_Demo.umap`。

## 当前状态

项目仍在开发中，客户端拾取、切枪等联机流程仍需调试。当前提交用于保存开发进度。
