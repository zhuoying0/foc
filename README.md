# foc —— 从零实现 FOC（STM32F405 + DRV8303）

一块 STM32F405VGT6 驱动板，一台无刷电机，不用任何现成库，从六步换相一路做到无感 FOC。
每个阶段是一个**完整可编译、可烧录、可复现**的独立工程，按目录顺序递进。

## 硬件

| 项目 | 型号 |
|---|---|
| MCU | STM32F405VGT6（Cortex-M4F，168 MHz，1 MB Flash / 128 KB SRAM + 64 KB CCM，LQFP100） |
| 驱动板 | `foc双驱`（立创EDA 工程 `foc双驱.eprj2`） |
| 栅极驱动 | DRV8303 ×2（SPI 配置，内置电流采样放大器） |
| 功率级 | 三相 H 桥，24 V 母线 |
| 调试探针 | DAP-Link（SWD） |

引脚分配（来自原理图网表）：

- **TIM1**（M0）：PA8/PA9/PA10 高侧 + PB13/PB14/PB15 低侧
- **TIM8**（M1）：PC6/PC7/PC8 高侧 + PA7/PB0/PB1 低侧
- 电流采样：PC0/PC1（M0）、PC3/PC2（M1）
- `EN_GATE` = PB12，`nFAULT` = PD2
- SPI1 = PC10/PC11/PC12，片选 PC13（M0）/ PC14（M1）
- 五向开关：UP=PE4 / DOWN=PE2 / LEFT=PE5 / RIGHT=PE3 / CENTER=PE6（COM 接 VCC，下拉输入，**按下为高**）
- PE15 经 Q1 驱动 TFT 背光

## 路线图

| 阶段 | 主题 | 核心内容 | 目录 | 状态 |
|---|---|---|---|---|
| 1 | 开环六步换相 | 6 个矢量、120° 导通、方波 | [`01-六步换相`](01-六步换相/) | 已完成，电机可转 |
| 2 | 开环正弦 V/F | SVPWM 零序注入 + 恒压频比 + 频率斜坡 | [`02-SPWM开环正弦`](02-SPWM开环正弦/) | 已完成，电机可平滑调速 |
| 3 | 电流环 | 相电流采样、Clarke/Park、PI 调节 | `03-电流环` | 待建 |
| 4 | 速度环 + 编码器 | 角度反馈、速度 PI、电角度对齐 | `04-速度环编码器` | 待建 |
| 5 | 无感观测器 | 滑模 / 龙伯格观测器、反电动势过零 | `05-无感观测器` | 待建 |

每个阶段目录都带一份详尽的 `README.md`，记录该阶段的原理推导、参数含义、
上电验证步骤，以及踩过的坑。

## 构建与烧录

每个阶段目录结构一致（CMake + Ninja + arm-none-eabi-gcc），进入任意阶段目录后：

```bash
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug
cmake --build build
openocd -f interface/cmsis-dap.cfg -f target/stm32f4x.cfg \
        -c "program build/stm32f405_minimal.elf verify reset exit"
```

依赖：`arm-none-eabi-gcc`、`CMake ≥ 3.20`、`Ninja`、`OpenOCD`，全部需在 `PATH` 中。

> **必须指定 `-G Ninja`**，工程未提供 Makefile 生成器支持。

## 三个阶段共用的关键教训

1. **`bsp_motor_pwm_enable()` 只置 MOE**，绝不能在里调 `HAL_TIM_PWM_Start()` ——
   后者会把三相 `CCxE/CCxNE` 全置 1，覆盖掉换相表里设好的"悬空 / 下桥常通"状态，直接上下管直通。
2. **互补输出必须两路都使能**：`CCxE=1 + CCxNE=1 + CCR=0` 才是"下桥常通"。
   只开 `CCxNE` 时 CHxN 不会稳定驱动引脚，实测表现为"上桥能拉到母线、下桥永远不导通"。
3. **有源晶振用 `RCC_HSE_BYPASS`**，不能用 `RCC_HSE_ON`，否则内部驱动电路和晶振输出对打。
   `HSE_VALUE` 也要同步改成 8 MHz。
4. **工程路径含中文时，CMake 自定义命令一律用相对路径**。把带中文的绝对路径塞进
   `cmd.exe` 子壳会被代码页转换破坏，`objcopy` 报 `No such file or directory`。

## 目录说明

```
foc/
├── 01-六步换相/          # 阶段 1：开环六步 + 按键调速
├── 02-SPWM开环正弦/      # 阶段 2：SVPWM + 开环 V/F
└── README.md            # 本文件
```

各阶段目录内部结构相同：

```
├── CMakeLists.txt
├── STM32F405VGTX_FLASH.ld
├── .clangd / .vscode/    # 编辑器与调试配置
├── Core/Inc, Core/Src    # 应用代码 + 自写的 BSP 驱动
└── Drivers/              # CMSIS + 用到的 HAL 源文件
```
