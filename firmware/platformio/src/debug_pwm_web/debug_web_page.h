#ifndef DEBUG_WEB_PAGE_H
#define DEBUG_WEB_PAGE_H

#include <Arduino.h>

const char DEBUG_INDEX_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="pt-BR" data-theme="dark">
<head>
  <meta charset="UTF-8">
  <meta name="viewport" content="width=device-width, initial-scale=1.0, maximum-scale=1.0, user-scalable=no">
  <title>AD ASTRA • Debug PWM Malha Aberta (OBSAT / IFSC)</title>
  <style>
    :root[data-theme="dark"] {
      --bg-base: #04142C;
      --bg-gradient: radial-gradient(circle at 80% 10%, #0D2D5E 0%, #04142C 65%);
      --bg-surface: #0A2144;
      --bg-surface-alt: #071936;
      --bg-sidebar: #030E21;
      --bg-header: rgba(3, 14, 33, 0.92);
      --bg-input: #05152E;
      --bg-canvas: #041126;
      --border: #1A3A6E;
      --border-highlight: #28559A;
      --text: #F8FAFC;
      --text-muted: #94A8C6;
      --primary: #1E88E5;
      --primary-bright: #42A5F5;
      --adastra-red: #D92323;
      --adastra-blue: #1D63B8;
      --adastra-sky: #7BB4E3;
      --ifsc-green: #32A041;
      --ifsc-green-bg: rgba(50, 160, 65, 0.16);
      --warning: #F59E0B;
      --warning-bg: rgba(245, 158, 11, 0.16);
      --danger: #D92323;
      --danger-bg: rgba(217, 35, 35, 0.18);
      --shadow: 0 8px 24px rgba(0, 0, 0, 0.35);
      --grid-line: #152E57;
      --sidebar-width: 248px;
    }

    :root[data-theme="light"] {
      --bg-base: #F0F4F9;
      --bg-gradient: linear-gradient(145deg, #F4F7FB 0%, #E6EEF8 100%);
      --bg-surface: #FFFFFF;
      --bg-surface-alt: #F7FAFC;
      --bg-sidebar: #082352;
      --bg-header: rgba(255, 255, 255, 0.94);
      --bg-input: #F8FAFC;
      --bg-canvas: #F8FAFD;
      --border: #D0DCEB;
      --border-highlight: #0C3C88;
      --text: #04142C;
      --text-muted: #4A607A;
      --primary: #0C3C88;
      --primary-bright: #1D63B8;
      --adastra-red: #D92323;
      --adastra-blue: #1D63B8;
      --adastra-sky: #7BB4E3;
      --ifsc-green: #288A36;
      --ifsc-green-bg: rgba(40, 138, 54, 0.14);
      --warning: #D97706;
      --warning-bg: rgba(217, 119, 6, 0.14);
      --danger: #C8191E;
      --danger-bg: rgba(200, 25, 30, 0.12);
      --shadow: 0 6px 18px rgba(12, 60, 136, 0.08);
      --grid-line: #DCE5F2;
      --sidebar-width: 248px;
    }

    * { box-sizing: border-box; margin: 0; padding: 0; font-family: 'Segoe UI', system-ui, -apple-system, Roboto, sans-serif; }

    body {
      background: var(--bg-base);
      background-image: var(--bg-gradient);
      color: var(--text);
      display: flex;
      min-height: 100vh;
      overflow-x: hidden;
      transition: background 0.25s ease, color 0.25s ease;
    }

    .font-adastra {
      font-family: 'Orbitron', 'Montserrat', 'Segoe UI', sans-serif;
      text-transform: uppercase;
      letter-spacing: 0.14em;
      font-weight: 800;
    }

    .tricolor-bar { height: 3px; width: 100%; display: flex; }
    .tricolor-bar .seg-red { flex: 1; background: var(--adastra-red); }
    .tricolor-bar .seg-blue { flex: 1; background: var(--adastra-blue); }
    .tricolor-bar .seg-sky { flex: 1; background: var(--adastra-sky); }

    /* Sidebar */
    .sidebar {
      width: var(--sidebar-width);
      background: var(--bg-sidebar);
      color: #F8FAFC;
      border-right: 1px solid rgba(255, 255, 255, 0.08);
      display: flex;
      flex-direction: column;
      position: fixed;
      top: 0; bottom: 0; left: 0;
      z-index: 1000;
      transition: transform 0.28s cubic-bezier(0.4, 0, 0.2, 1);
      box-shadow: 4px 0 20px rgba(0, 0, 0, 0.28);
    }

    .sidebar-header {
      padding: 16px 18px;
      border-bottom: 1px solid rgba(255, 255, 255, 0.08);
      display: flex;
      align-items: center;
      gap: 12px;
    }

    .logo-adastra-wrap {
      width: 44px; height: 44px;
      border-radius: 10px;
      background: #F0F4F8;
      border: 1px solid #D8E2EE;
      display: flex; align-items: center; justify-content: center;
      padding: 4px; flex-shrink: 0;
    }
    .logo-adastra-wrap img { width: 100%; height: 100%; object-fit: contain; }

    .brand-title { font-size: 1rem; color: #FFF; line-height: 1.2; }
    .brand-sub { font-size: 0.68rem; color: var(--adastra-sky); font-weight: 600; letter-spacing: 0.04em; margin-top: 2px; }

    .nav-list {
      list-style: none;
      padding: 16px 12px;
      display: flex;
      flex-direction: column;
      gap: 5px;
      flex-grow: 1;
    }

    .nav-item {
      display: flex; align-items: center; justify-content: space-between;
      padding: 11px 14px;
      border-radius: 7px;
      color: #B6C8E2;
      cursor: pointer;
      font-size: 0.9rem;
      font-weight: 500;
      transition: all 0.18s ease;
      border: 1px solid transparent;
      user-select: none;
    }
    .nav-item:hover { background: rgba(255,255,255,0.06); color: #FFF; }
    .nav-item.active {
      background: rgba(29, 99, 184, 0.28);
      color: #FFF;
      border-color: rgba(123, 180, 227, 0.28);
      border-left: 3px solid var(--adastra-red);
      font-weight: 600;
    }

    .nav-badge {
      font-size: 0.68rem;
      padding: 2px 7px;
      border-radius: 99px;
      background: rgba(50, 160, 65, 0.24);
      color: #7EE08A;
      font-weight: 700;
    }

    .sidebar-footer {
      padding: 14px 16px;
      border-top: 1px solid rgba(255, 255, 255, 0.08);
      background: rgba(0, 0, 0, 0.18);
      font-size: 0.74rem;
      color: #B6C8E2;
    }
    .status-row { display: flex; align-items: center; justify-content: space-between; margin-bottom: 4px; }
    .status-row:last-child { margin-bottom: 0; }
    .status-dot { display: inline-block; width: 8px; height: 8px; border-radius: 50%; background: #32A041; margin-right: 6px; }

    /* Main layout */
    .main-wrapper {
      margin-left: var(--sidebar-width);
      flex-grow: 1;
      display: flex;
      flex-direction: column;
      min-height: 100vh;
      width: calc(100% - var(--sidebar-width));
    }

    .top-header {
      background: var(--bg-header);
      backdrop-filter: blur(10px);
      border-bottom: 1px solid var(--border);
      padding: 12px 22px;
      display: flex;
      align-items: center;
      justify-content: space-between;
      position: sticky;
      top: 0;
      z-index: 500;
      gap: 12px;
    }

    .mobile-menu-btn {
      display: none;
      background: var(--bg-surface);
      border: 1px solid var(--border);
      border-radius: 7px;
      color: var(--text);
      width: 38px; height: 38px;
      align-items: center; justify-content: center;
      cursor: pointer;
    }

    .header-actions { display: flex; align-items: center; gap: 14px; }
    .header-ifsc-logo { height: 28px; width: auto; object-fit: contain; display: block; }

    .btn-theme {
      width: 38px; height: 38px;
      border-radius: 8px;
      background: #0B254E;
      border: 1px solid rgba(255, 255, 255, 0.18);
      color: #FFF;
      cursor: pointer;
      display: inline-flex; align-items: center; justify-content: center;
    }
    :root[data-theme="light"] .btn-theme { background: #0C3C88; border-color: #082352; }
    .btn-theme svg { width: 18px; height: 18px; stroke: #FFF; fill: none; stroke-width: 2; }

    .content-container {
      padding: 20px 22px 36px;
      max-width: 1180px;
      margin: 0 auto;
      width: 100%;
    }

    /* Cards & KPIs */
    .grid-kpi {
      display: grid;
      grid-template-columns: repeat(auto-fit, minmax(200px, 1fr));
      gap: 14px;
      margin-bottom: 18px;
    }

    .card {
      background: var(--bg-surface);
      border: 1px solid var(--border);
      border-radius: 10px;
      padding: 18px;
      box-shadow: var(--shadow);
      margin-bottom: 18px;
      position: relative;
      overflow: hidden;
    }

    .card-accent-top::before {
      content: '';
      position: absolute;
      top: 0; left: 0; right: 0;
      height: 3px;
      background: linear-gradient(90deg, var(--adastra-red) 0%, var(--adastra-blue) 50%, var(--adastra-sky) 100%);
    }

    .card-title {
      font-size: 0.98rem;
      font-weight: 700;
      color: var(--text);
      margin-bottom: 12px;
      display: flex;
      align-items: center;
      justify-content: space-between;
      flex-wrap: wrap;
      gap: 8px;
    }

    .kpi-title {
      font-size: 0.72rem;
      color: var(--text-muted);
      text-transform: uppercase;
      letter-spacing: 0.06em;
      font-weight: 700;
      margin-bottom: 5px;
    }

    .kpi-val {
      font-size: 1.75rem;
      font-weight: 800;
      color: var(--primary-bright);
      line-height: 1.15;
      font-variant-numeric: tabular-nums;
    }
    :root[data-theme="light"] .kpi-val { color: var(--primary); }

    .kpi-sub { font-size: 0.75rem; color: var(--text-muted); margin-top: 5px; }

    /* Alerts */
    .alert-banner {
      display: none;
      padding: 12px 16px;
      border-radius: 8px;
      margin-bottom: 16px;
      font-size: 0.85rem;
      font-weight: 600;
      border: 1px solid transparent;
    }
    .alert-danger { background: var(--danger-bg); border-color: var(--danger); color: var(--text); }
    .alert-success { background: var(--ifsc-green-bg); border-color: var(--ifsc-green); color: var(--text); }

    /* Buttons */
    .btn {
      padding: 10px 16px;
      border-radius: 7px;
      font-size: 0.85rem;
      font-weight: 600;
      cursor: pointer;
      border: 1px solid transparent;
      display: inline-flex; align-items: center; justify-content: center;
      gap: 7px;
      transition: all 0.16s ease;
      user-select: none;
      text-decoration: none;
    }
    .btn:active:not(:disabled) { transform: scale(0.98); }
    .btn:disabled { opacity: 0.45; cursor: not-allowed; }
    .btn-primary { background: var(--adastra-blue); color: #FFF; }
    .btn-primary:hover:not(:disabled) { background: #15529C; }
    .btn-ifsc { background: var(--ifsc-green); color: #FFF; }
    .btn-ifsc:hover:not(:disabled) { filter: brightness(1.08); }
    .btn-warning { background: var(--warning); color: #0B1324; }
    .btn-outline { background: var(--bg-surface-alt); border-color: var(--border); color: var(--text); }
    .btn-outline:hover:not(:disabled) { border-color: var(--primary-bright); }

    .btn-estop {
      background: #C8191E;
      color: #FFF;
      font-size: 0.96rem;
      font-weight: 800;
      padding: 14px 24px;
      border-radius: 8px;
      border: 1px solid #EF4444;
      cursor: pointer;
      letter-spacing: 0.04em;
      text-transform: uppercase;
      width: 100%;
      transition: background 0.15s ease;
    }
    .btn-estop:hover { background: #A81217; }

    /* PWM Controls */
    .pwm-readout-bar {
      display: flex;
      align-items: baseline;
      justify-content: space-between;
      flex-wrap: wrap;
      gap: 10px;
      margin-bottom: 10px;
    }
    .pwm-big {
      font-size: 2.1rem;
      font-weight: 800;
      font-family: 'Courier New', Consolas, monospace;
      color: var(--text);
    }

    input[type="range"] {
      -webkit-appearance: none;
      width: 100%;
      height: 12px;
      border-radius: 99px;
      background: var(--bg-input);
      border: 1px solid var(--border);
      outline: none;
      margin: 8px 0 16px;
    }
    input[type="range"]::-webkit-slider-thumb {
      -webkit-appearance: none;
      width: 28px;
      height: 28px;
      border-radius: 50%;
      background: var(--primary-bright);
      border: 3px solid #FFF;
      cursor: pointer;
      box-shadow: 0 2px 8px rgba(0,0,0,0.4);
    }

    .step-grid {
      display: grid;
      grid-template-columns: repeat(8, 1fr);
      gap: 8px;
      margin-bottom: 14px;
    }
    .btn-step {
      padding: 10px 4px;
      font-size: 0.82rem;
      font-weight: 700;
      background: var(--bg-surface-alt);
      border: 1px solid var(--border);
      color: var(--text);
      border-radius: 7px;
      cursor: pointer;
    }
    .btn-step:hover { border-color: var(--primary-bright); background: rgba(30, 136, 229, 0.15); }
    .btn-step.neg { border-color: rgba(217, 35, 35, 0.45); }
    .btn-step.pos { border-color: rgba(50, 160, 65, 0.45); }

    .preset-row {
      display: flex;
      flex-wrap: wrap;
      gap: 8px;
      margin-bottom: 14px;
    }
    .btn-preset {
      padding: 7px 12px;
      font-size: 0.78rem;
      font-weight: 600;
      background: var(--bg-input);
      border: 1px solid var(--border);
      color: var(--text-muted);
      border-radius: 6px;
      cursor: pointer;
    }
    .btn-preset:hover { color: var(--text); border-color: var(--primary-bright); }

    .direct-input-row {
      display: flex;
      flex-wrap: wrap;
      gap: 10px;
      align-items: flex-end;
      margin-bottom: 16px;
    }
    .input-group { flex: 1; min-width: 140px; }
    label { display: block; font-size: 0.76rem; font-weight: 600; color: var(--text-muted); margin-bottom: 5px; }
    input[type="number"], input[type="text"], input[type="password"], select {
      width: 100%;
      background: var(--bg-input);
      border: 1px solid var(--border);
      border-radius: 7px;
      padding: 9px 12px;
      color: var(--text);
      font-size: 0.88rem;
      outline: none;
    }
    input:focus, select:focus { border-color: var(--primary-bright); }

    /* Recording pulse indicator */
    .rec-pill {
      display: inline-flex; align-items: center; gap: 7px;
      padding: 4px 11px; border-radius: 99px;
      font-size: 0.74rem; font-weight: 700; text-transform: uppercase;
      background: var(--bg-surface-alt); border: 1px solid var(--border); color: var(--text-muted);
    }
    .rec-pill.active {
      background: var(--danger-bg); border-color: var(--danger); color: #FCA5A5;
    }
    .rec-dot { width: 8px; height: 8px; border-radius: 50%; background: var(--text-muted); }
    .rec-pill.active .rec-dot { background: #EF4444; animation: blink 1s infinite; }
    @keyframes blink { 0%,100% { opacity: 1; } 50% { opacity: 0.25; } }

    /* Charts & Tables */
    .chart-tabs { display: flex; flex-wrap: wrap; gap: 8px; margin-bottom: 12px; }
    .chart-tab-btn {
      padding: 8px 14px; border-radius: 7px; font-size: 0.82rem; font-weight: 600;
      background: var(--bg-surface-alt); border: 1px solid var(--border); color: var(--text-muted);
      cursor: pointer;
    }
    .chart-tab-btn.active { background: var(--adastra-blue); border-color: var(--primary-bright); color: #FFF; }

    .chart-options {
      display: flex; flex-wrap: wrap; gap: 16px; align-items: center;
      font-size: 0.8rem; color: var(--text-muted); margin-bottom: 10px;
    }
    .chart-options label { display: inline-flex; align-items: center; gap: 6px; margin: 0; cursor: pointer; font-weight: 500; }
    .chart-options input[type="checkbox"] { width: auto; }

    .chart-wrap {
      width: 100%;
      background: var(--bg-canvas);
      border: 1px solid var(--border);
      border-radius: 8px;
      padding: 8px;
    }
    .chart-canvas { width: 100%; height: 340px; display: block; }

    .table-wrap { overflow-x: auto; margin-top: 10px; }
    table { width: 100%; border-collapse: collapse; font-size: 0.83rem; }
    th, td { border: 1px solid var(--border); padding: 8px 10px; text-align: left; white-space: nowrap; }
    th { background: var(--bg-surface-alt); color: var(--text); font-weight: 700; }

    .tab-section { display: none; }
    .tab-section.active { display: block; }

    .toast-box {
      position: fixed;
      bottom: 20px; right: 20px;
      background: #082352;
      color: #FFF;
      border-left: 4px solid var(--ifsc-green);
      padding: 12px 16px;
      border-radius: 8px;
      box-shadow: 0 10px 25px rgba(0,0,0,0.45);
      font-size: 0.84rem;
      font-weight: 600;
      z-index: 2000;
      display: none;
      max-width: 340px;
    }

    .backdrop {
      display: none;
      position: fixed; inset: 0;
      background: rgba(0,0,0,0.65);
      z-index: 900;
    }

    @media (max-width: 900px) {
      .sidebar { transform: translateX(-100%); }
      .sidebar.open { transform: translateX(0); }
      .backdrop.open { display: block; }
      .main-wrapper { margin-left: 0; width: 100%; }
      .mobile-menu-btn { display: inline-flex; }
      .content-container { padding: 14px 14px 28px; }
      .top-header { padding: 10px 14px; }
      .step-grid { grid-template-columns: repeat(4, 1fr); }
      .chart-canvas { height: 270px; }
      .hide-mobile { display: none; }
    }
  </style>
</head>
<body>

<div class="backdrop" id="backdrop" onclick="closeSidebar()"></div>
<div class="toast-box" id="toastBox"></div>

<!-- ================= BARRA LATERAL ================= -->
<aside class="sidebar" id="sidebar">
  <div class="tricolor-bar">
    <div class="seg-red"></div><div class="seg-blue"></div><div class="seg-sky"></div>
  </div>

  <div class="sidebar-header">
    <div class="logo-adastra-wrap">
      <img src="data:image/png;base64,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" alt="Logo Ad Astra">
    </div>
    <div>
      <div class="brand-title font-adastra">AD ASTRA</div>
      <div class="brand-sub">MODO DEBUG • MALHA ABERTA</div>
    </div>
  </div>

  <ul class="nav-list">
    <li class="nav-item active" data-tab="debug" onclick="switchTab('debug')">
      <span>Debug PWM</span>
      <span class="nav-badge" id="navRecBadge" style="display:none;">REC</span>
    </li>
    <li class="nav-item" data-tab="resultado" onclick="switchTab('resultado')">
      <span>Gráfico &amp; CSV</span>
      <span class="nav-badge" id="navPtsBadge">0 pts</span>
    </li>
    <li class="nav-item" data-tab="rede" onclick="switchTab('rede')">
      <span>Rede &amp; Sensor</span>
    </li>
  </ul>

  <div class="sidebar-footer">
    <div class="status-row">
      <span><span class="status-dot" id="connDot"></span><b id="connText">Conectando...</b></span>
      <span id="sidebarPwmBadge" style="color:#7BB4E3; font-weight:700;">1000 µs</span>
    </div>
    <div class="status-row">
      <span>AP: <code>192.168.4.1/debug</code></span>
    </div>
    <div class="status-row">
      <span>mDNS: <code>bancada.local</code></span>
    </div>
  </div>
</aside>

<!-- ================= ÁREA PRINCIPAL ================= -->
<div class="main-wrapper">
  <div class="tricolor-bar">
    <div class="seg-red"></div><div class="seg-blue"></div><div class="seg-sky"></div>
  </div>

  <header class="top-header">
    <div style="display:flex; align-items:center; gap:12px;">
      <button class="mobile-menu-btn" onclick="toggleSidebar()" title="Menu">
        <svg width="20" height="20" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round"><line x1="3" y1="6" x2="21" y2="6"/><line x1="3" y1="12" x2="21" y2="12"/><line x1="3" y1="18" x2="21" y2="18"/></svg>
      </button>
      <div>
        <h2 style="font-size:1.05rem; font-weight:700;" id="pageTitle">Debug PWM (Malha Aberta)</h2>
        <div style="font-size:0.72rem; color:var(--text-muted);" class="hide-mobile">Controle manual da ESC sem realimentação • Caracterização PWM × Frequência</div>
      </div>
    </div>

    <div class="header-actions">
      <img class="header-ifsc-logo" src="data:image/png;base64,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" alt="Logo IFSC">
      <button class="btn-theme" onclick="toggleTheme()" title="Alternar Tema Claro/Escuro">
        <span id="themeIconWrap" style="display:inline-flex;"></span>
      </button>
    </div>
  </header>

  <div class="content-container">

    <!-- ALERTAS DE SEGURANÇA / SENSOR -->
    <div id="adxlAlert" class="alert-banner alert-danger">
      AVISO: Acelerômetro ADXL345 não está respondendo no barramento I2C (SDA=26, SCL=25, Endereço 0x53). Verifique a fiação!
    </div>
    <div id="estopAlert" class="alert-banner alert-danger">
      PARADA DE EMERGÊNCIA ATIVA: PWM cortado para 1000 µs (motor desligado). Ajuste o PWM quando estiver pronto para retomar.
    </div>

    <!-- ================= 1. ABA DEBUG PWM ================= -->
    <section id="tab-debug" class="tab-section active">

      <!-- KPIs EM TEMPO REAL -->
      <div class="grid-kpi">
        <div class="card card-accent-top">
          <div class="kpi-title">PWM do Motor (ESC)</div>
          <div class="kpi-val" id="kpiPwm">1000 µs</div>
          <div class="kpi-sub" id="kpiPwmSub">0.0% • Teto seguro: 1750 µs</div>
        </div>
        <div class="card card-accent-top">
          <div class="kpi-title">Frequência (ADXL345)</div>
          <div class="kpi-val" id="kpiFreq" style="color:var(--ifsc-green);">0.0 Hz</div>
          <div class="kpi-sub" id="kpiFreqSub">Zero-crossing • Janela 200 ms</div>
        </div>
        <div class="card card-accent-top">
          <div class="kpi-title">Aceleração Pico (Eixo Z)</div>
          <div class="kpi-val" id="kpiGz">0.00 g</div>
          <div class="kpi-sub" id="kpiXy">X: 0.00 g | Y: 0.00 g</div>
        </div>
        <div class="card card-accent-top">
          <div class="kpi-title">Gravação do Teste</div>
          <div class="kpi-val" id="kpiRecState" style="font-size:1.35rem; color:var(--text-muted);">OCIOSO</div>
          <div class="kpi-sub" id="kpiRecSub">0 amostras • 0.0 s</div>
        </div>
      </div>

      <!-- BANNER PÓS-TESTE (APARECE AO FINALIZAR TESTE) -->
      <div id="postTestBanner" class="alert-banner alert-success">
        <div style="display:flex; flex-wrap:wrap; align-items:center; justify-content:space-between; gap:12px;">
          <div>
            <div style="font-size:0.95rem; font-weight:700;">Teste Finalizado! Dados de PWM e Frequência prontos.</div>
            <div style="font-size:0.8rem; color:var(--text-muted); margin-top:2px;" id="postTestSummary">
              Motor parado em 1000 µs. Escolha visualizar o gráfico ou baixar o CSV.
            </div>
          </div>
          <div style="display:flex; flex-wrap:wrap; gap:8px;">
            <button class="btn btn-primary" onclick="abrirResultadoGrafico()">Visualizar Gráfico (PWM × Hz)</button>
            <button class="btn btn-ifsc" onclick="baixarCSV()">Baixar CSV</button>
          </div>
        </div>
      </div>

      <!-- CONTROLE DE PWM EM TEMPO REAL -->
      <div class="card card-accent-top">
        <div class="card-title">
          <span>Controle de PWM em Tempo Real (Malha Aberta)</span>
          <span class="rec-pill" id="recPill"><span class="rec-dot"></span><span id="recPillText">Sem gravação</span></span>
        </div>

        <div class="pwm-readout-bar">
          <div>
            <span class="pwm-big" id="sliderValLabel">1000 µs</span>
            <span style="font-size:1rem; font-weight:700; color:var(--primary-bright); margin-left:8px;" id="sliderPctLabel">(0.0%)</span>
          </div>
          <div style="font-size:0.78rem; color:var(--text-muted);">
            Mín: 1000 µs (Parado) • Máx atual: <b id="maxPwmLabel">1750 µs</b>
          </div>
        </div>

        <input type="range" id="pwmSlider" min="1000" max="1750" step="5" value="1000"
               oninput="onSliderInput(this.value)" onchange="onSliderCommit(this.value)">

        <!-- PASSOS FINOS E MÉDIOS -->
        <div class="step-grid">
          <button class="btn-step neg" onclick="ajustarDelta(-50)">-50 µs</button>
          <button class="btn-step neg" onclick="ajustarDelta(-25)">-25 µs</button>
          <button class="btn-step neg" onclick="ajustarDelta(-10)">-10 µs</button>
          <button class="btn-step neg" onclick="ajustarDelta(-5)">-5 µs</button>
          <button class="btn-step pos" onclick="ajustarDelta(5)">+5 µs</button>
          <button class="btn-step pos" onclick="ajustarDelta(10)">+10 µs</button>
          <button class="btn-step pos" onclick="ajustarDelta(25)">+25 µs</button>
          <button class="btn-step pos" onclick="ajustarDelta(50)">+50 µs</button>
        </div>

        <!-- ATALHOS RÁPIDOS -->
        <div class="preset-row">
          <button class="btn-preset" onclick="enviarPwm(1000)">1000 µs (0%)</button>
          <button class="btn-preset" onclick="enviarPwm(1080)">1080 µs (Partida)</button>
          <button class="btn-preset" onclick="enviarPwm(1150)">1150 µs (15%)</button>
          <button class="btn-preset" onclick="enviarPwm(1250)">1250 µs (25%)</button>
          <button class="btn-preset" onclick="enviarPwm(1350)">1350 µs (35%)</button>
          <button class="btn-preset" onclick="enviarPwm(1500)">1500 µs (50%)</button>
          <button class="btn-preset" onclick="enviarPwm(1650)">1650 µs (65%)</button>
        </div>

        <!-- ENTRADA DIRETA (µs ou %) -->
        <div class="direct-input-row">
          <div class="input-group">
            <label for="inputPwmUs">Valor exato em µs (1000 – 2000)</label>
            <input type="number" id="inputPwmUs" min="1000" max="2000" step="1" placeholder="Ex: 1200">
          </div>
          <button class="btn btn-primary" onclick="aplicarInputUs()">Aplicar µs</button>

          <div class="input-group">
            <label for="inputPwmPct">Percentual do motor (0 – 100%)</label>
            <input type="number" id="inputPwmPct" min="0" max="100" step="0.5" placeholder="Ex: 20">
          </div>
          <button class="btn btn-outline" onclick="aplicarInputPct()">Aplicar %</button>
        </div>

        <!-- PARADA DE EMERGÊNCIA SEMPRE VISÍVEL -->
        <button class="btn-estop" onclick="acionarEstop()">
          PARADA DE EMERGÊNCIA (E-STOP • 1000 µs)
        </button>
      </div>

      <!-- CONTROLE DE GRAVAÇÃO DO ENSAIO -->
      <div class="card">
        <div class="card-title">
          <span>Gravação do Teste de Caracterização (PWM × Frequência)</span>
          <span style="font-size:0.76rem; color:var(--text-muted);" id="recInfoInline">Os dados ficam salvos na RAM da ESP32</span>
        </div>
        <p style="font-size:0.84rem; color:var(--text-muted); line-height:1.5; margin-bottom:14px;">
          Clique em <b>Iniciar Teste</b> para gravar continuamente o PWM e a frequência medida pelo acelerômetro. Varie o PWM em patamares (você pode usar <b>Marcar Ponto</b> quando a frequência estabilizar) e clique em <b>Finalizar Teste</b> para desligar o motor e gerar o <b>gráfico</b> e o <b>CSV</b>.
        </p>

        <div style="display:flex; flex-wrap:wrap; gap:10px;">
          <button class="btn btn-ifsc" id="btnStartRec" onclick="iniciarTeste()">Iniciar Teste (Gravar)</button>
          <button class="btn btn-warning" id="btnMarkPt" onclick="marcarPonto()" disabled>Marcar Ponto Estável</button>
          <button class="btn btn-primary" id="btnStopRec" onclick="finalizarTeste()" disabled>Finalizar Teste (Parar Motor)</button>
          <button class="btn btn-outline" id="btnClearRec" onclick="limparTeste()">Limpar Dados</button>
          <button class="btn btn-outline" onclick="abrirResultadoGrafico()" style="margin-left:auto;">Ir para Gráfico &amp; CSV</button>
        </div>
      </div>

    </section>

    <!-- ================= 2. ABA GRÁFICO & CSV ================= -->
    <section id="tab-resultado" class="tab-section">

      <div class="grid-kpi">
        <div class="card card-accent-top">
          <div class="kpi-title">Amostras / Duração</div>
          <div class="kpi-val" id="resSamples">0</div>
          <div class="kpi-sub" id="resDuration">0.0 segundos</div>
        </div>
        <div class="card card-accent-top">
          <div class="kpi-title">Faixa de PWM Testada</div>
          <div class="kpi-val" id="resPwmRange" style="font-size:1.35rem;">—</div>
          <div class="kpi-sub" id="resPwmPctRange">0% a 0%</div>
        </div>
        <div class="card card-accent-top">
          <div class="kpi-title">Frequência Máxima</div>
          <div class="kpi-val" id="resMaxFreq" style="color:var(--ifsc-green);">0.0 Hz</div>
          <div class="kpi-sub" id="resMaxFreqPwm">em — µs</div>
        </div>
        <div class="card card-accent-top">
          <div class="kpi-title">Tendência Linear (PWM → Hz)</div>
          <div class="kpi-val" id="resR2" style="font-size:1.35rem;">R² = —</div>
          <div class="kpi-sub" id="resFitEq">Aguardando ≥ 2 patamares</div>
        </div>
      </div>

      <div class="card card-accent-top">
        <div class="card-title">
          <span>Gráfico de Resultado do Teste</span>
          <div style="display:flex; flex-wrap:wrap; gap:8px;">
            <button class="btn btn-ifsc" onclick="baixarCSV()">Baixar CSV (PWM e Freq)</button>
            <button class="btn btn-primary" onclick="baixarPNG()">Salvar Gráfico (PNG)</button>
            <button class="btn btn-outline" onclick="carregarDadosTeste(true)">Atualizar</button>
            <button class="btn btn-outline" onclick="switchTab('debug')">Voltar ao Debug</button>
          </div>
        </div>

        <div class="chart-tabs">
          <button class="chart-tab-btn active" id="btnModeScatter" onclick="setChartMode('pwm_freq')">Relação PWM × Frequência</button>
          <button class="chart-tab-btn" id="btnModeTime" onclick="setChartMode('time')">Evolução no Tempo (PWM e Freq)</button>
        </div>

        <div class="chart-options" id="scatterOptions">
          <label><input type="checkbox" id="chkShowRaw" checked onchange="desenharGrafico()"> Mostrar pontos brutos</label>
          <label><input type="checkbox" id="chkShowAvg" checked onchange="desenharGrafico()"> Curva média por PWM</label>
          <label><input type="checkbox" id="chkShowFit" checked onchange="desenharGrafico()"> Reta linear (f = a·PWM + b)</label>
          <label><input type="checkbox" id="chkOnlyMarked" onchange="desenharGrafico()"> Apenas pontos marcados</label>
        </div>

        <div class="chart-wrap">
          <canvas id="resultChart" class="chart-canvas"></canvas>
        </div>
        <div style="font-size:0.76rem; color:var(--text-muted); margin-top:8px;" id="chartFootnote">
          Inicie e finalize um teste na aba "Debug PWM" para visualizar a curva característica do motor.
        </div>
      </div>

      <!-- TABELA RESUMO POR PATAMAR DE PWM -->
      <div class="card">
        <div class="card-title">
          <span>Tabela Resumo por Patamar de PWM</span>
          <span style="font-size:0.76rem; color:var(--text-muted);">Útil para montar a tabela de calibração / feedforward</span>
        </div>
        <div class="table-wrap">
          <table>
            <thead>
              <tr>
                <th>PWM (µs)</th>
                <th>PWM (%)</th>
                <th>Freq. Média (Hz)</th>
                <th>Freq. Mín – Máx (Hz)</th>
                <th>Acel. Z Média (g)</th>
                <th>Amostras</th>
              </tr>
            </thead>
            <tbody id="summaryTableBody">
              <tr><td colspan="6" style="text-align:center; color:var(--text-muted);">Nenhum dado gravado ainda.</td></tr>
            </tbody>
          </table>
        </div>
      </div>

    </section>

    <!-- ================= 3. ABA REDE & SENSOR ================= -->
    <section id="tab-rede" class="tab-section">
      <div class="card card-accent-top">
        <div class="card-title"><span>Parâmetros de Segurança e Leitura do Acelerômetro</span></div>

        <div style="display:grid; grid-template-columns:repeat(auto-fit, minmax(220px, 1fr)); gap:16px; margin-bottom:16px;">
          <div>
            <label for="cfgHist">Histerese do Zero-Crossing (g) — Padrão: 0.15 g</label>
            <input type="number" id="cfgHist" min="0.05" max="1.50" step="0.05" value="0.15">
          </div>
          <div>
            <label for="cfgWin">Janela de Cálculo de Frequência — Padrão: 200 ms</label>
            <select id="cfgWin">
              <option value="200" selected>200 ms (5 Hz / passos de 5 Hz)</option>
              <option value="250">250 ms (4 Hz / passos de 4 Hz)</option>
              <option value="500">500 ms (2 Hz / passos de 2 Hz)</option>
            </select>
          </div>
          <div style="display:flex; align-items:flex-end;">
            <label style="display:flex; align-items:center; gap:8px; cursor:pointer; font-size:0.84rem; color:var(--text); margin-bottom:8px;">
              <input type="checkbox" id="chkUnlock2000" style="width:auto;" onchange="salvarConfigHardware()">
              Destravar PWM até 2000 µs (padrão: 1750 µs)
            </label>
          </div>
        </div>

        <button class="btn btn-primary" onclick="salvarConfigHardware()">Aplicar Configurações na ESP32</button>
      </div>

      <div class="card">
        <div class="card-title"><span>Diagnóstico da ESP32 e Rede Wi-Fi</span></div>
        <div class="grid-kpi" style="margin-bottom:14px;">
          <div style="background:var(--bg-surface-alt); padding:12px; border-radius:8px; border:1px solid var(--border);">
            <div class="kpi-title">Ponto de Acesso (AP)</div>
            <div style="font-weight:700;">Bancada-OBSAT</div>
            <div class="kpi-sub">IP: 192.168.4.1 • /debug</div>
          </div>
          <div style="background:var(--bg-surface-alt); padding:12px; border-radius:8px; border:1px solid var(--border);">
            <div class="kpi-title">Wi-Fi Externo (STA)</div>
            <div style="font-weight:700;" id="diagStaIp">Desconectado</div>
            <div class="kpi-sub">mDNS: http://bancada.local/debug</div>
          </div>
          <div style="background:var(--bg-surface-alt); padding:12px; border-radius:8px; border:1px solid var(--border);">
            <div class="kpi-title">Sensor ADXL345 (I2C)</div>
            <div style="font-weight:700;" id="diagAdxl">—</div>
            <div class="kpi-sub">SDA=26 • SCL=25 • 400 kHz</div>
          </div>
          <div style="background:var(--bg-surface-alt); padding:12px; border-radius:8px; border:1px solid var(--border);">
            <div class="kpi-title">Memória RAM Livre</div>
            <div style="font-weight:700;" id="diagHeap">—</div>
            <div class="kpi-sub">ESP32 Dual-Core</div>
          </div>
        </div>

        <div style="display:grid; grid-template-columns:repeat(auto-fit, minmax(220px, 1fr)); gap:12px; align-items:end;">
          <div>
            <label for="wifiList">Conectar ESP32 a uma rede Wi-Fi local (opcional)</label>
            <select id="wifiList"><option value="">Clique em Escanear...</option></select>
          </div>
          <div>
            <label for="wifiPassword">Senha do Wi-Fi</label>
            <input type="password" id="wifiPassword" placeholder="Senha da rede">
          </div>
          <div style="display:flex; gap:8px;">
            <button class="btn btn-outline" onclick="escanearWifi()">Escanear</button>
            <button class="btn btn-primary" onclick="conectarWifi()">Conectar</button>
          </div>
        </div>
        <div id="wifiFeedback" style="font-size:0.8rem; color:var(--text-muted); margin-top:8px;"></div>
      </div>
    </section>

  </div>
</div>

<script>
  // ============================================================================
  // ESTADO GLOBAL
  // ============================================================================
  let activeTab = 'debug';
  let chartMode = 'pwm_freq'; // 'pwm_freq' | 'time'
  let currentPwm = 1000;
  let maxPwm = 1750;
  let isRecording = false;
  let isSliderDragging = false;
  let sliderThrottleTimer = null;
  let espOnline = false;
  let testSamples = []; // [{t, pwm, pct, freq, gx, gy, gz, m}]
  let testDuration = 0;

  const SUN_SVG  = '<svg viewBox="0 0 24 24"><circle cx="12" cy="12" r="4"/><path d="M12 2v2M12 20v2M4.93 4.93l1.41 1.41M17.66 17.66l1.41 1.41M2 12h2M20 12h2M6.34 17.66l-1.41 1.41M19.07 4.93l-1.41 1.41"/></svg>';
  const MOON_SVG = '<svg viewBox="0 0 24 24"><path d="M21 12.79A9 9 0 1 1 11.21 3 7 7 0 0 0 21 12.79z"/></svg>';

  // ============================================================================
  // TEMA, NAVEGAÇÃO E TOAST
  // ============================================================================
  function applyTheme(theme) {
    document.documentElement.setAttribute('data-theme', theme);
    localStorage.setItem('adastra_debug_theme', theme);
    document.getElementById('themeIconWrap').innerHTML = (theme === 'dark') ? SUN_SVG : MOON_SVG;
    if (activeTab === 'resultado') desenharGrafico();
  }

  function toggleTheme() {
    const cur = document.documentElement.getAttribute('data-theme') || 'dark';
    applyTheme(cur === 'dark' ? 'light' : 'dark');
  }

  function toggleSidebar() {
    document.getElementById('sidebar').classList.toggle('open');
    document.getElementById('backdrop').classList.toggle('open');
  }
  function closeSidebar() {
    document.getElementById('sidebar').classList.remove('open');
    document.getElementById('backdrop').classList.remove('open');
  }

  function switchTab(tab) {
    activeTab = tab;
    document.querySelectorAll('.tab-section').forEach(s => s.classList.remove('active'));
    document.getElementById('tab-' + tab).classList.add('active');
    document.querySelectorAll('.nav-item').forEach(n => {
      n.classList.toggle('active', n.getAttribute('data-tab') === tab);
    });
    const titles = {
      debug: 'Debug PWM (Malha Aberta)',
      resultado: 'Resultado do Teste — Gráfico & CSV',
      rede: 'Rede Wi-Fi & Diagnóstico do Sensor'
    };
    document.getElementById('pageTitle').innerText = titles[tab] || 'Debug PWM';
    closeSidebar();

    if (tab === 'resultado') {
      carregarDadosTeste(false);
    }
  }

  let toastTimer = null;
  function showToast(msg, isError = false) {
    const box = document.getElementById('toastBox');
    box.innerText = msg;
    box.style.borderLeftColor = isError ? 'var(--danger)' : 'var(--ifsc-green)';
    box.style.display = 'block';
    clearTimeout(toastTimer);
    toastTimer = setTimeout(() => { box.style.display = 'none'; }, 3200);
  }

  // ============================================================================
  // CONTROLE DE PWM EM TEMPO REAL (MALHA ABERTA)
  // ============================================================================
  function atualizarDisplaySlider(val) {
    val = Math.max(1000, Math.min(maxPwm, parseInt(val, 10) || 1000));
    const pct = ((val - 1000) / 10.0).toFixed(1);
    document.getElementById('pwmSlider').value = val;
    document.getElementById('sliderValLabel').innerText = val + ' µs';
    document.getElementById('sliderPctLabel').innerText = '(' + pct + '%)';
  }

  function onSliderInput(val) {
    isSliderDragging = true;
    atualizarDisplaySlider(val);
    if (!sliderThrottleTimer) {
      sliderThrottleTimer = setTimeout(() => {
        sliderThrottleTimer = null;
        enviarPwm(document.getElementById('pwmSlider').value, true);
      }, 90);
    }
  }

  function onSliderCommit(val) {
    isSliderDragging = false;
    if (sliderThrottleTimer) {
      clearTimeout(sliderThrottleTimer);
      sliderThrottleTimer = null;
    }
    enviarPwm(val, false);
  }

  function enviarPwm(val, silent = false) {
    const clamped = Math.max(1000, Math.min(maxPwm, parseInt(val, 10) || 1000));
    currentPwm = clamped;
    atualizarDisplaySlider(clamped);
    fetch(`/api/debug/pwm?val=${clamped}`)
      .then(r => r.json())
      .then(d => {
        if (d.pwm !== undefined) {
          currentPwm = d.pwm;
          if (!isSliderDragging) atualizarDisplaySlider(d.pwm);
        }
        if (!silent) showToast(`PWM ajustado para ${currentPwm} µs (${((currentPwm - 1000)/10).toFixed(1)}%)`);
      })
      .catch(() => {
        if (!silent) showToast('Falha ao enviar PWM para a ESP32.', true);
      });
  }

  function ajustarDelta(delta) {
    enviarPwm(currentPwm + delta, false);
  }

  function aplicarInputUs() {
    const val = parseInt(document.getElementById('inputPwmUs').value, 10);
    if (isNaN(val) || val < 1000 || val > maxPwm) {
      showToast(`Informe um valor entre 1000 e ${maxPwm} µs.`, true);
      return;
    }
    enviarPwm(val, false);
  }

  function aplicarInputPct() {
    const pct = parseFloat(document.getElementById('inputPwmPct').value);
    const maxPct = (maxPwm - 1000) / 10.0;
    if (isNaN(pct) || pct < 0 || pct > maxPct) {
      showToast(`Informe um percentual entre 0% e ${maxPct.toFixed(0)}%.`, true);
      return;
    }
    const us = Math.round(1000 + pct * 10);
    enviarPwm(us, false);
  }

  function acionarEstop() {
    isSliderDragging = false;
    currentPwm = 1000;
    atualizarDisplaySlider(1000);
    fetch('/api/debug/estop')
      .then(r => r.json())
      .then(() => showToast('PARADA DE EMERGÊNCIA! PWM cortado para 1000 µs.', true))
      .catch(() => showToast('E-STOP solicitado (verifique conexão).', true));
  }

  // ============================================================================
  // GRAVAÇÃO DO TESTE (INICIAR / MARCAR / FINALIZAR / LIMPAR)
  // ============================================================================
  function iniciarTeste() {
    fetch('/api/debug/start')
      .then(r => r.json())
      .then(() => {
        isRecording = true;
        testSamples = [];
        document.getElementById('postTestBanner').style.display = 'none';
        atualizarBotoesGravacao(true);
        showToast('Gravação iniciada! Varie o PWM para mapear a frequência.');
      })
      .catch(() => showToast('Erro ao iniciar gravação na ESP32.', true));
  }

  function marcarPonto() {
    fetch('/api/debug/mark')
      .then(r => r.json())
      .then(() => showToast(`Ponto marcado: ${currentPwm} µs | ${document.getElementById('kpiFreq').innerText}`))
      .catch(() => showToast('Erro ao marcar ponto.', true));
  }

  function finalizarTeste() {
    fetch('/api/debug/stop')
      .then(r => r.json())
      .then(() => {
        isRecording = false;
        currentPwm = 1000;
        atualizarDisplaySlider(1000);
        atualizarBotoesGravacao(false);
        showToast('Teste finalizado! Motor parado em 1000 µs.');
        // Pequena pausa para garantir o flush da última amostra no Core 1
        setTimeout(() => {
          carregarDadosTeste(false).then(() => {
            document.getElementById('postTestBanner').style.display = 'block';
            document.getElementById('postTestSummary').innerText =
              `${testSamples.length} amostras gravadas em ${testDuration.toFixed(1)} s. Motor parado em 1000 µs.`;
          });
        }, 260);
      })
      .catch(() => showToast('Erro ao finalizar teste.', true));
  }

  function limparTeste() {
    if (isRecording) {
      showToast('Finalize o teste antes de limpar os dados.', true);
      return;
    }
    fetch('/api/debug/clear')
      .then(r => r.json())
      .then(() => {
        testSamples = [];
        testDuration = 0;
        document.getElementById('postTestBanner').style.display = 'none';
        atualizarResumoETabela();
        desenharGrafico();
        showToast('Buffer de amostras limpo.');
      })
      .catch(() => showToast('Erro ao limpar dados.', true));
  }

  function atualizarBotoesGravacao(rec) {
    document.getElementById('btnStartRec').disabled = rec;
    document.getElementById('btnMarkPt').disabled = !rec;
    document.getElementById('btnStopRec').disabled = !rec;
    document.getElementById('btnClearRec').disabled = rec;
    document.getElementById('navRecBadge').style.display = rec ? 'inline-block' : 'none';
    const pill = document.getElementById('recPill');
    pill.classList.toggle('active', rec);
    document.getElementById('recPillText').innerText = rec ? 'Gravando...' : 'Sem gravação';
  }

  function abrirResultadoGrafico() {
    switchTab('resultado');
  }

  // ============================================================================
  // POLLING DE TELEMETRIA (250 ms)
  // ============================================================================
  let configSyncedOnce = false;
  function pollTelemetria() {
    fetch('/api/debug/telemetria')
      .then(r => r.json())
      .then(d => {
        espOnline = true;
        document.getElementById('connDot').style.background = '#32A041';
        document.getElementById('connText').innerText = 'ESP32: Conectada';

        currentPwm = d.pwm;
        maxPwm = d.maxPwm || 1750;
        isRecording = !!d.recording;

        // Sincroniza teto do slider
        const slider = document.getElementById('pwmSlider');
        if (parseInt(slider.max, 10) !== maxPwm) {
          slider.max = maxPwm;
        }
        document.getElementById('maxPwmLabel').innerText = maxPwm + ' µs';

        if (!isSliderDragging) {
          atualizarDisplaySlider(d.pwm);
        }

        // KPIs
        document.getElementById('kpiPwm').innerText = d.pwm + ' µs';
        document.getElementById('kpiPwmSub').innerText = `${d.pwmPct.toFixed(1)}% • Teto: ${maxPwm} µs`;
        document.getElementById('sidebarPwmBadge').innerText = d.pwm + ' µs';

        document.getElementById('kpiFreq').innerText = d.freq.toFixed(1) + ' Hz';
        document.getElementById('kpiFreqSub').innerText = `Histerese ±${d.histG.toFixed(2)}g • Janela ${d.winMs} ms`;

        document.getElementById('kpiGz').innerText = d.gz.toFixed(2) + ' g';
        document.getElementById('kpiXy').innerText = `X: ${d.gx.toFixed(2)} g | Y: ${d.gy.toFixed(2)} g`;

        const recStateEl = document.getElementById('kpiRecState');
        if (d.recording) {
          recStateEl.innerText = 'GRAVANDO';
          recStateEl.style.color = 'var(--danger)';
        } else if (d.hasFinished && d.samples > 0) {
          recStateEl.innerText = 'FINALIZADO';
          recStateEl.style.color = 'var(--ifsc-green)';
        } else {
          recStateEl.innerText = 'OCIOSO';
          recStateEl.style.color = 'var(--text-muted)';
        }
        document.getElementById('kpiRecSub').innerText = `${d.samples} amostras • ${d.duration.toFixed(1)} s`;
        document.getElementById('navPtsBadge').innerText = d.samples + ' pts';

        atualizarBotoesGravacao(d.recording);

        // Alertas
        document.getElementById('adxlAlert').style.display = d.adxlOk ? 'none' : 'block';
        document.getElementById('estopAlert').style.display = d.estop ? 'block' : 'none';

        // Diagnóstico aba Rede
        document.getElementById('diagStaIp').innerText = d.staIp || 'Desconectado';
        document.getElementById('diagAdxl').innerText = d.adxlOk ? 'Conectado (OK)' : 'SEM RESPOSTA (0x53)';
        document.getElementById('diagAdxl').style.color = d.adxlOk ? 'var(--ifsc-green)' : 'var(--danger)';
        document.getElementById('diagHeap').innerText = Math.round((d.heap || 0) / 1024) + ' KB';

        if (!configSyncedOnce) {
          configSyncedOnce = true;
          document.getElementById('chkUnlock2000').checked = (maxPwm >= 2000);
          document.getElementById('cfgHist').value = d.histG.toFixed(2);
          document.getElementById('cfgWin').value = String(d.winMs);
        }
      })
      .catch(() => {
        espOnline = false;
        document.getElementById('connDot').style.background = '#D92323';
        document.getElementById('connText').innerText = 'Sem resposta';
      });
  }

  // ============================================================================
  // DADOS DO TESTE, ESTATÍSTICAS, GRÁFICO CANVAS 2D E DOWNLOAD CSV/PNG
  // ============================================================================
  function carregarDadosTeste(mostrarToast = false) {
    return fetch('/api/debug/dados')
      .then(r => r.json())
      .then(d => {
        testSamples = d.samples || [];
        testDuration = d.duration || 0;
        atualizarResumoETabela();
        desenharGrafico();
        if (mostrarToast) showToast(`${testSamples.length} amostras carregadas da ESP32.`);
      })
      .catch(() => {
        atualizarResumoETabela();
        desenharGrafico();
        if (mostrarToast) showToast('Não foi possível ler os dados da ESP32.', true);
      });
  }

  function agruparPorPwm(samples) {
    const map = new Map();
    samples.forEach(s => {
      if (!map.has(s.pwm)) {
        map.set(s.pwm, { pwm: s.pwm, pct: s.pct, sumF: 0, minF: Infinity, maxF: -Infinity, sumGz: 0, n: 0 });
      }
      const g = map.get(s.pwm);
      g.sumF += s.freq;
      if (s.freq < g.minF) g.minF = s.freq;
      if (s.freq > g.maxF) g.maxF = s.freq;
      g.sumGz += s.gz;
      g.n++;
    });
    return Array.from(map.values())
      .sort((a, b) => a.pwm - b.pwm)
      .map(g => ({
        pwm: g.pwm,
        pct: g.pct,
        avgF: g.sumF / g.n,
        minF: g.minF,
        maxF: g.maxF,
        avgGz: g.sumGz / g.n,
        n: g.n
      }));
  }

  function calcularRegressaoLinear(pts) {
    // Usa apenas pontos com freq > 1 Hz (ou todos se não houver) para evitar zona morta do motor parado
    const ativos = pts.filter(p => p.freq > 1.0);
    const data = ativos.length >= 2 ? ativos : pts;
    if (data.length < 2) return null;

    let sumX = 0, sumY = 0;
    data.forEach(p => { sumX += p.pwm; sumY += p.freq; });
    const meanX = sumX / data.length;
    const meanY = sumY / data.length;

    let num = 0, denX = 0, denY = 0;
    data.forEach(p => {
      const dx = p.pwm - meanX;
      const dy = p.freq - meanY;
      num += dx * dy;
      denX += dx * dx;
      denY += dy * dy;
    });
    if (denX < 1e-6) return null;

    const a = num / denX;
    const b = meanY - a * meanX;
    const r2 = denY > 1e-6 ? ((num * num) / (denX * denY)) : 0;
    return { a, b, r2 };
  }

  function atualizarResumoETabela() {
    document.getElementById('resSamples').innerText = testSamples.length;
    document.getElementById('resDuration').innerText = `${testDuration.toFixed(1)} segundos`;

    const tbody = document.getElementById('summaryTableBody');
    if (testSamples.length === 0) {
      document.getElementById('resPwmRange').innerText = '—';
      document.getElementById('resPwmPctRange').innerText = '0% a 0%';
      document.getElementById('resMaxFreq').innerText = '0.0 Hz';
      document.getElementById('resMaxFreqPwm').innerText = 'em — µs';
      document.getElementById('resR2').innerText = 'R² = —';
      document.getElementById('resFitEq').innerText = 'Aguardando dados';
      tbody.innerHTML = '<tr><td colspan="6" style="text-align:center; color:var(--text-muted);">Nenhum dado gravado ainda.</td></tr>';
      return;
    }

    let minPwm = Infinity, maxP = -Infinity, maxF = -1, maxFPwm = 1000;
    testSamples.forEach(s => {
      if (s.pwm < minPwm) minPwm = s.pwm;
      if (s.pwm > maxP) maxP = s.pwm;
      if (s.freq > maxF) { maxF = s.freq; maxFPwm = s.pwm; }
    });

    document.getElementById('resPwmRange').innerText = `${minPwm} – ${maxP} µs`;
    document.getElementById('resPwmPctRange').innerText = `${((minPwm-1000)/10).toFixed(0)}% a ${((maxP-1000)/10).toFixed(0)}%`;
    document.getElementById('resMaxFreq').innerText = maxF.toFixed(1) + ' Hz';
    document.getElementById('resMaxFreqPwm').innerText = `em ${maxFPwm} µs (${((maxFPwm-1000)/10).toFixed(1)}%)`;

    const fit = calcularRegressaoLinear(testSamples);
    if (fit) {
      document.getElementById('resR2').innerText = `R² = ${fit.r2.toFixed(3)}`;
      const sign = fit.b >= 0 ? '+' : '-';
      document.getElementById('resFitEq').innerText = `f = ${fit.a.toFixed(3)}·PWM ${sign} ${Math.abs(fit.b).toFixed(1)}`;
    } else {
      document.getElementById('resR2').innerText = 'R² = —';
      document.getElementById('resFitEq').innerText = 'Varie o PWM em ≥ 2 valores';
    }

    const groups = agruparPorPwm(testSamples);
    tbody.innerHTML = groups.map(g => `
      <tr>
        <td><b>${g.pwm} µs</b></td>
        <td>${g.pct.toFixed(1)}%</td>
        <td style="color:var(--ifsc-green); font-weight:700;">${g.avgF.toFixed(1)} Hz</td>
        <td>${g.minF.toFixed(1)} – ${g.maxF.toFixed(1)} Hz</td>
        <td>${g.avgGz.toFixed(2)} g</td>
        <td>${g.n}</td>
      </tr>
    `).join('');
  }

  function setChartMode(mode) {
    chartMode = mode;
    document.getElementById('btnModeScatter').classList.toggle('active', mode === 'pwm_freq');
    document.getElementById('btnModeTime').classList.toggle('active', mode === 'time');
    document.getElementById('scatterOptions').style.display = (mode === 'pwm_freq') ? 'flex' : 'none';
    desenharGrafico();
  }

  function desenharGrafico() {
    const canvas = document.getElementById('resultChart');
    if (!canvas) return;
    const rect = canvas.getBoundingClientRect();
    const cssW = Math.max(300, Math.floor(rect.width || 800));
    const cssH = Math.max(240, Math.floor(rect.height || 340));
    const dpr = window.devicePixelRatio || 1;
    canvas.width = Math.floor(cssW * dpr);
    canvas.height = Math.floor(cssH * dpr);

    const ctx = canvas.getContext('2d');
    ctx.setTransform(dpr, 0, 0, dpr, 0, 0);

    const isLight = document.documentElement.getAttribute('data-theme') === 'light';
    const bg = isLight ? '#F8FAFD' : '#041126';
    const grid = isLight ? '#DCE5F2' : '#152E57';
    const txt = isLight ? '#334155' : '#94A8C6';
    const txtStrong = isLight ? '#04142C' : '#F8FAFC';

    ctx.fillStyle = bg;
    ctx.fillRect(0, 0, cssW, cssH);

    if (testSamples.length === 0) {
      ctx.fillStyle = txt;
      ctx.font = '600 14px system-ui, sans-serif';
      ctx.textAlign = 'center';
      ctx.fillText('Nenhum dado gravado. Inicie e finalize um teste na aba "Debug PWM".', cssW / 2, cssH / 2);
      return;
    }

    if (chartMode === 'pwm_freq') {
      desenharPwmVsFreq(ctx, cssW, cssH, grid, txt, txtStrong);
    } else {
      desenharSerieTemporal(ctx, cssW, cssH, grid, txt, txtStrong);
    }
  }

  function desenharPwmVsFreq(ctx, w, h, grid, txt, txtStrong) {
    const onlyMarked = document.getElementById('chkOnlyMarked').checked;
    const showRaw = document.getElementById('chkShowRaw').checked;
    const showAvg = document.getElementById('chkShowAvg').checked;
    const showFit = document.getElementById('chkShowFit').checked;

    const pts = onlyMarked ? testSamples.filter(s => s.m === 1) : testSamples;
    if (pts.length === 0) {
      ctx.fillStyle = txt;
      ctx.font = '600 13px system-ui, sans-serif';
      ctx.textAlign = 'center';
      ctx.fillText('Nenhum ponto marcado neste teste. Desmarque "Apenas pontos marcados".', w / 2, h / 2);
      return;
    }

    const padL = 58, padR = 24, padT = 28, padB = 46;
    const plotW = w - padL - padR;
    const plotH = h - padT - padB;

    let minX = Math.min(...pts.map(p => p.pwm));
    let maxX = Math.max(...pts.map(p => p.pwm));
    minX = Math.floor(minX / 50) * 50;
    maxX = Math.ceil(maxX / 50) * 50;
    if (maxX <= minX) { minX = Math.max(1000, minX - 50); maxX = minX + 100; }

    let maxY = Math.max(50, Math.ceil(Math.max(...pts.map(p => p.freq)) * 1.15 / 10) * 10);

    const mapX = v => padL + ((v - minX) / (maxX - minX)) * plotW;
    const mapY = v => padT + plotH - (v / maxY) * plotH;

    // Grade horizontal (Frequência Hz)
    ctx.strokeStyle = grid;
    ctx.fillStyle = txt;
    ctx.lineWidth = 1;
    ctx.font = '11px system-ui, sans-serif';
    ctx.textAlign = 'right';
    for (let i = 0; i <= 5; i++) {
      const fVal = (maxY * i) / 5;
      const y = mapY(fVal);
      ctx.beginPath(); ctx.moveTo(padL, y); ctx.lineTo(w - padR, y); ctx.stroke();
      ctx.fillText(fVal.toFixed(0) + ' Hz', padL - 8, y + 4);
    }

    // Grade vertical (PWM us)
    ctx.textAlign = 'center';
    const xTicks = 5;
    for (let i = 0; i <= xTicks; i++) {
      const pVal = minX + ((maxX - minX) * i) / xTicks;
      const x = mapX(pVal);
      ctx.beginPath(); ctx.moveTo(x, padT); ctx.lineTo(x, padT + plotH); ctx.stroke();
      ctx.fillText(Math.round(pVal) + ' µs', x, padT + plotH + 18);
    }

    // Rótulos dos eixos
    ctx.fillStyle = txtStrong;
    ctx.font = '700 12px system-ui, sans-serif';
    ctx.textAlign = 'center';
    ctx.fillText('PWM da ESC (µs)', padL + plotW / 2, h - 8);

    ctx.save();
    ctx.translate(15, padT + plotH / 2);
    ctx.rotate(-Math.PI / 2);
    ctx.fillText('Frequência (Hz)', 0, 0);
    ctx.restore();

    // 1. Pontos brutos (nuvem de dispersão)
    if (showRaw) {
      pts.forEach(p => {
        const x = mapX(p.pwm);
        const y = mapY(p.freq);
        ctx.beginPath();
        ctx.arc(x, y, p.m ? 5 : 3.2, 0, Math.PI * 2);
        ctx.fillStyle = p.m ? '#F59E0B' : 'rgba(66, 165, 245, 0.55)';
        ctx.fill();
        if (p.m) {
          ctx.strokeStyle = '#FFF';
          ctx.lineWidth = 1.2;
          ctx.stroke();
        }
      });
    }

    // 2. Reta de regressão linear
    if (showFit) {
      const fit = calcularRegressaoLinear(pts);
      if (fit) {
        const y1 = Math.max(0, Math.min(maxY, fit.a * minX + fit.b));
        const y2 = Math.max(0, Math.min(maxY, fit.a * maxX + fit.b));
        ctx.save();
        ctx.setLineDash([6, 5]);
        ctx.strokeStyle = '#D92323';
        ctx.lineWidth = 2;
        ctx.beginPath();
        ctx.moveTo(mapX(minX), mapY(y1));
        ctx.lineTo(mapX(maxX), mapY(y2));
        ctx.stroke();
        ctx.restore();
      }
    }

    // 3. Curva média agrupada por PWM
    if (showAvg) {
      const groups = agruparPorPwm(pts);
      if (groups.length >= 1) {
        ctx.strokeStyle = '#32A041';
        ctx.lineWidth = 2.6;
        ctx.beginPath();
        groups.forEach((g, idx) => {
          const x = mapX(g.pwm);
          const y = mapY(g.avgF);
          if (idx === 0) ctx.moveTo(x, y);
          else ctx.lineTo(x, y);
        });
        ctx.stroke();

        groups.forEach(g => {
          const x = mapX(g.pwm);
          const y = mapY(g.avgF);
          ctx.beginPath();
          ctx.arc(x, y, 4.5, 0, Math.PI * 2);
          ctx.fillStyle = '#32A041';
          ctx.fill();
          ctx.strokeStyle = '#FFF';
          ctx.lineWidth = 1.4;
          ctx.stroke();
        });
      }
    }

    // Legenda superior
    ctx.font = '600 11px system-ui, sans-serif';
    ctx.textAlign = 'left';
    let lx = padL;
    const ly = 16;
    if (showAvg) {
      ctx.fillStyle = '#32A041'; ctx.fillRect(lx, ly - 8, 12, 3);
      ctx.fillStyle = txtStrong; ctx.fillText('Média por PWM', lx + 16, ly - 3); lx += 112;
    }
    if (showRaw) {
      ctx.fillStyle = '#42A5F5'; ctx.beginPath(); ctx.arc(lx + 5, ly - 6, 3.5, 0, Math.PI * 2); ctx.fill();
      ctx.fillStyle = txtStrong; ctx.fillText('Amostras', lx + 14, ly - 3); lx += 82;
    }
    if (showFit) {
      ctx.fillStyle = '#D92323'; ctx.fillRect(lx, ly - 8, 12, 2);
      ctx.fillStyle = txtStrong; ctx.fillText('Tendência Linear', lx + 16, ly - 3);
    }

    document.getElementById('chartFootnote').innerText =
      `Relação PWM × Frequência exibindo ${pts.length} amostra(s). Pontos dourados indicam marcas manuais.`;
  }

  function desenharSerieTemporal(ctx, w, h, grid, txt, txtStrong) {
    const pts = testSamples;
    const padL = 56, padR = 58, padT = 28, padB = 44;
    const plotW = w - padL - padR;
    const plotH = h - padT - padB;

    const maxT = Math.max(1, pts[pts.length - 1].t);
    const maxF = Math.max(50, Math.ceil(Math.max(...pts.map(p => p.freq)) * 1.15 / 10) * 10);
    const minP = 1000;
    const maxP = Math.max(1200, Math.ceil(Math.max(...pts.map(p => p.pwm)) / 50) * 50);

    const mapX = t => padL + (t / maxT) * plotW;
    const mapYF = f => padT + plotH - (f / maxF) * plotH;
    const mapYP = p => padT + plotH - ((p - minP) / (maxP - minP)) * plotH;

    // Grade horizontal
    ctx.strokeStyle = grid;
    ctx.lineWidth = 1;
    ctx.font = '11px system-ui, sans-serif';
    for (let i = 0; i <= 5; i++) {
      const y = padT + (plotH * i) / 5;
      ctx.beginPath(); ctx.moveTo(padL, y); ctx.lineTo(w - padR, y); ctx.stroke();

      // Eixo esquerdo: Frequência (Hz)
      const fVal = maxF * (5 - i) / 5;
      ctx.fillStyle = '#32A041';
      ctx.textAlign = 'right';
      ctx.fillText(fVal.toFixed(0) + ' Hz', padL - 7, y + 4);

      // Eixo direito: PWM (us)
      const pVal = minP + (maxP - minP) * (5 - i) / 5;
      ctx.fillStyle = '#42A5F5';
      ctx.textAlign = 'left';
      ctx.fillText(Math.round(pVal) + ' µs', w - padR + 7, y + 4);
    }

    // Eixo X: Tempo (s)
    ctx.fillStyle = txt;
    ctx.textAlign = 'center';
    for (let i = 0; i <= 5; i++) {
      const tVal = (maxT * i) / 5;
      const x = mapX(tVal);
      ctx.beginPath(); ctx.moveTo(x, padT); ctx.lineTo(x, padT + plotH); ctx.stroke();
      ctx.fillText(tVal.toFixed(1) + 's', x, padT + plotH + 18);
    }

    ctx.fillStyle = txtStrong;
    ctx.font = '700 12px system-ui, sans-serif';
    ctx.fillText('Tempo decorrido (s)', padL + plotW / 2, h - 8);

    // Linha PWM (degrau azul)
    ctx.strokeStyle = '#42A5F5';
    ctx.lineWidth = 2.2;
    ctx.beginPath();
    pts.forEach((p, idx) => {
      const x = mapX(p.t), y = mapYP(p.pwm);
      if (idx === 0) ctx.moveTo(x, y); else ctx.lineTo(x, y);
    });
    ctx.stroke();

    // Linha Frequência (verde)
    ctx.strokeStyle = '#32A041';
    ctx.lineWidth = 2.4;
    ctx.beginPath();
    pts.forEach((p, idx) => {
      const x = mapX(p.t), y = mapYF(p.freq);
      if (idx === 0) ctx.moveTo(x, y); else ctx.lineTo(x, y);
    });
    ctx.stroke();

    // Legenda
    ctx.font = '600 11px system-ui, sans-serif';
    ctx.textAlign = 'left';
    ctx.fillStyle = '#32A041'; ctx.fillRect(padL, 8, 12, 3);
    ctx.fillStyle = txtStrong; ctx.fillText('Frequência (Hz)', padL + 16, 13);
    ctx.fillStyle = '#42A5F5'; ctx.fillRect(padL + 122, 8, 12, 3);
    ctx.fillStyle = txtStrong; ctx.fillText('PWM (µs)', padL + 138, 13);

    document.getElementById('chartFootnote').innerText =
      `Evolução temporal de PWM e Frequência ao longo de ${maxT.toFixed(1)} segundos.`;
  }

  function baixarCSV() {
    if (testSamples.length === 0 && !espOnline) {
      showToast('Não há dados gravados para exportar.', true);
      return;
    }

    // Se conectado à ESP32, usa o endpoint direto (mais confiável em celulares Android/iOS)
    if (espOnline) {
      const a = document.createElement('a');
      a.href = '/api/debug/csv';
      a.download = 'teste_debug_pwm_freq.csv';
      document.body.appendChild(a);
      a.click();
      document.body.removeChild(a);
      showToast('Download do arquivo teste_debug_pwm_freq.csv iniciado.');
      return;
    }

    // Fallback offline via Blob (caso já tenha desconectado do AP da ESP32)
    let csv = 'tempo_s,pwm_us,pwm_pct,frequencia_hz,acel_x_g,acel_y_g,acel_z_g,ponto_marcado\n';
    testSamples.forEach(s => {
      csv += `${s.t.toFixed(1)},${s.pwm},${s.pct.toFixed(1)},${s.freq.toFixed(1)},${s.gx.toFixed(2)},${s.gy.toFixed(2)},${s.gz.toFixed(2)},${s.m}\n`;
    });
    const blob = new Blob([csv], { type: 'text/csv;charset=utf-8;' });
    const url = URL.createObjectURL(blob);
    const a = document.createElement('a');
    a.href = url;
    a.download = 'teste_debug_pwm_freq.csv';
    document.body.appendChild(a);
    a.click();
    document.body.removeChild(a);
    URL.revokeObjectURL(url);
    showToast('CSV exportado localmente.');
  }

  function baixarPNG() {
    if (testSamples.length === 0) {
      showToast('Sem dados para exportar o gráfico.', true);
      return;
    }
    const canvas = document.getElementById('resultChart');
    const a = document.createElement('a');
    a.href = canvas.toDataURL('image/png');
    a.download = (chartMode === 'pwm_freq') ? 'grafico_pwm_vs_frequencia.png' : 'grafico_temporal_pwm_freq.png';
    document.body.appendChild(a);
    a.click();
    document.body.removeChild(a);
    showToast('Imagem do gráfico salva em PNG.');
  }

  // ============================================================================
  // CONFIGURAÇÃO HARDWARE & WI-FI
  // ============================================================================
  function salvarConfigHardware() {
    const unlock = document.getElementById('chkUnlock2000').checked ? 1 : 0;
    const hist = parseFloat(document.getElementById('cfgHist').value) || 0.15;
    const win = parseInt(document.getElementById('cfgWin').value, 10) || 200;

    fetch(`/api/debug/config?max2000=${unlock}&hist=${hist.toFixed(2)}&win=${win}`)
      .then(r => r.json())
      .then(d => {
        maxPwm = d.maxPwm;
        document.getElementById('pwmSlider').max = maxPwm;
        document.getElementById('maxPwmLabel').innerText = maxPwm + ' µs';
        showToast(`Configuração aplicada: Teto ${d.maxPwm} µs | Histerese ±${d.histG}g | Janela ${d.winMs}ms`);
      })
      .catch(() => showToast('Falha ao atualizar configuração na ESP32.', true));
  }

  function escanearWifi() {
    showToast('Escaneando redes Wi-Fi...');
    fetch('/api/wifi/scan')
      .then(r => r.json())
      .then(d => {
        const sel = document.getElementById('wifiList');
        sel.innerHTML = '';
        (d.networks || []).forEach(n => {
          const opt = document.createElement('option');
          opt.value = n.ssid;
          opt.innerText = `${n.ssid} (${n.rssi} dBm)`;
          sel.appendChild(opt);
        });
        showToast(`${(d.networks || []).length} redes encontradas.`);
      })
      .catch(() => showToast('Não foi possível escanear agora.', true));
  }

  function conectarWifi() {
    const ssid = document.getElementById('wifiList').value;
    const pass = document.getElementById('wifiPassword').value;
    if (!ssid) { showToast('Selecione uma rede Wi-Fi primeiro.', true); return; }
    document.getElementById('wifiFeedback').innerText = `Conectando a "${ssid}"...`;
    fetch('/api/wifi/connect', {
      method: 'POST',
      headers: { 'Content-Type': 'application/json' },
      body: JSON.stringify({ ssid, password: pass })
    })
      .then(r => r.json())
      .then(d => {
        document.getElementById('wifiFeedback').innerText = d.msg || 'Atualizado.';
        showToast(d.msg || 'Conexão atualizada.');
      })
      .catch(() => showToast('Erro ao conectar Wi-Fi.', true));
  }

  // ============================================================================
  // INICIALIZAÇÃO
  // ============================================================================
  window.addEventListener('DOMContentLoaded', () => {
    const savedTheme = localStorage.getItem('adastra_debug_theme') || 'dark';
    applyTheme(savedTheme);
    pollTelemetria();
    setInterval(pollTelemetria, 250);
  });

  window.addEventListener('resize', () => {
    if (activeTab === 'resultado') desenharGrafico();
  });
</script>
</body>
</html>
)rawliteral";

#endif
