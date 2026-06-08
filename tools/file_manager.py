#!/usr/bin/env python3
"""
Overflow File Manager — Gerenciador de arquivos via Serial
Envia e recebe arquivos do ESP32 sem reflashar o LittleFS.

Uso:
  python file_manager.py COM5 list              — listar arquivos
  python file_manager.py COM5 upload arquivo.txt — enviar arquivo
  python file_manager.py COM5 download wifi.txt  — baixar arquivo
  python file_manager.py COM5 delete arquivo.txt — excluir arquivo
  python file_manager.py COM5 free              — espaço livre
"""

import sys
import os
import time
import serial

BAUD = 115200
TIMEOUT = 12


def wait_response(ser, prefix=">>", timeout=TIMEOUT):
    """Espera uma linha que comece com prefix."""
    start = time.time()
    while time.time() - start < timeout:
        if ser.in_waiting:
            line = ser.readline().decode("utf-8", errors="replace").strip()
            if line.startswith(prefix):
                return line
            elif line:
                # Linhas de debug do ESP32 — mostrar em cinza
                print(f"  [ESP] {line}")
    return None


def cmd_list(ser):
    """Lista arquivos no LittleFS."""
    ser.write(b">>LIST\n")
    ser.flush()

    resp = wait_response(ser, ">>LIST")
    if not resp:
        print("❌ Sem resposta do ESP32")
        return

    print("\n📂 Arquivos no LittleFS:")
    print("─" * 40)

    total = 0
    while True:
        line = ser.readline().decode("utf-8", errors="replace").strip()
        if line == ">>END":
            break
        if line:
            parts = line.split()
            if len(parts) >= 3:
                tipo = "📁" if parts[0] == "D" else "📄"
                nome = parts[1]
                size = int(parts[2])
                total += size
                if size < 1024:
                    print(f"  {tipo} {nome:24s}  {size:>6} B")
                else:
                    print(f"  {tipo} {nome:24s}  {size // 1024:>6} KB")

    print("─" * 40)
    print(f"  Total: {total} bytes ({total // 1024} KB)")
    print()


def cmd_upload(ser, filepath):
    """Envia um arquivo para o ESP32."""
    if not os.path.exists(filepath):
        print(f"❌ Arquivo não encontrado: {filepath}")
        return

    filename = os.path.basename(filepath)
    filesize = os.path.getsize(filepath)

    if len(filename) > 29:
        print(f"❌ Nome muito longo (max 29 chars): {filename}")
        return

    print(f"📤 Enviando: {filename} ({filesize} bytes)")

    # Enviar comando
    cmd = f">>UPLOAD {filename} {filesize}\n"
    ser.write(cmd.encode())
    ser.flush()

    # Esperar READY
    resp = wait_response(ser, ">>READY")
    if not resp:
        print("❌ ESP32 não respondeu READY")
        err = wait_response(ser, ">>ERR", timeout=2)
        if err:
            print(f"  Erro: {err}")
        return

    print("  ✓ ESP32 pronto, enviando dados...")

    # Enviar arquivo em blocos
    with open(filepath, "rb") as f:
        sent = 0
        while sent < filesize:
            chunk = f.read(128)
            if not chunk:
                break
            ser.write(chunk)
            sent += len(chunk)

            # Progresso
            pct = int(sent * 100 / filesize)
            bar = "█" * (pct // 5) + "░" * (20 - pct // 5)
            print(f"\r  [{bar}] {pct}%  ({sent}/{filesize})", end="", flush=True)
            time.sleep(0.04)  # Dar tempo ao ESP32 gravar na flash sem dar overflow

    print()
    ser.flush()

    # Esperar confirmação
    resp = wait_response(ser, ">>")
    if resp and resp.startswith(">>OK"):
        print(f"  ✅ {resp[4:].strip()}")
    elif resp:
        print(f"  ❌ {resp}")
    else:
        print("  ⚠️  Sem confirmação (pode ter funcionado)")


def cmd_download(ser, filename):
    """Baixa um arquivo do ESP32."""
    print(f"📥 Baixando: {filename}")

    ser.write(f">>DOWNLOAD {filename}\n".encode())
    ser.flush()

    # Esperar header
    resp = wait_response(ser, ">>")
    if not resp:
        print("❌ Sem resposta do ESP32")
        return

    if resp.startswith(">>ERR"):
        print(f"  ❌ {resp[5:].strip()}")
        return

    if not resp.startswith(">>FILE"):
        print(f"  ❌ Resposta inesperada: {resp}")
        return

    # Parse header: >>FILE filename size
    parts = resp.split()
    if len(parts) < 3:
        print(f"  ❌ Header inválido: {resp}")
        return

    fsize = int(parts[2])
    print(f"  Tamanho: {fsize} bytes")

    # Receber dados
    data = b""
    start = time.time()
    while len(data) < fsize and time.time() - start < TIMEOUT:
        if ser.in_waiting:
            chunk = ser.read(min(ser.in_waiting, fsize - len(data)))
            data += chunk
            start = time.time()  # Reset timeout

            pct = int(len(data) * 100 / max(fsize, 1))
            bar = "█" * (pct // 5) + "░" * (20 - pct // 5)
            print(f"\r  [{bar}] {pct}%  ({len(data)}/{fsize})", end="", flush=True)
        time.sleep(0.01)

    print()

    # Esperar >>END
    wait_response(ser, ">>END", timeout=3)

    # Salvar
    outpath = os.path.join(".", filename)
    with open(outpath, "wb") as f:
        f.write(data)

    print(f"  ✅ Salvo em: {outpath} ({len(data)} bytes)")


def cmd_delete(ser, filename):
    """Exclui um arquivo do ESP32."""
    print(f"🗑️  Excluindo: {filename}")

    ser.write(f">>DELETE {filename}\n".encode())
    ser.flush()

    resp = wait_response(ser, ">>")
    if resp and "OK" in resp:
        print(f"  ✅ Removido!")
    elif resp:
        print(f"  ❌ {resp}")
    else:
        print("  ❌ Sem resposta")


def cmd_free(ser):
    """Mostra espaço livre."""
    ser.write(b">>FREE\n")
    ser.flush()

    resp = wait_response(ser, ">>FREE")
    if resp:
        parts = resp.replace(">>FREE ", "").split(" / ")
        if len(parts) == 2:
            free = int(parts[0])
            total = int(parts[1])
            used = total - free
            pct = int(used * 100 / max(total, 1))
            print(f"\n💾 Armazenamento LittleFS:")
            print(f"  Usado: {used // 1024} KB ({pct}%)")
            print(f"  Livre: {free // 1024} KB")
            print(f"  Total: {total // 1024} KB")
            bar = "█" * (pct // 5) + "░" * (20 - pct // 5)
            print(f"  [{bar}] {pct}%")
    else:
        print("❌ Sem resposta")


def main():
    if len(sys.argv) < 3:
        print(__doc__)
        sys.exit(1)

    port = sys.argv[1]
    action = sys.argv[2].lower()

    print(f"🔌 Conectando em {port} @ {BAUD} baud...")

    try:
        ser = serial.Serial(port, BAUD, timeout=1)
        time.sleep(0.5)  # Esperar ESP32 resetar (se necessário)

        # Limpar buffer
        ser.reset_input_buffer()
    except serial.SerialException as e:
        print(f"❌ Erro ao abrir {port}: {e}")
        sys.exit(1)

    try:
        if action == "list":
            cmd_list(ser)
        elif action == "upload" and len(sys.argv) >= 4:
            cmd_upload(ser, sys.argv[3])
        elif action == "download" and len(sys.argv) >= 4:
            cmd_download(ser, sys.argv[3])
        elif action == "delete" and len(sys.argv) >= 4:
            cmd_delete(ser, sys.argv[3])
        elif action == "free":
            cmd_free(ser)
        else:
            print(__doc__)
    finally:
        ser.close()
        print("🔌 Desconectado.")


if __name__ == "__main__":
    main()
