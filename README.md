# OVERFLOW v0.1 — Cyberdeck ESP32

> *"Break the limits."*

Sistema operacional embarcado para **TTGO T-Display** (Tenstar ESP32 + ST7789 1.14") com estética cyberpunk. Firmware 100% dedicado ao hardware físico.

---

## 📋 Hardware

### TTGO T-Display (Tenstar ESP32)

| Componente | Especificação |
|------------|--------------|
| **CPU** | ESP32 Xtensa Dual-Core LX6 @ 240 MHz |
| **Flash** | 16 MB |
| **SRAM** | 520 KB |
| **Display** | ST7789 IPS 1.14" — 135×240 px (SPI) |
| **Conectividade** | Wi-Fi 802.11 b/g/n + BT 4.2 BR/EDR + BLE |
| **USB** | USB Tipo-C (CH9102F / CP2104) |
| **Bateria** | Conector JST 1.25mm para LiPo 3.7V |

### Pinout utilizado

| Função | GPIO |
|--------|------|
| Display Backlight | 4 |
| Display CS | 5 |
| Display DC | 16 |
| Display RST | 23 |
| Display SCLK | 18 |
| Display MOSI | 19 |
| Botão direito (navegar) | 35 |
| Botão esquerdo (ação/voltar) | 0 |

---

## ✨ Features

| Feature | Status | Descrição |
|---------|--------|-----------|
| 🎨 UI Cyberpunk | ✅ | Paleta neon rosa/ciano, fontes cyberpunk, animações |
| 📱 Menu Launcher | ✅ | Menu com ícones, scroll, glow effects |
| 📡 WiFi Scanner | ✅ | Varredura real de redes |
| 📡 WiFi Monitor | ✅ | Hex dump visual estilo hacker |
| 🔵 BT Scanner | ✅ | Scanner Bluetooth Low Energy |
| 💻 System Info | ✅ | Dashboard: CPU, RAM, Flash, Uptime |
| 📂 File Explorer | ✅ | Explorador LittleFS |
| 🖥️ Terminal | ✅ | Console de comandos estilo hacker |
| ⚡ Animação Boot | ✅ | Animação procedural cyberpunk |
| ⚙️ Configurações | ✅ | Info do sistema, features on/off |
| 💤 Suspender | ✅ | Deep sleep com wake-on-button |
| 🌐 Web Server | 🔧 | Dashboard web cyberpunk (desab.) |
| 📲 OTA Update | 🔧 | Atualização Over-The-Air (desab.) |
| 📡 BLE UART | 🔧 | Serial Bluetooth virtual (desab.) |
| ✨ Efeito Glitch | ✅ | Efeito glitch cyberpunk |


---

## 📦 Instalação

### Pré-requisitos
- [PlatformIO](https://platformio.org/) (extensão VS Code recomendada)


1. **Compilar e fazer upload:**
   ```bash
   # Build + upload
   pio run -t upload

   # Upload do filesystem LittleFS (opcional)
   pio run -t uploadfs

   # Monitor serial
   pio device monitor
   ```

---

## 🗂️ Estrutura de Arquivos

```
src/
├── Overflow.ino    # Ponto de entrada (setup + loop)
├── setup.h               # ⭐ CONFIGURAÇÃO CENTRAL
├── config.h              # Tipos, cores, layout derivados
├── overflow_fonts.h      # Fontes cyberpunk (Adafruit GFX)
│
├── ui.h                  # Engine de UI (widgets, transições)
├── menu.h                # Menu principal com ícones
├── animacao.h            # Animação de boot procedural
│
├── wifi_tools.h          # WiFi Scanner + Monitor
├── bt_tools.h            # Bluetooth Scanner
├── sys_info.h            # Dashboard de sistema
├── file_explorer.h       # Explorador de arquivos
├── terminal.h            # Terminal de comandos
├── telas.h               # Config + telas auxiliares
│
├── power.h               # Suspend / Deep Sleep
├── overflow_fs.h         # Gerenciador LittleFS
├── overflow_net.h        # Web Server + OTA (opcional)
├── overflow_ble_uart.h   # BLE UART (opcional)
│
└── sys.h                 # Frames de animação GIF (PROGMEM, opcional)
```

---

## 🎨 Paleta de Cores

| Cor | Hex | RGB565 | Uso |
|-----|-----|--------|-----|
| Rosa Neon | `#EF13F2` | `0xE89E` | Cor principal Overflow |
| Ciano Neon | `#00FFFF` | `0x07FF` | Destaques, info |
| Verde Neon | `#05F258` | `0x07CB` | WiFi, sucesso, terminal |
| Azul Neon | `#0511F2` | `0x009E` | Monitor, separadores |
| Roxo Neon | `#A000FF` | `0xA01F` | Bluetooth |
| Amarelo Neon | `#F2E30F` | `0xF701` | Arquivos, config |
| Roxo Overflow | `#9B59BF` | `0x9B5F` | Tema principal |
| Preto | `#000000` | `0x0000` | Fundo |
| Branco | `#FFFFFF` | `0xFFFF` | Texto |

---

## 🖥️ Terminal — Comandos

| Comando | Descrição |
|---------|-----------|
| `help` | Lista todos os comandos |
| `sysinfo` | Informações do sistema |
| `scan wifi` | Escanear redes WiFi |
| `scan bt` | Escanear Bluetooth |
| `ls` | Listar arquivos do LittleFS |
| `uptime` | Tempo desde o boot |
| `heap` | Memória RAM disponível |
| `clear` | Limpar terminal |
| `reboot` | Reiniciar ESP32 |
| `suspend` | Entrar em deep sleep |
| `whoami` | 😏 |

O terminal recebe input via **Serial** (115200 baud) ou **BLE UART** (quando habilitado).

---

## 📄 Licença

Este projeto é open-source. Use, modifique e distribua livremente.

---

<p align="center">
  <strong>OVERFLOW v0.1</strong> // Break the limits<br>
  <em>Cyberdeck ESP32 Project</em>
</p>
