#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
===============================================================================
SERVIDOR SIMULADOR LOCALHOST DA ESP32 - BANCADA VIBRATÓRIA OBSAT
Equipe Ad Astra • IFSC Câmpus Florianópolis
===============================================================================
Este servidor hospeda a plataforma web (index.html) em http://localhost:8080
e simula em tempo real todas as rotas da API REST da ESP32-WROOM-32, utilizando
NumPy para sintetizar as leituras triaxiais do acelerômetro ADXL345 (1 kHz).
"""

import json
import math
import os
import time
import urllib.parse
import urllib.request
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path
import numpy as np

BASE_DIR = Path(__file__).resolve().parent
INDEX_FILE = BASE_DIR / "index.html"
CLOUD_MOCK_FILE = BASE_DIR / "cloud_mock_db.json"

PATAMARES_RANDOM = [40, 80, 110, 140, 175, 205, 230]


class BenchSimulator:
    def __init__(self):
        self.state_str = "PRONTA"
        self.running = False
        self.mode = "OBSAT"
        self.target_freq = 230.0
        self.target_time = 60
        self.start_epoch = 0.0
        self.remaining = 60
        self.freq_medida = 0.0
        self.setpoint_hz = 230.0
        self.gx = 0.0
        self.gy = 0.0
        self.gz = 0.0
        self.pwm = 1000
        self.sta_ssid = "IFSC-Academico"
        self.sta_ip = "Desconectado"
        self.webhook_url = ""
        self.joy_enabled = False
        self.wd_enabled = True
        self.wd_fault = False
        self.last_dataset = self._generate_dataset("OBSAT", 230.0, 60)

    def start_test(self, mode: str, freq: float, duration: int):
        self.mode = mode.upper()
        self.target_freq = 230.0 if self.mode == "OBSAT" else float(max(10.0, min(250.0, freq)))
        self.target_time = int(max(3, min(300, duration)))
        self.remaining = self.target_time
        self.start_epoch = time.time()
        self.running = True
        self.wd_fault = False
        self.state_str = "EXECUTANDO"
        self.pwm = 1080

    def trigger_estop(self, sensor_fault: bool = False):
        self.running = False
        self.wd_fault = sensor_fault
        self.state_str = "E-STOP (SENSOR)" if sensor_fault else "E-STOP"
        self.pwm = 1000
        self.freq_medida = 0.0
        self.gx = 0.0
        self.gy = 0.0
        self.gz = 0.0

    def reset_estop(self):
        self.running = False
        self.wd_fault = False
        self.state_str = "PRONTA"
        self.pwm = 1000
        self.freq_medida = 0.0
        self.gx = 0.0
        self.gy = 0.0
        self.gz = 0.0

    def update(self):
        if not self.running:
            return

        elapsed = time.time() - self.start_epoch
        rem = int(math.ceil(self.target_time - elapsed))

        if rem <= 0:
            self.remaining = 0
            self.running = False
            self.state_str = "CONCLUIDO"
            self.pwm = 1000
            self.freq_medida = 0.0
            self.gx = 0.0
            self.gy = 0.0
            self.gz = 0.0
            self.last_dataset = self._generate_dataset(self.mode, self.target_freq, self.target_time)
            return

        self.remaining = rem

        # Cálculo do Setpoint Dinâmico idêntico à FSM do código 04 da ESP32
        if self.mode in ("OBSAT", "FIXA"):
            self.setpoint_hz = self.target_freq
        elif self.mode == "RAMPA":
            t70 = self.target_time * 0.70
            if elapsed <= t70:
                self.setpoint_hz = 20.0 + (self.target_freq - 20.0) * (elapsed / max(0.1, t70))
            else:
                t30 = self.target_time * 0.30
                t_desc = elapsed - t70
                self.setpoint_hz = max(0.0, self.target_freq * (1.0 - (t_desc / max(0.1, t30))))
        elif self.mode == "RANDOM":
            idx = int(elapsed // max(1, self.target_time / 7.0)) % len(PATAMARES_RANDOM)
            self.setpoint_hz = float(PATAMARES_RANDOM[idx])

        # Resposta transitória de 1ª ordem simulando a inércia do motor BLDC
        tau = 0.85
        alpha = 1.0 - math.exp(-elapsed / tau)
        noise_f = float(np.random.normal(0.0, 0.25))
        self.freq_medida = max(0.0, self.setpoint_hz * alpha + noise_f)

        # Relação física aproximada de força centrífuga F = m * w^2 * r (saturada pelas molas)
        ratio_f = self.freq_medida / 230.0
        base_z = 4.52 * (0.35 * ratio_f + 0.65 * (ratio_f ** 1.35))
        self.gz = max(0.02, base_z + float(np.random.normal(0.0, 0.06)))
        self.gx = max(0.01, self.gz * 0.105 + float(np.random.normal(0.0, 0.02)))
        self.gy = max(0.01, self.gz * 0.085 + float(np.random.normal(0.0, 0.02)))
        self.pwm = int(min(1750, max(1080, 1080 + (self.freq_medida / 250.0) * 580)))

    def _generate_dataset(self, mode: str, target_freq: float, duration: int):
        """
        Utiliza NumPy para sintetizar:
        1. O vetor timeSeries consolidado ao longo do ensaio (10 Hz, máx 300 pontos);
        2. A janela bruta de N=1024 amostras a 1000 Hz do acelerômetro ADXL345
           para o cálculo real de FFT no navegador.
        """
        fs = 1000
        N = 1024
        t_fft = np.arange(N, dtype=np.float64) / fs

        ratio_f = target_freq / 230.0
        amp_z = 4.52 * (0.35 * ratio_f + 0.65 * (ratio_f ** 1.35))

        # Sinal físico de 1 kHz: Offset gravidade (1.0g) + Fundamental + 2º e 3º Harmônicos + Ruído Gaussiano
        raw_z = (
            1.0
            + amp_z * np.sin(2.0 * np.pi * target_freq * t_fft)
            + (0.07 * amp_z) * np.sin(2.0 * np.pi * (2.0 * target_freq) * t_fft + 0.6)
            + (0.03 * amp_z) * np.sin(2.0 * np.pi * (3.0 * target_freq) * t_fft + 1.1)
            + np.random.normal(0.0, 0.09, size=N)
        )

        # Série temporal ao longo do ensaio
        num_pts = min(300, max(30, duration * 5))
        t_series = np.linspace(0.0, float(duration), num_pts)
        time_series = []

        for idx, t_val in enumerate(t_series):
            if mode in ("OBSAT", "FIXA"):
                sp = target_freq * (1.0 - math.exp(-t_val / 0.8)) if t_val > 0 else 0.0
            elif mode == "RAMPA":
                t70 = duration * 0.70
                if t_val <= t70:
                    sp = 20.0 + (target_freq - 20.0) * (t_val / max(0.1, t70))
                else:
                    t30 = duration * 0.30
                    sp = max(0.0, target_freq * (1.0 - ((t_val - t70) / max(0.1, t30))))
            else:  # RANDOM
                step_i = int(t_val // max(1.0, duration / 7.0)) % len(PATAMARES_RANDOM)
                sp = float(PATAMARES_RANDOM[step_i])

            f_pt = max(0.0, sp + float(np.random.normal(0.0, 0.3)))
            rf = f_pt / 230.0
            gz_pt = max(0.02, 4.52 * (0.35 * rf + 0.65 * (rf ** 1.35)) + float(np.random.normal(0.0, 0.05)))
            gx_pt = max(0.01, gz_pt * 0.105 + float(np.random.normal(0.0, 0.018)))
            gy_pt = max(0.01, gz_pt * 0.085 + float(np.random.normal(0.0, 0.015)))

            time_series.append({
                "t": round(float(t_val), 1),
                "freq": round(f_pt, 1),
                "gx": round(gx_pt, 2),
                "gy": round(gy_pt, 2),
                "gz": round(gz_pt, 2)
            })

        return {
            "mode": mode,
            "targetFreq": round(target_freq, 1),
            "duration": duration,
            "sampleRate": fs,
            "rawZ": np.round(raw_z, 4).tolist(),
            "timeSeries": time_series
        }


SIM = BenchSimulator()


def load_cloud_mock():
    if CLOUD_MOCK_FILE.exists():
        try:
            return json.loads(CLOUD_MOCK_FILE.read_text(encoding="utf-8"))
        except Exception:
            pass
    default_cloud = [
        {
            "id": "NUVEM-01",
            "timestamp": "15/11/2026, 14:10:00",
            "mode": "OBSAT",
            "targetFreq": 230,
            "freqMedia": 230.0,
            "fftPeakFreq": 230.1,
            "fftPeakAmp": 4.53,
            "gxPico": 0.47,
            "gyPico": 0.39,
            "gzPico": 4.53,
            "gresPico": 4.57,
            "arms": 3.20,
            "duration": 60,
            "operator": "Equipe Ad Astra / IFSC",
            "payload": "CubeSat 1U - Modelo de Engenharia",
            "status": "Aprovado",
            "notes": "Registro sincronizado da planilha compartilhada da equipe.",
            "source": "cloud"
        }
    ]
    CLOUD_MOCK_FILE.write_text(json.dumps(default_cloud, ensure_ascii=False, indent=2), encoding="utf-8")
    return default_cloud


class ESP32MockHandler(BaseHTTPRequestHandler):
    def log_message(self, fmt, *args):
        # Silencia logs repetitivos de polling de /api/telemetria para manter terminal limpo
        if "/api/telemetria" not in (args[0] if args else ""):
            print(f"[ESP32-SIM] {args[0]}")

    def _send_json(self, payload: dict, code: int = 200):
        body = json.dumps(payload, ensure_ascii=False).encode("utf-8")
        self.send_response(code)
        self.send_header("Content-Type", "application/json; charset=utf-8")
        self.send_header("Content-Length", str(len(body)))
        self.send_header("Access-Control-Allow-Origin", "*")
        self.end_headers()
        self.wfile.write(body)

    def do_GET(self):
        parsed = urllib.parse.urlparse(self.path)
        path = parsed.path
        query = urllib.parse.parse_qs(parsed.query)

        SIM.update()

        # Rotas de Captive Portal (Android / iOS / Windows)
        if path in ("/generate_204", "/gen_204", "/hotspot-detect.html", "/connecttest.txt", "/ncsi.txt"):
            self.send_response(302)
            self.send_header("Location", "/")
            self.end_headers()
            return

        if path in ("/", "/index.html"):
            html_bytes = INDEX_FILE.read_bytes()
            self.send_response(200)
            self.send_header("Content-Type", "text/html; charset=utf-8")
            self.send_header("Content-Length", str(len(html_bytes)))
            self.end_headers()
            self.wfile.write(html_bytes)
            return

        if path == "/api/telemetria":
            self._send_json({
                "freq": round(SIM.freq_medida, 1),
                "setpoint": round(SIM.setpoint_hz, 1),
                "gx": round(SIM.gx, 2),
                "gy": round(SIM.gy, 2),
                "gz": round(SIM.gz, 2),
                "pwm": SIM.pwm,
                "remaining": SIM.remaining,
                "targetTime": SIM.target_time,
                "targetFreq": SIM.target_freq,
                "mode": SIM.mode,
                "running": SIM.running,
                "stateStr": SIM.state_str,
                "heap": 274432,
                "staIp": SIM.sta_ip,
                "joyEnabled": SIM.joy_enabled,
                "wdEnabled": SIM.wd_enabled,
                "wdFault": SIM.wd_fault
            })
            return

        if path == "/api/reset":
            SIM.reset_estop()
            self._send_json({"status": "ok", "msg": "Bancada rearmada e pronta para operacao."})
            return

        if path == "/api/hw-config":
            if "joy" in query:
                SIM.joy_enabled = (int(query["joy"][0]) != 0)
            if "wd" in query:
                SIM.wd_enabled = (int(query["wd"][0]) != 0)
            self._send_json({
                "status": "ok",
                "joyEnabled": SIM.joy_enabled,
                "wdEnabled": SIM.wd_enabled
            })
            return

        if path == "/api/start":
            mode = query.get("mode", ["OBSAT"])[0]
            freq = float(query.get("freq", ["230"])[0])
            dur = int(query.get("time", ["60"])[0])
            SIM.start_test(mode, freq, dur)
            self._send_json({
                "status": "ok",
                "msg": f"Ensaio {SIM.mode} iniciado ({SIM.target_freq} Hz / {SIM.target_time}s)"
            })
            return

        if path == "/api/estop":
            SIM.trigger_estop()
            self._send_json({"status": "ok", "msg": "PARADA DE EMERGENCIA ACIONADA (1000 us)"})
            return

        if path == "/api/ensaio-dados":
            self._send_json(SIM.last_dataset)
            return

        if path == "/api/wifi/scan":
            self._send_json({
                "status": "ok",
                "networks": [
                    {"ssid": "IFSC-Academico", "rssi": -52},
                    {"ssid": "Hotspot-AdAstra-5G", "rssi": -41},
                    {"ssid": "Lab-Mecatronica-IFSC", "rssi": -61},
                    {"ssid": "Visitantes-IFSC", "rssi": -73}
                ]
            })
            return

        if path == "/api/cloud/history":
            webhook = query.get("webhookUrl", [""])[0] or SIM.webhook_url
            if webhook and webhook.startswith("https://script.google.com/"):
                try:
                    req = urllib.request.Request(webhook, method="GET")
                    with urllib.request.urlopen(req, timeout=8) as resp:
                        data = json.loads(resp.read().decode("utf-8"))
                        self._send_json(data)
                        return
                except Exception as exc:
                    print(f"[CLOUD-WARN] Falha ao consultar Google Apps Script real: {exc}")

            # Retorna histórico do banco simulado de nuvem
            self._send_json({"status": "ok", "history": load_cloud_mock()})
            return

        self._send_json({"error": "Rota nao encontrada"}, 404)

    def do_POST(self):
        parsed = urllib.parse.urlparse(self.path)
        length = int(self.headers.get("Content-Length", "0"))
        raw_body = self.rfile.read(length).decode("utf-8") if length > 0 else "{}"
        try:
            body = json.loads(raw_body)
        except Exception:
            body = {}

        if parsed.path == "/api/wifi/connect":
            ssid = body.get("ssid", "IFSC-Academico")
            webhook = body.get("webhookUrl", "")
            SIM.sta_ssid = ssid
            SIM.sta_ip = "10.15.24.108"
            if webhook:
                SIM.webhook_url = webhook
            self._send_json({
                "status": "ok",
                "staIp": SIM.sta_ip,
                "msg": f"ESP32 conectada ao Wi-Fi '{ssid}' (IP STA: {SIM.sta_ip})"
            })
            return

        if parsed.path == "/api/cloud/sync":
            webhook = body.get("webhookUrl", "") or SIM.webhook_url
            report = body.get("report", {})

            # Salva sempre no banco local de simulação de nuvem
            cloud_db = load_cloud_mock()
            report["source"] = "cloud"
            cloud_db.insert(0, report)
            CLOUD_MOCK_FILE.write_text(json.dumps(cloud_db, ensure_ascii=False, indent=2), encoding="utf-8")

            # Se houver uma URL real do Google Apps Script, envia via HTTPS POST
            if webhook and webhook.startswith("https://script.google.com/"):
                try:
                    req = urllib.request.Request(
                        webhook,
                        data=json.dumps(report).encode("utf-8"),
                        headers={"Content-Type": "application/json"},
                        method="POST"
                    )
                    with urllib.request.urlopen(req, timeout=8) as resp:
                        _ = resp.read()
                except Exception as exc:
                    print(f"[CLOUD-WARN] Erro ao postar no Google Sheets real: {exc}")

            self._send_json({
                "status": "ok",
                "msg": f"Relatório {report.get('id', '')} sincronizado com a Planilha!"
            })
            return

        self._send_json({"error": "Rota POST invalida"}, 404)


def run_server(port: int = 8080):
    server = ThreadingHTTPServer(("0.0.0.0", port), ESP32MockHandler)
    print("=" * 68)
    print("  SIMULADOR LOCALHOST - PLATAFORMA WEB BANCADA OBSAT (AD ASTRA / IFSC)")
    print(f"  Acesse no navegador: http://localhost:{port}")
    print("=" * 68)
    server.serve_forever()


if __name__ == "__main__":
    port = int(os.environ.get("PORT", "8080"))
    run_server(port)
