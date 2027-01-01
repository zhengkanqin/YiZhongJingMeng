# 一中惊梦

**枝江一中校园漫游　·　Unreal Engine 5.9　·　Windows　·　0.5.0**

![一中惊梦主菜单，月色下的枝江一中校门](资源/outputs/讨论_assets/evening.webp)

从校门走到「唤醒」石，绕过教学楼后的台阶，到湖边看一场日落。《一中惊梦》用一座安静的虚拟校园，留住对枝江一中的记忆。部分空间根据已有资料推定，细节可能与实景有出入。

## 目前可以体验什么

- **游览模式**　走进教室、实验室和宿舍，或从相册直接前往 36 个地点。按 `T` 切换时段，`F` 切换室内灯光，`V` 进入自由镜头。
- **地点相册**　按 `M` 打开相册，`Q` 和 `E` 翻页，`P` 拍照，`Home` 回到校门。
- **游览交互**　物件上方出现墨底金边的 `E` 时，按键即可使用。按 `L` 开关手电筒，切换装备后仍可照明。
- **第一人称练习**　按 `Tab` 打开行囊，按 `N` 展开练习靶。左键开火，右键瞄准，`4` 取出带 8 倍镜的暮隼。`R` 换弹，`I` 检视，`X` 收起。近战可边跑边挥击，左键轻击，右键重击。
- **投掷物与符纸**　`5` 鸣雷、`6` 流岚，按住左键低抛或右键高抛，蓄力越久投得越远。离开浓烟后，视野遮挡从 98% 在 10 秒内降到零。用 `7` 到 `0` 取出力场、疾跑、跳跃和穿墙符，隐身符在行囊右列，取出后按左键使用。
- **随堂练习**　走近课桌按 `E` 坐下。键盘、鼠标和手柄都能答题。交卷后可查看解析，按 `R` 订正错题，按 `N` 再练一套。
- **恐怖模式**　首页第四项进入文华楼化学实验室的雷雨片段。片尾按回车重看，随时按 `Esc` 返回。片段含闪电和突发雷声。
- **设置**　游览时按 `Esc` 打开设置。在「按键绑定」里点击操作，按下新的键盘按键或鼠标按钮即可保存。上文采用默认键位。

当前版本支持单人体验，逃杀和爆破仍为预留入口。

| 校门前的石刻 | 教学楼后的台阶 |
| :---: | :---: |
| ![石刻](资源/outputs/讨论_assets/inscription.webp) | ![台阶](资源/outputs/讨论_assets/side-steps.webp) |

## 运行工程

本地已有打包版时，双击 [一中惊梦.cmd](一中惊梦.cmd) 即可运行。兼容模式可在项目根目录运行 `一中惊梦.cmd low`。

本仓库包含 UE 工程、C++ 源码、模型和贴图。已导入的场景可直接使用，无需先安装 Blender 或重新生成地图。

| 环境 | 版本与组件 |
| --- | --- |
| 引擎 | Windows x64，Unreal Engine 5.9 |
| 编译器 | Visual Studio 的「使用 C++ 的游戏开发」工作负载。已实测 MSVC 14.50.35737 和 Windows SDK 10.0.26100.0 |
| 命令行 | PowerShell 7、Git、Git LFS |

如果编译日志提示 `UnrealBuildTool has banned the MSVC 14.51`，在 Visual Studio Installer 的「单个组件」中增装 MSVC 14.50 的 x64/x86 生成工具，选择 14.50.35723 或更新的 14.50 补丁版本。

在 PowerShell 中执行以下命令。启动脚本使用 D 盘，默认引擎目录为 `D:\ExtensionApp\ue\UE_5.9`。如果安装位置不同，先设置当前窗口的 `$env:YIZHONG_UE_ROOT`，指向包含 `Engine` 子目录的 UE 5.9 安装目录。

```powershell
git lfs install
git clone https://github.com/zhengkanqin/YiZhongJingMeng.git D:\YiZhongJingMeng
Set-Location D:\YiZhongJingMeng
git lfs pull
.\UE编辑器.cmd
```

第一次打开需要编译 C++ 模块和着色器。地图载入后，点击编辑器的「运行」进入主菜单。工程入口为 [ZhijiangCampus.uproject](UE/ZhijiangCampus/ZhijiangCampus.uproject)，默认地图为 `/Game/Maps/Campus`。

仓库不包含已打包的可执行文件。需要独立运行时，关闭编辑器，在工程根目录执行以下命令。

```powershell
pwsh -NoProfile -File .\UE\ZhijiangCampus\Tools\BuildCampus.ps1 -Package
.\一中惊梦.cmd
```

第一人称道具与窗外黑影可以独立重建。模型由参数化几何生成，不依赖本地参考照片。开发者可查阅[模型重建与实机检查](UE/ZhijiangCampus/Tools/第一人称与答题验收.md)。

[按键与画质说明](UE/ZhijiangCampus/Tools/界面与性能.md) · [场景与建模记录](资源/outputs/漫游与建模说明.md) · [无人场景说明](资源/outputs/无人场景说明.md) · [Three.js 许可](资源/work/Three-LICENSE.txt)
