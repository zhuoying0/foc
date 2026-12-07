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
│   │   ├── sixstep.h              # 六步换相状态机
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

参考体积：`text 15528 / data 24 / bss 1888`。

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

## 阶段 1：开环六步（当前进度）

目标：不做电流环、不用编码器，先让电机按固定节拍转起来，
一次性验证 **PWM 通路 / 功率级 / 换相时序** 三件事。

| 文件 | 职责 | 不负责 |
|---|---|---|
| `Core/Src/bsp_motor_pwm.c` | TIM1 20 kHz 中心对齐、三相互补、死区 1 µs | 不知道换相、角度、电流 |
| `Core/Src/sixstep.c` | 六步换相状态机 + TIM7 10 kHz 节拍 | 不知道寄存器怎么配 |
| `Core/Src/drv8303.c` | EN_GATE 时序、SPI1 读写、nFAULT | 不产生波形 |
| `Core/Src/drv_key.c` | 五向开关消抖与事件 | 与电机无关 |
| `Core/Src/bsp_lcd_port.c` | TFT 引脚电平、软件 SPI 位时序 | 不知道 ST7789 命令 |
| `Core/Src/drv_st7789.c` | 初始化序列、窗口、填充 | 不知道引脚怎么接 |

### 按键映射（五向开关，COM 接 VCC，下拉输入，**按下为高**）

| 按键 | 引脚 | 功能 |
|---|---|---|
| 上 | PE4 | 占空比 +5%（上限 50%） |
| 下 | PE2 | 占空比 −5%（下限 5%） |
| 左 | PE5 | 反转 |
| 右 | PE3 | 正转 |
| 中 | PE6 | 启停 |

`key_tick()` 在 `SysTick_Handler()` 里以 1 ms 周期调用，与 `KEY_TICK_MS = 1` 一致。

### 上电顺序

`key_init()` → `drv8303_init()` → `bsp_motor_pwm_init()` → `sixstep_init()` →
`drv8303_enable(1)` → 按中键 `sixstep_start()`

### 三个必须知道的点

1. **MOE**：`bsp_motor_pwm_enable()` 只置 MOE，**不要**在里面调 `HAL_TIM_PWM_Start()`。
   后者会把三相 `CCxE/CCxNE` 全置 1，覆盖掉换相表设好的"悬空 / 下桥常通"，等于上下管直通。
2. **换相节拍**：TIM7 挂在 APB1，定时器时钟 84 MHz；`PSC = 84-1` 得 1 MHz，`ARR = 99` 得 10 kHz 中断，
   换相周期以 100 µs 为一格。
3. **死区**：`BDTR.DTG = 0x94`，按 tDTS = 5.95 ns 计算约 1 µs。
4. **互补输出必须两路都使能**：`CCxE=0` + `CCxNE=1`（只开互补输出）时，CHxN 不会稳定驱动引脚，
   实测表现为"上桥能拉到母线、下桥永远不导通"。要让下桥常通，必须 `CCxE=1` + `CCxNE=1` + `CCR=0`，
   靠占空比决定谁导通，死区由 BDTR 自动插入。

### 第一次上电怎么验

1. 不接电机，示波器看 PA8 / PB13：互补方波，死区约 1 µs
2. 万用表量 GVDD ≈ 10 V、nFAULT 为高
3. 接电机，24 V 串 2 A 保险，占空比 10%、周期 20 ms，按中键，听声音看转向
4. 加速时"嗡嗡"声正常；尖叫、抖动、堵转说明换相太快失步，把周期加大

调试观察变量：`g_drv_status`（STATUS1，0 为无故障）、`g_motor_duty`、`g_motor_dir`、`g_motor_run`。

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
