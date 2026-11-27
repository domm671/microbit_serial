# micro:bit v2 串口固件

这是一个基于 Zephyr 的 BBC micro:bit v2 固件，通过 USB 串口控制 5×5 LED 点阵、读取 A/B 按键，并提供 Simple_ATE 真机联调协议。

## 串口交互

micro:bit v2 通过 USB 接口芯片把板载 UART0 接到电脑。在 Windows 设备管理器中查看板子对应的 COM 端口，串口设置为 `115200` 波特率、`8N1`、无流控。串口助手选择文本发送，命令是单个 ASCII 字符。固件会忽略回车、换行和未知命令。

| 命令 | 板上行为 |
| --- | --- |
| `1` | 25 个矩阵 LED 全亮 250 ms、全灭 250 ms，持续交替。 |
| `2` | 显示 `1` 并开始新一轮计数。每按一次 A（按键 1）加 1，最多到 `5`。到 `5` 后按 B（按键 2），回传一次 `ok\r\n`，屏幕保持 `5`。 |

计数中收到 `1` 会结束本轮计数并开始闪烁。再次收到 `2` 会从 `1` 重新开始。

## Simple_ATE 真机联调协议 v1

工位发送一个 ASCII 字节，收到应答后再发下一条。应答是表中列出的原始字节，无 CR/LF。板上的 UART0 参数为 115200、8N1、无流控。

| 请求 | 业务逻辑 | 十六进制应答 |
| --- | --- | --- |
| `V` | 读取协议版本 | `5A 56 00 01` |
| `L` | 点阵全亮、全灭交替，每种状态持续 250 ms，并结束原有数字计数模式 | `5A 4C 00` |
| `C` | 停止显示，结束数字计数模式，清零 A、B 按键计数 | `5A 43 00` |
| `A` | 读取 A 键按下次数 | `5A 41 00 nn` |
| `B` | 读取 B 键按下次数 | `5A 42 00 nn` |

`nn` 是 0–255 的无符号整数。按下事件计数，释放不计数，255 次后保持 255。读取后保留计数。上电和 `C` 清零。回车、换行和未知命令无应答。原有 `1`、`2` 仍可用。

ATE 测试时先发 `V` 确认版本。发 `L` 后目视检查点阵，发 `C` 后分别按下并松开 A、B 键一次，再发 `A`、`B`，各应返回 `01`。如果在点阵观察期间中止测试，可发 `C` 熄屏。

## 代码结构

- `src/main.c` 接收串口字节和按键事件，在主线程按队列顺序分发，并提供 UART 发送接口。
- `src/serial_protocol.c` 统一解析交互与 ATE 命令，调用板级操作并编码应答。
- `src/board_actions.c` 管理点阵显示、交互计数和 A、B 按键次数。B 键处理返回本轮计数是否完成，由串口协议模块生成完成应答。

## 构建和烧录

以下步骤使用 Windows PowerShell，目标板为 `bbc_microbit_v2/nrf52833`，工具链为 Zephyr SDK `1.0.1` 的 `arm-zephyr-eabi`。先按 [Zephyr 官方入门指南](https://docs.zephyrproject.org/latest/develop/getting_started/index.html#install-dependencies) 安装 Windows 主机工具。本项目使用 Python 3.12，CMake 最低版本为 3.28.1。

在已有 West 工作区之外新建工作区，拉取指定的 Zephyr 提交并安装依赖。运行完后留在 `microbit-workspace` 目录。

```powershell
New-Item -ItemType Directory microbit-workspace | Out-Null
Set-Location microbit-workspace
python -m venv .venv
$python = Join-Path $PWD '.venv\Scripts\python.exe'
$west = Join-Path $PWD '.venv\Scripts\west.exe'
& $python -m pip install 'west==1.5.0'

git init zephyr
git -C zephyr remote add origin https://github.com/zephyrproject-rtos/zephyr.git
git -C zephyr fetch --depth 1 origin dc577c7239d9d722bdddab64f4f525960851a330
git -C zephyr checkout --detach FETCH_HEAD
& $west init -l zephyr
& $west update
& $west packages pip --install
& $west sdk install --version 1.0.1 --gnu-toolchains arm-zephyr-eabi
```

将固件仓库克隆到工作区内，再从工作区根目录构建。`$sdk` 默认指向当前用户目录下的 SDK。如果 SDK 安装在其他位置，将 `$sdk` 改为实际路径。

```powershell
git clone https://github.com/domm671/microbit_serial.git microbit_serial
$sdk = "$env:USERPROFILE/zephyr-sdk-1.0.1"
& $west build -b bbc_microbit_v2/nrf52833 -d build/microbit_serial microbit_serial -- "-DZEPHYR_SDK_INSTALL_DIR=$sdk"
```

把生成的 `build/microbit_serial/zephyr/zephyr.hex` 复制到 Windows 中名为 `MICROBIT` 的 USB 盘。烧录后板子会自动重启。[micro:bit 官方烧录说明](https://www.microbit.org/get-started/user-guide/transfer-code-to-the-microbit/)

## 串口验收

在工作区使用 pySerial 打开串口，直接键入 `1` 或 `2` 发送。将示例中的 `COM5` 换成设备管理器显示的端口。按 `Ctrl+]` 退出。

```powershell
& .\.venv\Scripts\python.exe -m pip install pyserial
& .\.venv\Scripts\python.exe -m serial.tools.miniterm COM5 115200 --raw
```

1. 发 `1`，确认 25 个 LED 持续同步闪烁。
2. 发 `2`，确认停止闪烁并显示 `1`。此时按 B，串口应无回包。
3. 按 A 四次，确认依次显示 `2`、`3`、`4`、`5`。再按 A，确认仍显示 `5`。
4. 按 B，确认串口收到一行 `ok`。再按 B，确认无额外回包。
5. 再发 `2`，确认重新显示 `1`。
