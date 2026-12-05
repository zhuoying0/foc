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
│   │   ├── bsp_pwm_tim1.h         # TIM1 三相互补 PWM
│   │   ├── svpwm.h                # 正弦 + 零序注入调制
│   │   ├── vf.h                   # 开环 V/F 控制
│   │   ├── sixstep.h              # 六步换相（阶段 1 遗留，未调用）
│   │   ├── drv8303.h              # 栅极驱动器
│   │   ├── drv_key.h              # 按键驱动
│   │   └── drv_key_config.h       # 按键引脚与时间参数
│   └── Src/
│       ├── main.c
│       ├── stm32f4xx_it.c
│       ├── system_stm32f4xx.c
│       ├── startup_stm32f405xx.s
│       ├── bsp_pwm_tim1.c
│       ├── svpwm.c
│       ├── vf.c
│       ├── sixstep.c
│       ├── drv8303.c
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

参考体积：`text 20904 / data 24 / bss 1904`。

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
| TIM | `HAL_TIM_MODULE_ENABLED` | TIM1 互补 PWM、TIM6 V/F 节拍、TIM7 换相节拍（阶段 1） |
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

## 五阶段路线图

| 阶段 | 主题 | 核心内容 | 目录 |
|---|---|---|---|
| 1 | 开环六步 | 6 个矢量、120° 导通、方波 | `01-六步换相` |
| **2** | **开环正弦 V/F** | **SVPWM + 恒压频比 + 频率斜坡** | **`02-SPWM开环正弦`（当前）** |
| 3 | 电流环 | 相电流采样、Clarke/Park、PI | 待建 |
| 4 | 速度环 + 编码器 | 角度反馈、速度 PI、电角度对齐 | 待建 |
| 5 | 无感观测器 | 滑模/龙伯格、反电动势过零 | 待建 |

---

## 阶段 2：开环正弦 V/F（当前进度）

阶段 1 让电机"能转"，但它转的是方波 —— 每 60° 电角度才换一次相，
定子磁场是跳着走的，所以低速抖、噪声大、电流有尖峰。

阶段 2 换成**连续旋转的定子磁场**：三相输出真正的正弦波，磁场平滑地转，
电机就安静、平顺了。代价是：仍然没有电流环、没有编码器，
频率和电压都是软件"猜"的，负载一重就会失步 —— 这就是后面阶段要解决的问题。

### 和阶段 1 的差别

| | 阶段 1 六步 | 阶段 2 V/F |
|---|---|---|
| 输出波形 | 方波，每 60° 跳一次 | 正弦，连续变化 |
| 每相状态 | 上桥常通 / 下桥常通 / 悬空 | 三相**全部**互补 PWM |
| 控制节拍 | TIM7 10 kHz（换相用） | TIM6 10 kHz（算角度用） |
| 电压来源 | 固定占空比 | V/f 曲线（随频率变） |
| 失步表现 | 抖动、堵转 | 电流飙升、闷响 |

### 三个文件分工

| 文件 | 职责 | 不负责 |
|---|---|---|
| `Core/Src/svpwm.c` | 给定角度和调制比 → 三相占空比 | 不知道频率、不知道电压 |
| `Core/Src/vf.c` | TIM6 10 kHz 节拍：频率斜坡 → 角度累加 → V/f 曲线 → 调 `svpwm` | 不知道占空比怎么变成波形 |
| `Core/Src/bsp_pwm_tim1.c` | 占空比 → TIM1 三相互补波形（阶段 1 复用，未改动） | 不知道角度、正弦 |

调用链很短：

```
TIM6 中断 (10 kHz)
  └─ vf_tick()
       ├─ 频率斜坡：g_freq 每次 +0.1 Hz，逼近 g_target
       ├─ 角度累加：θ += 2π·f·Ts
       ├─ V/f 曲线：m = BOOST + SLOPE·f
       ├─ svpwm_from_angle(θ, m, duty[3])
       └─ bsp_pwm_set_duty() × 3   → 写 CCR
```

### SVPWM 是怎么算的

```c
va = 0.5·m·cos(θ)
vb = 0.5·m·cos(θ − 120°)
vc = 0.5·m·cos(θ + 120°)

offset = 0.5·(max(va,vb,vc) + min(va,vb,vc))   // 零序注入
duty_i = 0.5 + (v_i − offset)
```

零序注入不改变**线电压**（相间电压），只把三相整体往中间压，
相当于把正弦顶部削平，从而多榨出 15% 的母线利用率。
没有分支、没有查表，适合放中断里。

> ⚠ 顺序不能反。如果先写成 `d = 0.5 + 0.5·m·cos(θ)` 再减 `offset`，
> 结果会以 **0** 为中心而不是 0.5，低频小 m 时直接变负数被 clamp 成 0，三相输出全废。
> 正确顺序是：**先减零序、再加偏置**。

`m` 的含义：`m = 1.0` 时相电压峰值 = 0.5·Vbus（等于普通正弦 PWM 的线性极限），
`m` 最大可以到 1.15（SVPWM 极限）。本工程把上限压到 0.95。

### 按键映射（五向开关，COM 接 VCC，下拉输入，**按下为高**）

| 按键 | 引脚 | 功能 |
|---|---|---|
| 上 | PE4 | 目标频率 +2 Hz |
| 下 | PE2 | 目标频率 −2 Hz |
| 左 | PE5 | 反转 |
| 右 | PE3 | 正转 |
| 中 | PE6 | 启停 |

与阶段 1 相比，上下键从"调占空比"改成"调频率" —— 因为电压已经由 V/f 曲线自己管了。

`Key_Tick()` 在 `SysTick_Handler()` 里以 1 ms 周期调用，与 `KEY_TICK_MS = 1` 一致。

### 上电顺序

`Key_Init()` → `drv8303_init()` → `bsp_pwm_init()` → `vf_init()` →
`drv8303_enable(1)` → 读 STATUS1 → 按中键 `vf_start()`

`vf_start()` 里先给三相 50% 占空比（三相同电位，线电压为 0，无冲击电流），
再把三相全部切到 `PHASE_OUT_PWM_HIGH`，最后置 MOE、开 TIM6。

### 参数怎么调（`Core/Src/vf.c` 顶部）

```c
#define VF_RAMP_HZ_PER_S    10.0f   /* 爬坡速度 10 Hz/s */
#define VF_BOOST            0.06f   /* 0 Hz 时的调制比 */
#define VF_F_NOMINAL        50.0f   /* 额定电频率 */
#define VF_M_NOMINAL        0.90f   /* 额定点调制比 */
#define VF_M_MAX            0.95f   /* 上限 */
```

V/f 曲线：`m = VF_BOOST + (VF_M_NOMINAL − VF_BOOST)/VF_F_NOMINAL × f`

按 24 V 母线、`VF_F_START = 10 Hz` 估算：

| 电频率 | 调制比 m | 线电压峰值 |
|---|---|---|
| 10 Hz | 0.23 | ≈ 5.5 V |
| 25 Hz | 0.48 | ≈ 11.5 V |
| 50 Hz | 0.90 | ≈ 21.5 V |

> 母线电压不同时，实际电压按 `m × Vbus` 等比缩放，上表要乘 `Vbus/24`。

**对症下药**：

| 现象 | 动作 |
|---|---|
| 只抖不转 / 转两下停 | `VF_BOOST` 调到 0.12 ~ 0.15 |
| 一启动电源就限流 | `VF_BOOST` 降到 0.03，`VF_M_NOMINAL` 降到 0.6 |
| 转起来但电流大、发热 | `VF_M_NOMINAL` 或 `VF_SLOPE` 降低 |
| 加速时闷响、失步 | `VF_RAMP_HZ_PER_S` 降到 3 ~ 5 |
| 想更慢地观察 | `VF_F_START`（`vf.h`）改小，如 5 Hz |

### 第一次上电怎么验

1. **先不接电机**，可调电源 24 V / 限流 0.5 A，烧录后上电
2. 万用表交流档量 A-B、B-C、C-A：应该是接近相等的三个交流电压
   （万用表测 20 kHz PWM 不准，只能看"有没有、是否三相对称"）
3. 接电机，限流调到 1 A，按中键（或把 `main.c` 里 `DEBUG_AUTO_START` 改成 1 让它上电自启），
   听声音：应该是平稳的"嗡——"而不是"嗒嗒嗒"
4. 按上键加频率，转速应该平滑上升；加速时若有闷响，说明失步，把爬坡速度调慢
5. 按左键反转：应该先减速到 0 再反方向爬坡（因为 `vf_set_dir` 只翻角度增量符号，
   频率斜坡不会跳变）

调试观察变量：`g_drv_status`（STATUS1，0 为无故障）、`g_motor_duty`（当前调制比 m）、
`g_motor_dir`、`g_motor_run`。

### 从阶段 1 继承下来的三个坑（仍然适用）

1. **MOE**：`bsp_pwm_enable()` 只置 MOE，**不要**在里面调 `HAL_TIM_PWM_Start()`。
   后者会把三相 `CCxE/CCxNE` 全置 1，覆盖掉外部设好的相状态，等于上下管直通。
   计数器与通道在 `bsp_pwm_init()` 里已经启动，`enable` 只负责"开门"。
2. **互补输出必须两路都使能**：`CCxE=0` + `CCxNE=1`（只开互补输出）时，CHxN 不会稳定驱动引脚，
   实测表现为"上桥能拉到母线、下桥永远不导通"。要让下桥常通，必须 `CCxE=1` + `CCxNE=1` + `CCR=0`，
   靠占空比决定谁导通，死区由 BDTR 自动插入。
3. **死区**：`BDTR.DTG = 0x94`，按 tDTS = 5.95 ns 计算约 1 µs。

### 阶段 1 的六步代码还在

`sixstep.c` 仍参与编译但没有任何地方调用它，`--gc-sections` 会把它整个丢掉（不影响体积）。
留着是为了对照阅读。想回到六步换相：`git checkout stage1`。

### 已知的简化

- **没有电流环**：负载一重就失步，失步后电流会飙升，靠电源限流保护
- **没有电压补偿**：母线电压波动时 V/f 曲线不跟着变，需要手动改 `VF_M_NOMINAL`
- **控制节拍 10 kHz，PWM 20 kHz**：占空比每两个 PWM 周期更新一次。
  电频率 100 Hz 时每周期只有 100 个点，波形略粗糙；后续阶段会改成和 PWM 同步
- **停止时直接关 MOE**：电机自由滑行，不会主动刹车。重启前要等电机完全停稳，
  否则 θ 从 0 重新开始，转子跟不上会失步

---

## 阶段 1：开环六步（已归档，`git tag stage1`）

目标：不做电流环、不用编码器，先让电机按固定节拍转起来，
一次性验证 **PWM 通路 / 功率级 / 换相时序** 三件事。

| 文件 | 职责 | 不负责 |
|---|---|---|
| `Core/Src/bsp_pwm_tim1.c` | TIM1 20 kHz 中心对齐、三相互补、死区 1 µs | 不知道换相、角度、电流 |
| `Core/Src/sixstep.c` | 六步换相状态机 + TIM7 10 kHz 节拍 | 不知道寄存器怎么配 |
| `Core/Src/drv8303.c` | EN_GATE 时序、SPI1 读写、nFAULT | 不产生波形 |
| `Core/Src/drv_key.c` | 五向开关消抖与事件 | 与电机无关 |

换相表（120° 导通，A+B− → C+B− → …共 6 步），
以及"上电后电机完全不转"的排查过程，都记录在阶段 1 的 README 和项目记忆里。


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
