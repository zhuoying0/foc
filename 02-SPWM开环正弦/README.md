# stm32f405_motor
STM32F405VGT6 最小裸机工程，CMake + Ninja + arm-none-eabi-gcc 构建。

- MCU：STM32F405VGT6（Cortex-M4，LQFP100，128 KB SRAM + 64 KB CCM，1 MB Flash）
- 目标板：`foc双驱` 驱动板（立创EDA 工程 `foc双驱.eprj2`），板上 U3 即 STM32F405VGT6
- 系统时钟：168 MHz（HSE 8 MHz 有源晶振 → PLL，BYPASS 模式，PLLM=8 / PLLN=336 / PLLP=2 / PLLQ=7）
- 总线时钟：HCLK 168 MHz / PCLK2 84 MHz / PCLK1 42 MHz
- 电压档：Scale 1，Flash 等待周期 5 WS
- 链接脚本：`STM32F405VGTX_FLASH.ld`（VG 与 RG 的存储资源相同，脚本仅文件名与注释按 VGTx 调整）

## 目录结构

```
.
├── CMakeLists.txt
├── STM32F405VGTX_FLASH.ld
├── .clangd                      # clangd 头文件预包含配置
├── .vscode/
│   ├── settings.json            # clangd / CMake Tools
│   ├── launch.json              # Cortex-Debug 调试配置
│   └── tasks.json               # 构建 / 清理 / 烧录任务
├── Core/
│   ├── Inc/
│   │   ├── main.h
│   │   ├── stm32f4xx_hal_conf.h
│   │   ├── stm32f4xx_it.h
│   │   ├── bsp_motor_pwm.h        # 电机 PWM（TIM1 三相互补）
│   │   ├── bsp_key_port.h         # 按键引脚、极性与时间参数
│   │   ├── bsp_lcd_port.h         # TFT 引脚 + 软件 SPI
│   │   ├── spwm.h                 # 反 Park / 反 Clarke / 占空比映射
│   │   ├── vf.h                   # 开环 V/F：TIM6 节拍、斜坡、V/f 曲线
│   │   ├── sixstep.h              # 阶段 1 六步换相（保留作对照，本阶段不调用）
│   │   ├── drv8303.h              # 栅极驱动器
│   │   ├── drv_key.h              # 按键驱动
│   │   └── drv_st7789.h           # ST7789 命令层
│   └── Src/
│       ├── main.c
│       ├── stm32f4xx_it.c
│       ├── system_stm32f4xx.c
│       ├── startup_stm32f405xx.s
│       ├── bsp_motor_pwm.c
│       ├── bsp_lcd_port.c
│       ├── spwm.c
│       ├── vf.c
│       ├── sixstep.c
│       ├── drv8303.c
│       ├── drv_st7789.c
│       └── drv_key.c
└── Drivers/
    ├── CMSIS/
    └── STM32F4xx_HAL_Driver/
```

## 环境要求

| 组件 | 版本 | 本机路径 |
|---|---|---|
| arm-none-eabi-gcc | 15.3.1 | `D:/work/Toolchain/arm-gnu-toolchain-15.3.rel2-mingw-w64-i686-arm-none-eabi` |
| CMake | ≥ 3.20 | `D:/work/Toolchain/cmake-4.5.1-windows-x86_64` |
| Ninja | 任意 | `D:/work/Toolchain/ninja` |
| OpenOCD | 0.12.0 | `D:/work/Toolchain/OpenOCD-20260302-0.12.0`（调试/烧录用） |

三者都需要在 `PATH` 中。

> **必须用 Ninja 生成器**。本机没有安装 `make`，不指定 `-G Ninja` 时 CMake 会因找不到默认生成器而失败。

## 构建

```bash
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug
cmake --build build
```

产物在 `build/`：

| 文件 | 用途 |
|---|---|
| `stm32f405_minimal.elf` | 带调试信息，调试器用 |
| `stm32f405_minimal.bin` | 纯二进制，烧录用 |
| `stm32f405_minimal.hex` | Intel HEX |
| `stm32f405_minimal.map` | 链接映射表 |

参考体积：`text 28056 / data 108 / bss 2220`（阶段 1 为 22260 / 108 / 2204）。

> **工程目录名含中文时的一个坑**：`CMakeLists.txt` 第 9 节的 `POST_BUILD` 用相对文件名 +
> `WORKING_DIRECTORY`，不用 `${PROJECT_BINARY_DIR}` 绝对路径。否则 CMake 会把带中文的绝对路径
> 塞进 `cmd.exe` 子壳执行，编码一转换就变乱码，objcopy 报 `No such file or directory`。
> 编译和链接本身没问题，只有生成 `.bin/.hex` 这一步会挂。

## 时钟配置要点

- **有源晶振必须用 `RCC_HSE_BYPASS`**，不能用 `RCC_HSE_ON`。有源晶振自行输出方波接到 `OSC_IN`(PH0)，
  `OSC_OUT`(PH1) 悬空；用 `HSE_ON` 会让 MCU 内部驱动电路与晶振输出对打。
- `stm32f4xx_hal_conf.h` 的 `HSE_VALUE` 已从默认的 25 MHz 改为 **8 MHz**。
  这个值影响 `HAL_RCC_GetSysClockFreq()`、`HAL_Delay()`、UART 波特率计算，换晶振时必须同步修改。
- 168 MHz 三件套必须同时满足：`PLLP=DIV2`、`VOLTAGE_SCALE1`、`FLASH_LATENCY_5`。
- `main.c` 里的 `g_sysclk_hz` / `g_hclk_hz` / `g_pclk1_hz` / `g_pclk2_hz` 是调试观察变量，
  烧录后在 Watch 窗口看，期望 `168000000 / 168000000 / 42000000 / 84000000`，确认后可删除。

## 烧录

```bash
openocd -f interface/cmsis-dap.cfg -f target/stm32f4x.cfg \
        -c "program build/stm32f405_minimal.elf verify reset exit"
```

探针为 DAP-Link，SWD 接线：`3V3` `GND` `SWDIO` `SWCLK`。

## 调试

VS Code 安装 **Cortex-Debug** 扩展（Marus25），按 F5 即可（会先执行"构建固件"任务再下载并停在 `main`）。

> `while(1)` 空循环里不要下断点后点"继续"，会瞬间命中百万次导致 IDE 卡死。

## HAL 模块

`CMakeLists.txt` 编译了 `Drivers/STM32F4xx_HAL_Driver/Src` 下用到的 HAL 源文件，
与 `stm32f4xx_hal_conf.h` 启用的模块对齐：

| 模块 | 宏 | 用途 |
|---|---|---|
| CORTEX | `HAL_CORTEX_MODULE_ENABLED` | NVIC、SysTick |
| RCC | `HAL_RCC_MODULE_ENABLED` | 时钟树 |
| GPIO | `HAL_GPIO_MODULE_ENABLED` | 引脚 |
| FLASH | `HAL_FLASH_MODULE_ENABLED` | Flash 擦写 |
| PWR | `HAL_PWR_MODULE_ENABLED` | 低功耗、电压档、备份域（PC13 需要） |
| TIM | `HAL_TIM_MODULE_ENABLED` | TIM1 互补 PWM、TIM7 换相节拍 |
| SPI | `HAL_SPI_MODULE_ENABLED` | DRV8303 寄存器配置 |
| DMA | `HAL_DMA_MODULE_ENABLED` | TIM/SPI 头文件依赖 `DMA_HandleTypeDef`，必须开 |

**注意：`HAL_FLASH_MODULE_ENABLED` 和 `HAL_PWR_MODULE_ENABLED` 不能关闭。**
它们控制 `stm32f4xx_hal_flash.h` / `stm32f4xx_hal_pwr.h` 的包含，而 `main.c` 用到的
`FLASH_LATENCY_2`（定义在 `flash_ex.h`）和 `__HAL_PWR_VOLTAGESCALING_CONFIG`
（定义在 `pwr_ex.h`）就在这两个头文件里。关掉宏会导致编译失败。

### 增加外设

以串口为例：

1. 从 ST 官方 `STM32CubeF4` 仓库拷 `stm32f4xx_hal_uart.c` 到 `Drivers/STM32F4xx_HAL_Driver/Src/`
2. 在 `stm32f4xx_hal_conf.h` 打开 `#define HAL_UART_MODULE_ENABLED`
3. 把该 `.c` 加入 `CMakeLists.txt` 的 `SRCS`

## 阶段 2：SPWM 开环 V/F（当前进度）

目标：三相输出真正的正弦波，按恒压频比给电压，把 **正弦调制 / 相序与方向 / 频率爬坡** 三件事验证掉。
没有电流环、没有编码器，角度完全靠软件累加，所以叫"开环强拖"。

信号链（对应 B 站《从1开始学习FOC》第 2、3 章）：

```
Ud/Uq ──反Park──► Uα/Uβ ──反Clarke──► Ua/Ub/Uc ──0.5+u/Vdc──► duty[3]
```

- `ud/uq` 的单位是**伏特**，不是调制比；`ud = 0.5·m·Vdc` 时才等价于调制比 m
- 等幅值 Clarke 的性质：三相占空比之和恒为 1.5（限幅前），上板时可用它快速判断系数有没有写错

| 文件 | 职责 | 不负责 |
|---|---|---|
| `Core/Src/spwm.c` | 反 Park + 反 Clarke + 占空比映射，纯数学 | 不知道定时器、死区、母线从哪来 |
| `Core/Src/vf.c` | TIM6 10 kHz 节拍、频率斜坡、V/f 曲线 | 不知道 CCR 怎么换算 |
| `Core/Src/bsp_motor_pwm.c` | TIM1 20 kHz 中心对齐、三相互补、死区 1 µs | 不知道角度、电压 |
| `Core/Src/drv8303.c` | EN_GATE 时序、SPI1 读写、nFAULT | 不产生波形 |
| `Core/Src/drv_key.c` | 五向开关消抖与事件 | 与电机无关 |
| `Core/Src/bsp_lcd_port.c` | TFT 引脚电平、软件 SPI 位时序 | 不知道 ST7789 命令 |
| `Core/Src/drv_st7789.c` | 初始化序列、窗口、填充、字符 | 不知道引脚怎么接 |
| `Core/Src/sixstep.c` | 阶段 1 的六步换相，保留作对照，本阶段不调用 | — |

### 按键映射（五向开关，COM 接 VCC，下拉输入，**按下为高**）

| 按键 | 引脚 | 功能 |
|---|---|---|
| 上 | PE4 | 目标频率 +2 Hz（上限 100 Hz） |
| 下 | PE2 | 目标频率 −2 Hz（下限 0） |
| 左 | PE5 | 反转 |
| 右 | PE3 | 正转 |
| 中 | PE6 | 启停 |

`key_tick()` 在 `SysTick_Handler()` 里以 1 ms 周期调用，与 `KEY_TICK_MS = 1` 一致。

### 上电顺序

`key_init()` → `st7789_init()` → `drv8303_init()` → `bsp_motor_pwm_init()` → `vf_init()` →
`drv8303_enable(1)` → 按中键 `vf_start()`

`vf_start()` 内部四步：三相写 50%（零矢量）→ 切 `PHASE_OUT_PWM_HIGH` → 置 MOE → 开 TIM6 中断。

### 四个必须知道的点

1. **MOE**：`bsp_motor_pwm_enable()` 只置 MOE，**不要**在里面调 `HAL_TIM_PWM_Start()`。
   后者会把三相 `CCxE/CCxNE` 全置 1，覆盖掉 `set_output()` 设好的状态，等于上下管直通。
2. **三相都 50% 再开输出**：SPWM 是三相同时斩波（不像六步有"悬空相"），
   带着 0/100% 的占空比直接开 MOE 等于给满幅矢量，冲击电流很大。
3. **死区吃掉低占空比**：`BDTR.DTG = 0x94` ≈ 1 µs，占 20 kHz 周期（50 µs）的 2%，
   所以 `spwm.c` 把占空比钳在 `[0.03, 0.97]`。
4. **屏幕刷新只能放主循环**：软件 SPI 刷一行要几十毫秒，放进 10 kHz 中断会直接卡死。

### 第一次上电怎么验（四步，每步都要有确定现象）

> **参数前提**：`VF_BOOST 0.06`、`VF_F_NOMINAL 315`、`VF_M_NOMINAL 0.85`、`Vdc = 24 V`。
> 由此 `f ≤ 100 Hz` 时调制比最大只有 0.31，**凑不出 m = 0.5**，请按下面列出的实测值对照。
> 换算关系：`f` 是**电频率**，机械转速 = `f × 60 / 7`（7 极对）；线电压有效值 = `14.7 × m`。

#### 第 1 步 静态零频（不接电机）

先按"下"把目标频率减到 **0 Hz**，再按中键启动。`vf_start()` 会把 `g_theta` 和 `g_freq`
一起清 0，目标也是 0，所以矢量固定在 θ = 0° 不动，可以拿表慢慢量。

| 相 | 占空比 | 对地电压 | 示波器 |
|---|---|---|---|
| A | 0.530 | 12.72 V | PA8 高电平 53.0% |
| B | 0.485 | 11.64 V | PB13 高电平 48.5% |
| C | 0.485 | 11.64 V | PB15 高电平 48.5% |
| 合计 | 1.500 | **36.0 V** | 关键判据 |

**三相电压之和恒为 `1.5 × Vdc = 36.0 V`**，与角度、调制比都无关。这条不等就说明
Clarke 系数写错了（最常见是误用 √(2/3) 的等功率形式）。

#### 第 2 步 空载 50 Hz（仍不接电机）

把目标加到 50 Hz 再启动。正弦调制会让每相占空比的**平均值**回到 0.5，所以：

- 万用表 DC 量 A / B / C 到 GND：**都应是 12.00 V ±0.1**（不再是 12.72 / 11.64）
- 示波器看 PA8：占空比在 **40.7% ~ 59.3%** 之间按 50 Hz 摆动（0.5 ± 0.5 × m，m = 0.185）
- 三路包络互差 **120°**，即一个 20 ms 电周期内错开 **6.67 ms**；顺序不对就是相序接反

这一步同时验证"调制确实在动"和"相序正确"两件事，比用调试器手动改角度更省事。

#### 第 3 步 接电机 2 Hz

按键步长是 ±2 Hz，到不了 1 Hz，用 **2 Hz**（≈ 17 rpm）。转子应连续缓慢转动，
不是一顿一顿。电流约 **0.2 A** —— 这是 boost 补 `I·R` 的空载电流，不是负载电流，属正常。
明显超过 0.5 A 就要停下来查 boost 与相序。

#### 第 4 步 升频

| 目标 | 机械转速 | 调制比 | 线电压 | 屏幕 M |
|---|---|---|---|---|
| 2 Hz | 17 rpm | 0.065 | 0.96 V | 7% |
| 10 Hz | 86 rpm | 0.085 | 1.25 V | 9% |
| 50 Hz | 429 rpm | 0.185 | 2.72 V | 19% |
| 100 Hz | 857 rpm | 0.311 | 4.57 V | 31% |

升频过程应平滑、声音由低到高、电流随频率缓慢上升。出现尖叫 / 抖动 / 失步时，
先把 `VF_RAMP_HZ_PER_S` 从 10 降到 5，再把 `VF_BOOST` 从 0.06 提到 0.10（约 0.3 A）重试。

> 当前 `VF_F_MAX = 100 Hz` 只放到 857 rpm。要跑满 2700 rpm 需放到 315 Hz，
> 但 10 kHz 节拍在 315 Hz 下每电周期只剩 31.7 个角度点（11.4°/步），波形会明显台阶化。

调试观察变量：`g_drv_status`（STATUS1，0 为无故障）、`g_motor_run`、`g_motor_dir`、`g_motor_mod`；
频率与调制比也可直接看 `vf_get_hz()` / `vf_get_modulation()`。

## 关于固件体积

`CMakeLists.txt` 里这三行是"体积零成本"的前提，**不要删除**：

```cmake
-fdata-sections
-ffunction-sections
-Wl,--gc-sections
```

没有它们，未调用的 HAL 函数会全部进入固件（实测会从 4.7 KB 涨到约 234 KB）。

## clangd 配置说明

ST 的 HAL / CMSIS 头文件**普遍不自包含**，单独打开某个 `.h` 会飘红。
`.clangd` 通过强制预包含 `stm32f4xx.h` 来模拟真实编译时的包含顺序：

```yaml
If:
  PathMatch: .*\.h$
CompileFlags:
  Add: [-include, stm32f4xx.h]
---
If:
  PathMatch: '.*[\\/](stm32f4xx|stm32f405xx)\.h$'
CompileFlags:
  Remove: [-include, stm32f4xx\.h]
```

- 第二条是例外：`stm32f4xx.h` 和 `stm32f405xx.h` 本身自包含，预包含反而会打乱 `__IO` 宏的定义顺序。
- `PathMatch` 必须用 `[\\/]` 锚定文件名开头，否则 `system_stm32f4xx.h` 这类文件会被误匹配。

这些只影响编辑器显示，不影响 `arm-none-eabi-gcc` 的实际编译。
