import os
import sys
import time
import serial
import threading
from textual import events
from textual.app import App, ComposeResult
from textual.widgets import Header, Footer, Label, Input, RichLog
from textual import work

BAUD = 115200

class OverflowTerminal(App):
    CSS = """
    Screen {
        layout: vertical;
        background: #0D001A;
    }
    #dash {
        width: 100%;
        height: 3;
        background: #4A00E0;
        color: #FFFFFF;
        content-align: center middle;
        text-style: bold;
        border-bottom: solid #8E2DE2;
    }
    RichLog {
        height: 1fr;
        border: solid #8E2DE2;
        background: #05000A;
        color: #E2B2FF;
        padding: 0 1;
    }
    Input {
        height: 3;
        border: solid #8E2DE2;
        background: #1A0033;
        color: #FFFFFF;
    }
    Input:focus {
        border: double #D946EF;
    }
    """

    BINDINGS = [
        ("ctrl+c", "quit", "Sair"),
        ("ctrl+l", "clear_log", "Limpar Log"),
    ]

    def __init__(self, port):
        super().__init__()
        self.port = port
        self.ser = None
        self.connected = False
        self.uploading = False
        self.serial_lock = threading.Lock()
        
        # Variáveis para Download Binário
        self.incoming_download_name = "download.bin"
        self.incoming_download_size = 0
        self.incoming_download_buffer = bytearray()
        self.download_timeout_count = 0
        
        # Histórico de comandos
        self.history = []
        self.history_idx = 0

    def compose(self) -> ComposeResult:
        yield Header(show_clock=True)
        yield Label("🔮 Inicializando Overflow OS...", id="dash")
        yield RichLog(id="console", highlight=True, markup=True)
        yield Input(placeholder="Digite um comando (ou arraste um arquivo para Upload) e aperte ENTER...", id="cmd_input")
        yield Footer()

    def on_ready(self) -> None:
        self.dash = self.query_one("#dash", Label)
        self.log_widget = self.query_one("#console", RichLog)
        self.query_one("#cmd_input", Input).focus()
        
        self.log_widget.write(f"[bold #D946EF]🔮 Conectando ao Overflow em {self.port}...[/]")
        self.set_timer(0.2, self.start_system)

    def start_system(self) -> None:
        self.connect_serial()
        self.set_interval(2.0, self.request_sysinfo)

    @work(thread=True)
    def connect_serial(self):
        try:
            self.ser = serial.Serial(self.port, BAUD, timeout=0.1, write_timeout=5.0)
            self.connected = True
            self.call_from_thread(self.log_widget.write, f"[bold #00FFCC]✓ Conectado em {self.port} {BAUD} baud[/]")
            self.serial_reader()
        except Exception as e:
            self.call_from_thread(self.log_widget.write, f"[bold red]❌ Erro ao conectar: {e}[/]")

    def serial_reader(self):
        while self.connected and self.ser and self.ser.is_open:
            try:
                # ── Modo de Download Binário ──
                if self.incoming_download_size > 0:
                    to_read = self.incoming_download_size - len(self.incoming_download_buffer)
                    data = self.ser.read(min(to_read, 4096))
                    if data:
                        self.incoming_download_buffer.extend(data)
                        self.download_timeout_count = 0
                        
                        # Atualiza barra de progresso a cada 0.5s pra não travar a UI
                        now = time.time()
                        if now - getattr(self, "last_progress_time", 0) > 0.5:
                            self.last_progress_time = now
                            pct = int(len(self.incoming_download_buffer) * 100 / self.incoming_download_size)
                            self.call_from_thread(self.log_widget.write, f"[dim #00FFCC]  Baixando... {pct}% ({len(self.incoming_download_buffer)}/{self.incoming_download_size})[/]")
                    else:
                        self.download_timeout_count += 1
                            
                    if len(self.incoming_download_buffer) >= self.incoming_download_size or self.download_timeout_count > 15:
                        if self.download_timeout_count > 15:
                            self.call_from_thread(self.log_widget.write, f"[bold yellow]⚠️ Download finalizado por timeout. Podem faltar bytes! ({len(self.incoming_download_buffer)}/{self.incoming_download_size})[/]")
                            
                        # Vamos salvar direto na ÁREA DE TRABALHO (Desktop) para ser impossível de perder
                        desktop_folder = os.path.join(os.path.expanduser("~"), "Downloads")
                        filepath = os.path.join(desktop_folder, self.incoming_download_name)
                        try:
                            with open(filepath, "wb") as f:
                                f.write(self.incoming_download_buffer)
                            self.call_from_thread(self.log_widget.write, f"\n[bold #D946EF]🚀 Download Concluído! Arquivo salvo em Downloads\n")
                        except Exception as e:
                            self.call_from_thread(self.log_widget.write, f"[bold red]❌ Erro FATAL ao salvar o arquivo: {e}[/]")
                        
                        # Resetar estado
                        self.incoming_download_size = 0
                        self.incoming_download_buffer = bytearray()
                        self.download_timeout_count = 0
                        self.uploading = False # Libera o SYSINFO
                        
                        # Tentar ler e descartar o texto residual `\n>>END\r\n`
                        time.sleep(0.1)
                        if self.ser.in_waiting > 0:
                            self.ser.read(self.ser.in_waiting)
                    continue

                # ── Modo Leitura de Texto ──
                raw_line = self.ser.readline()
                if not raw_line:
                    continue
                    
                try:
                    line = raw_line.decode("utf-8").strip()
                except UnicodeDecodeError:
                    continue # Ignora pedaços de lixo binário que escaparem

                if not line:
                    continue

                if line.startswith(">>FILE "):
                    parts = line.split()
                    if len(parts) >= 3:
                        self.incoming_download_name = os.path.basename(parts[1])
                        self.incoming_download_size = int(parts[2])
                        self.incoming_download_buffer = bytearray()
                        self.call_from_thread(self.log_widget.write, f"[bold #00FFCC]Iniciando recepção binária de {self.incoming_download_size} bytes...[/]")
                    continue

                if line.startswith(">>SYSINFO"):
                    parts = line.split()
                    if len(parts) >= 6:
                        free_ram = int(parts[1])
                        uptime = int(parts[2])
                        wifi = int(parts[3])
                        free_fs = int(parts[4])
                        total_fs = int(parts[5])
                        
                        status_text = f" Overflow OS | RAM: {free_ram//1024}KB | Uptime: {uptime}s | WiFi: {'ON' if wifi else 'OFF'}"
                        self.call_from_thread(self.dash.update, status_text)
                elif line.startswith(">>"):
                    self.call_from_thread(self.log_widget.write, f"[bold #D946EF]OVERFLOW>[/] [#00FFCC]{line}[/]")
                else:
                    self.call_from_thread(self.log_widget.write, f"[dim #E2B2FF]{line}[/]")
            except Exception:
                pass
            time.sleep(0.01)

    def request_sysinfo(self):
        if self.connected and self.ser and not self.uploading:
            with self.serial_lock:
                try:
                    self.ser.write(b">>SYSINFO\n")
                except Exception:
                    pass

    async def on_paste(self, event: events.Paste) -> None:
        text = event.text.strip('\'" \n\r')
        if text.startswith("& "):
            text = text[2:].strip('\'" ')
            
        if os.path.exists(text) and os.path.isfile(text):
            self.log_widget.write(f"\n[bold #D946EF]SISTEMA>[/] [bold #00FFCC]Arquivo colado detectado! Iniciando Upload Automático:[/]\n{text}")
            inp = self.query_one("#cmd_input", Input)
            inp.value = ""
            self.upload_file(text)
            event.prevent_default()

    async def on_input_submitted(self, event: Input.Submitted) -> None:
        raw_cmd = event.value.strip()
        inp = self.query_one("#cmd_input", Input)
        inp.value = ""
        
        if not raw_cmd: return
        
        # Salva no histórico
        if not self.history or self.history[-1] != raw_cmd:
            self.history.append(raw_cmd)
        self.history_idx = len(self.history)
            
        # Limpeza blindada para caminhos
        cmd = raw_cmd
        if cmd.lower().startswith("upload "): cmd = cmd[7:].strip()
        elif cmd.lower().startswith("share "): cmd = cmd[6:].strip()
        
        if cmd.startswith("& "):
            cmd = cmd[2:].strip()
            
        # Limpa todas as aspas possíveis do início e do fim
        cmd = cmd.strip('\'" ')
            
        if os.path.exists(cmd) and os.path.isfile(cmd):
            self.log_widget.write(f"\n[bold #D946EF]SISTEMA>[/] [bold #00FFCC]Iniciando Upload:[/]\n{cmd}")
            self.upload_file(cmd)
            return

        # Diagnóstico caso o Windows rejeite o caminho colado
        if ("\\" in cmd or "/" in cmd) and ":" in cmd:
            if not os.path.exists(cmd):
                self.log_widget.write(f"\n[bold red]SISTEMA> Aviso: O caminho colado não foi encontrado pelo Windows no seu PC:\n'{cmd}'[/]")

        if cmd.lower() == "clear":
            self.log_widget.clear()
            return
            
        if self.connected and self.ser:
            self.log_widget.write(f"\n[bold #D946EF]PC>[/] {raw_cmd}")
            
            # Deixar apenas o comando em maiúsculo, preservando os argumentos
            parts = raw_cmd.split(maxsplit=1)
            cmd_word = parts[0].upper()
            args = parts[1] if len(parts) > 1 else ""
            final_cmd = f">>{cmd_word} {args}".strip()
            
            # Trava o poller de SYSINFO se for iniciar um Download
            if cmd_word == "DOWNLOAD" and args:
                self.incoming_download_name = os.path.basename(args.strip())
                self.uploading = True # Usado também para pausar sysinfo no download
            
            with self.serial_lock:
                self.ser.write(f"{final_cmd}\n".encode())

    def on_key(self, event) -> None:
        if event.key == "up":
            if self.history and self.history_idx > 0:
                self.history_idx -= 1
                inp = self.query_one("#cmd_input", Input)
                inp.value = self.history[self.history_idx]
                inp.cursor_position = len(inp.value)
        elif event.key == "down":
            if self.history and self.history_idx < len(self.history) - 1:
                self.history_idx += 1
                inp = self.query_one("#cmd_input", Input)
                inp.value = self.history[self.history_idx]
                inp.cursor_position = len(inp.value)
            elif self.history_idx == len(self.history) - 1:
                self.history_idx += 1
                inp = self.query_one("#cmd_input", Input)
                inp.value = ""

    @work(thread=True)
    def upload_file(self, filepath):
        if not self.ser: return
        filename = os.path.basename(filepath)
        filesize = os.path.getsize(filepath)
        
        if len(filename) > 29:
            self.call_from_thread(self.log_widget.write, f"[bold red]❌ Nome muito longo (max 29 chars): {filename}[/]")
            return
            
        self.call_from_thread(self.log_widget.write, f"[#00FFCC]Preparando {filename} ({filesize} bytes)...[/]")
        
        self.uploading = True
        with self.serial_lock:
            self.ser.write(f">>UPLOAD {filename} {filesize}\n".encode())
            self.ser.flush()
        time.sleep(0.5)
        
        try:
            with open(filepath, "rb") as f:
                sent = 0
                while sent < filesize:
                    chunk = f.read(128)
                    if not chunk: break
                    
                    with self.serial_lock:
                        self.ser.write(chunk)
                    
                    sent += len(chunk)
                    time.sleep(0.04)
                    
                    if sent % (128 * 20) == 0 or sent == filesize:
                        pct = int(sent * 100 / filesize)
                        self.call_from_thread(self.log_widget.write, f"[dim #00FFCC]  Enviando... {pct}% ({sent}/{filesize})[/]")
                        
            self.call_from_thread(self.log_widget.write, f"[bold #D946EF]🚀 Upload de {filename} finalizado![/]")
        except Exception as e:
            self.call_from_thread(self.log_widget.write, f"[bold red]❌ Erro de upload: {e}[/]")
        finally:
            self.uploading = False

    def action_clear_log(self):
        self.log_widget.clear()

if __name__ == "__main__":
    if len(sys.argv) < 2:
        print("Uso: python overflow_terminal.py COMx")
        sys.exit(1)
    app = OverflowTerminal(sys.argv[1])
    app.run()
