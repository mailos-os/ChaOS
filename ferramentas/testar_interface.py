#!/usr/bin/env python3
# ============================================================================
# ChaOS / Mailos - Teste automatizado da interface no QEMU
# ----------------------------------------------------------------------------
# Inicia o QEMU sem janela, conecta ao monitor QMP, simula mouse e teclado e
# captura telas em cada etapa. Serve para validar a interface durante o
# desenvolvimento e para gerar imagens na documentação.
#
# Uso: python3 ferramentas/testar_interface.py [--iso CAMINHO] [--saida DIR]
# ============================================================================
import argparse
import json
import os
import shutil
import socket
import subprocess
import sys
import time
from pathlib import Path

RAIZ = Path(__file__).resolve().parent.parent
PREFIXO = RAIZ / ".ferramentas" / "prefixo"
QEMU = PREFIXO / "usr" / "bin" / "qemu-system-x86_64"
DATADIR = PREFIXO / "usr" / "share" / "qemu"


class Qmp:
    def __init__(self, caminho: Path):
        self.s = socket.socket(socket.AF_UNIX, socket.SOCK_STREAM)
        for _ in range(50):
            try:
                self.s.connect(str(caminho))
                break
            except (FileNotFoundError, ConnectionRefusedError):
                time.sleep(0.2)
        else:
            raise RuntimeError("não foi possível conectar ao QMP")
        self.arquivo = self.s.makefile("rwb")
        self._ler()
        self.executar("qmp_capabilities")

    def _ler(self):
        linha = self.arquivo.readline()
        if not linha:
            raise RuntimeError("QMP encerrado")
        return json.loads(linha)

    def enviar(self, comando):
        self.arquivo.write((json.dumps(comando) + "\n").encode())
        self.arquivo.flush()
        return self._ler()

    def executar(self, nome, argumentos=None):
        comando = {"execute": nome}
        if argumentos:
            comando["arguments"] = argumentos
        return self.enviar(comando)

    def monitor(self, linha):
        return self.executar("human-monitor-command", {"command-line": linha})


def teclas_do_texto(texto: str):
    mapa = {" ": "spc", "-": "minus", ".": "dot", "/": "slash", "\n": "ret",
            ":": "shift-semicolon", ">": "shift-dot", "_": "shift-minus"}
    for c in texto:
        if c in mapa:
            yield mapa[c]
        elif c.isupper():
            yield "shift-" + c.lower()
        else:
            yield c


class Sistema:
    def __init__(self, iso: Path, saida: Path):
        self.saida = saida
        self.saida.mkdir(parents=True, exist_ok=True)
        self.socket = Path("/tmp/chaos_qmp.sock")
        if self.socket.exists():
            self.socket.unlink()
        self.serial = self.saida / "serial.txt"
        ambiente = dict(os.environ)
        ambiente["LD_LIBRARY_PATH"] = str(PREFIXO / "usr" / "lib" / "x86_64-linux-gnu")
        self.qemu = subprocess.Popen(
            [str(QEMU), "-L", str(DATADIR), "-m", "256M", "-cdrom", str(iso), "-boot", "d",
             "-display", "none", "-serial", f"file:{self.serial}",
             "-qmp", f"unix:{self.socket},server,nowait", "-no-reboot", "-nic", "none",
             "-rtc", "base=localtime"],
            env=ambiente, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
        time.sleep(5)
        self.qmp = Qmp(self.socket)
        self.contador = 0
        self.escala = 1.0
        self.posicao = [0, 0]
        try:
            self._calibrar()
        except Exception as erro:  # noqa: BLE001
            print(f"  aviso: calibração do mouse falhou ({erro}); usando escala 1")

    # ------------------------------------------------------------------
    # Calibração: mede quantos pixels de tela o cursor anda para cada
    # unidade enviada ao dispositivo, já que o ChaOS aplica sensibilidade.
    # ------------------------------------------------------------------
    def _ler_ppm(self, caminho):
        dados = open(caminho, "rb").read()
        partes = []
        i = 0
        while len(partes) < 4:
            while dados[i:i + 1].isspace():
                i += 1
            if dados[i:i + 1] == b"#":
                while dados[i:i + 1] != b"\n":
                    i += 1
                continue
            inicio = i
            while not dados[i:i + 1].isspace():
                i += 1
            partes.append(dados[inicio:i])
        i += 1
        return int(partes[1]), int(partes[2]), dados[i:]

    def _posicao_cursor(self):
        # O cursor é o maior aglomerado de pixels brancos puros. Os demais
        # brancos (rótulos de ícone, texto) formam aglomerados menores e
        # pegar o mínimo global acabava misturando x de um com y de outro.
        destino = Path("/tmp/chaos_calibracao.ppm")
        for tentativa in range(6):
            if tentativa:
                time.sleep(0.35)  # deixa o redesenho terminar e o cursor aparecer
            self.qmp.monitor(f"screendump {destino}")
            time.sleep(0.4)
            largura, altura, pixels = self._ler_ppm(destino)
            brancos = set()
            posicao = 0
            while True:
                achado = pixels.find(b"\xff\xff\xff", posicao)
                if achado < 0:
                    break
                indice = achado // 3
                brancos.add((indice % largura, indice // largura))
                posicao = achado + 3
            if not brancos:
                continue
            # aglomerados com vizinhança de 3 px; cursor ~12x18, rótulos bem menores
            clusters = []
            vistos = set()
            for p in brancos:
                if p in vistos:
                    continue
                pilha = [p]
                vistos.add(p)
                comp = []
                while pilha:
                    c = pilha.pop()
                    comp.append(c)
                    for dx in (-3, -2, -1, 0, 1, 2, 3):
                        for dy in (-3, -2, -1, 0, 1, 2, 3):
                            q = (c[0] + dx, c[1] + dy)
                            if q in brancos and q not in vistos:
                                vistos.add(q)
                                pilha.append(q)
                clusters.append(comp)
            clusters.sort(key=len, reverse=True)
            # Cursor ~55 px sólidos (8x15). Um quadro capturado entre o
            # apresentar e o redesenho do cursor não o contém e sobra só
            # texto branco (ex.: fragmento 17x1) — nesse caso re-tenta em
            # vez de calibrar com a escala errada.
            for comp in clusters:
                xs = [p[0] for p in comp]
                ys = [p[1] for p in comp]
                larg = max(xs) - min(xs) + 1
                alt = max(ys) - min(ys) + 1
                if len(comp) >= 30 and larg <= 16 and 10 <= alt <= 22:
                    return min(xs), min(ys), largura, altura
        raise RuntimeError("cursor não encontrado na captura")

    def _evento_rel(self, eixo, valor):
        self.qmp.executar("input-send-event", {
            "events": [{"type": "rel", "data": {"axis": eixo, "value": valor}}]})

    def _calibrar(self):
        # Movimentos pequenos (abaixo do limiar de aceleração do kernel) medem
        # a sensibilidade pura; um evento grande ativaria a aceleração e daria
        # uma escala errada para os passos curtos do ir_para.
        passo, voltas = 6, 8
        x0, y0, largura, altura = self._posicao_cursor()
        for _ in range(voltas):
            self._evento_rel("x", passo)
            time.sleep(0.05)
        time.sleep(0.4)
        x1, _, _, _ = self._posicao_cursor()
        if x1 > x0:
            self.escala = (x1 - x0) / float(passo * voltas)
        # volta a mesma distância em unidades de dispositivo
        for _ in range(voltas):
            self._evento_rel("x", -passo)
            time.sleep(0.05)
        time.sleep(0.3)
        self.posicao = [float(x0), float(y0)]
        print(f"  mouse calibrado: escala {self.escala:.2f}x, tela {largura}x{altura}")

    def esperar(self, segundos=0.6):
        time.sleep(segundos)

    def ir_para(self, x, y):
        alvo_x, alvo_y = float(x), float(y)
        # Limiar de contagens do kernel (LIMIAR_ACELERACAO): acima dele a
        # aceleração entra e a escala linear medida na calibração não vale.
        limite = max(1, int(8 * self.escala))
        for _ in range(300):
            erro_x = alvo_x - self.posicao[0]
            erro_y = alvo_y - self.posicao[1]
            if abs(erro_x) <= 1 and abs(erro_y) <= 1:
                break
            if abs(erro_x) > 1:
                passo = max(-limite, min(limite, erro_x))
                dispositivo = int(round(passo / self.escala)) or (1 if passo > 0 else -1)
                self._evento_rel("x", dispositivo)
                self.posicao[0] += dispositivo * self.escala
                time.sleep(0.06)
            if abs(erro_y) > 1:
                passo = max(-limite, min(limite, erro_y))
                dispositivo = int(round(passo / self.escala)) or (1 if passo > 0 else -1)
                self._evento_rel("y", dispositivo)
                self.posicao[1] += dispositivo * self.escala
                time.sleep(0.06)
        self.posicao = [alvo_x, alvo_y]
        time.sleep(0.15)

    def mover(self, dx, dy):
        self.ir_para(self.posicao[0] + dx, self.posicao[1] + dy)

    def clicar(self, x=None, y=None):
        if x is not None:
            self.ir_para(x, y)
        for baixo in (True, False):
            self.qmp.executar("input-send-event", {
                "events": [{"type": "btn", "data": {"down": baixo, "button": "left"}}]})
            time.sleep(0.12)
        time.sleep(0.3)

    def arrastar(self, x1, y1, x2, y2):
        self.ir_para(x1, y1)
        self.qmp.executar("input-send-event", {
            "events": [{"type": "btn", "data": {"down": True, "button": "left"}}]})
        time.sleep(0.15)
        self.mover(x2 - x1, y2 - y1)
        self.qmp.executar("input-send-event", {
            "events": [{"type": "btn", "data": {"down": False, "button": "left"}}]})
        self.posicao = [x2, y2]
        time.sleep(0.3)

    def digitar(self, texto):
        for tecla in teclas_do_texto(texto):
            self.qmp.monitor(f"sendkey {tecla}")
            time.sleep(0.05)
        time.sleep(0.2)

    def capturar(self, nome):
        self.contador += 1
        destino = self.saida / f"{self.contador:02d}_{nome}.ppm"
        time.sleep(0.8)
        self.qmp.monitor(f"screendump {destino}")
        time.sleep(0.4)
        # converte para PNG
        try:
            from PIL import Image
            png = destino.with_suffix(".png")
            Image.open(destino).save(png)
            destino.unlink()
            print(f"  captura: {png.name}")
        except Exception as erro:  # noqa: BLE001
            print(f"  aviso: não converteu {destino}: {erro}")

    def encerrar(self):
        try:
            self.qmp.executar("quit")
        except Exception:  # noqa: BLE001
            pass
        self.qemu.terminate()
        self.qemu.wait(timeout=5)


def cenario(sistema: Sistema):
    sistema.capturar("area_de_trabalho")

    # abre o Arquivos pelo ícone da área de trabalho (i=0: y 58..136)
    sistema.clicar(60, 96)
    sistema.capturar("arquivos_aberto")

    # abre as Configurações pelo ícone da área de trabalho (i=1: y 144..222)
    sistema.clicar(60, 183)
    sistema.capturar("configuracoes")

    # aba Mouse (segunda janela em (290,188): aba Mouse em y 314..348)
    sistema.clicar(400, 333)
    sistema.capturar("configuracoes_mouse")

    # volta para a aba Tela (y 274..308)
    sistema.clicar(400, 293)
    sistema.capturar("configuracoes_tela")


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--iso", default=str(RAIZ / "ChaOS-Mailos-v0.1.iso"))
    parser.add_argument("--saida", default=str(RAIZ / "build" / "capturas"))
    argumentos = parser.parse_args()

    if not QEMU.exists():
        print("QEMU local não encontrado em .ferramentas/prefixo", file=sys.stderr)
        return 1

    sistema = Sistema(Path(argumentos.iso), Path(argumentos.saida))
    try:
        cenario(sistema)
    finally:
        sistema.encerrar()
        print("teste concluído")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
