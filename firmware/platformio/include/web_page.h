#ifndef WEB_PAGE_H
#define WEB_PAGE_H

#include <Arduino.h>

const char INDEX_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="pt-BR" data-theme="dark">
<head>
  <meta charset="UTF-8">
  <meta name="viewport" content="width=device-width, initial-scale=1.0, maximum-scale=1.0, user-scalable=no">
  <title>AD ASTRA • Plataforma de Ensaios Vibratórios OBSAT (IFSC)</title>
  <style>
    /* ==========================================================================
       1. TIPOGRAFIA & VARIÁVEIS DE TEMA (AD ASTRA + IFSC)
       ========================================================================== */
    @font-face {
      font-family: 'Biondi Sans Rg';
      src: local('Biondi Sans Rg'), local('Biondi Sans'), local('BiondiSans-Regular');
      font-weight: normal;
      font-style: normal;
    }

    :root[data-theme="dark"] {
      --bg-base: #04142C;
      --bg-gradient: radial-gradient(circle at 80% 10%, #0D2D5E 0%, #04142C 65%);
      --bg-surface: #0A2144;
      --bg-surface-alt: #071936;
      --bg-sidebar: #030E21;
      --bg-header: rgba(3, 14, 33, 0.88);
      --bg-input: #05152E;
      --bg-canvas: #041126;
      --border: #1A3A6E;
      --border-highlight: #28559A;
      --text: #F8FAFC;
      --text-muted: #94A8C6;
      --primary: #1E88E5;
      --primary-bright: #42A5F5;
      --primary-contrast: #FFFFFF;
      --adastra-red: #D92323;
      --adastra-blue: #1D63B8;
      --adastra-sky: #7BB4E3;
      --ifsc-green: #32A041;
      --ifsc-green-bg: rgba(50, 160, 65, 0.16);
      --warning: #F59E0B;
      --warning-bg: rgba(245, 158, 11, 0.16);
      --danger: #ED1C24;
      --danger-bg: rgba(237, 28, 36, 0.18);
      --shadow: 0 8px 24px rgba(0, 0, 0, 0.38);
      --grid-line: #152E57;
      --sidebar-width: 270px;
    }

    :root[data-theme="light"] {
      --bg-base: #F0F4F9;
      --bg-gradient: linear-gradient(145deg, #F4F7FB 0%, #E6EEF8 100%);
      --bg-surface: #FFFFFF;
      --bg-surface-alt: #F7FAFC;
      --bg-sidebar: #082352;
      --bg-header: rgba(255, 255, 255, 0.92);
      --bg-input: #F8FAFC;
      --bg-canvas: #F8FAFD;
      --border: #D0DCEB;
      --border-highlight: #0C3C88;
      --text: #04142C;
      --text-muted: #4A607A;
      --primary: #0C3C88;
      --primary-bright: #1D63B8;
      --primary-contrast: #FFFFFF;
      --adastra-red: #D92323;
      --adastra-blue: #1D63B8;
      --adastra-sky: #7BB4E3;
      --ifsc-green: #288A36;
      --ifsc-green-bg: rgba(40, 138, 54, 0.14);
      --warning: #D97706;
      --warning-bg: rgba(217, 119, 6, 0.14);
      --danger: #D91B22;
      --danger-bg: rgba(217, 27, 34, 0.14);
      --shadow: 0 6px 18px rgba(12, 60, 136, 0.08);
      --grid-line: #DCE5F2;
      --sidebar-width: 270px;
    }

    * {
      box-sizing: border-box;
      margin: 0;
      padding: 0;
      font-family: 'Segoe UI', system-ui, -apple-system, Roboto, sans-serif;
    }

    body {
      background: var(--bg-base);
      background-image: var(--bg-gradient);
      color: var(--text);
      display: flex;
      min-height: 100vh;
      overflow-x: hidden;
      transition: background 0.25s ease, color 0.25s ease;
    }

    /* Fonte Institucional Ad Astra (Biondi Sans Rg com fallback geométrico) */
    .font-adastra {
      font-family: 'Biondi Sans Rg', 'Biondi Sans', 'Orbitron', 'Montserrat', 'Segoe UI', sans-serif;
      text-transform: uppercase;
      letter-spacing: 0.16em;
      font-weight: 800;
    }

    /* Barra Tricolor Ad Astra (Inspirada no Instagram da Equipe) */
    .tricolor-bar {
      height: 4px;
      width: 100%;
      display: flex;
    }
    .tricolor-bar .seg-red { flex: 1; background: var(--adastra-red); }
    .tricolor-bar .seg-blue { flex: 1; background: var(--adastra-blue); }
    .tricolor-bar .seg-sky { flex: 1; background: var(--adastra-sky); }

    /* ==========================================================================
       2. BARRA LATERAL (FIXA NO DESKTOP / DRAWER NO MOBILE)
       ========================================================================== */
    .sidebar {
      width: var(--sidebar-width);
      background-color: var(--bg-sidebar);
      color: #F8FAFC;
      border-right: 1px solid rgba(255, 255, 255, 0.1);
      display: flex;
      flex-direction: column;
      position: fixed;
      top: 0;
      bottom: 0;
      left: 0;
      z-index: 1000;
      transition: transform 0.3s cubic-bezier(0.4, 0, 0.2, 1);
      box-shadow: 4px 0 20px rgba(0, 0, 0, 0.3);
    }

    .sidebar-header {
      padding: 18px 18px 16px;
      border-bottom: 1px solid rgba(255, 255, 255, 0.1);
      display: flex;
      align-items: center;
      gap: 13px;
    }

    .logo-adastra-wrap {
      width: 50px;
      height: 50px;
      border-radius: 12px;
      background: radial-gradient(circle, rgba(123, 180, 227, 0.22) 0%, rgba(255, 255, 255, 0.05) 100%);
      border: 1px solid rgba(123, 180, 227, 0.35);
      display: flex;
      align-items: center;
      justify-content: center;
      padding: 4px;
      flex-shrink: 0;
    }

    .logo-adastra-wrap img {
      width: 100%;
      height: 100%;
      object-fit: contain;
      filter: drop-shadow(0 2px 4px rgba(0, 0, 0, 0.5));
    }

    .brand-title {
      font-size: 1.02rem;
      color: #FFFFFF;
      line-height: 1.25;
    }

    .brand-sub {
      font-size: 0.72rem;
      color: #7BB4E3;
      font-weight: 600;
      letter-spacing: 0.04em;
      margin-top: 2px;
    }

    /* Aviso de Bloqueio na Sidebar durante o Ensaio */
    .nav-lock-banner {
      display: none;
      margin: 12px 12px 0;
      padding: 10px 12px;
      border-radius: 8px;
      background: rgba(237, 28, 36, 0.22);
      border: 1px solid #ED1C24;
      color: #FCA5A5;
      font-size: 0.76rem;
      font-weight: 600;
      line-height: 1.35;
      text-align: center;
    }

    .nav-list {
      list-style: none;
      padding: 16px 12px;
      display: flex;
      flex-direction: column;
      gap: 6px;
      flex-grow: 1;
    }

    .nav-item {
      display: flex;
      align-items: center;
      gap: 12px;
      padding: 12px 14px;
      border-radius: 9px;
      color: #B6C8E2;
      cursor: pointer;
      font-size: 0.9rem;
      font-weight: 500;
      transition: all 0.2s ease;
      border: 1px solid transparent;
      user-select: none;
    }

    .nav-item:hover {
      background-color: rgba(255, 255, 255, 0.07);
      color: #FFFFFF;
    }

    .nav-item.active {
      background: linear-gradient(90deg, rgba(29, 99, 184, 0.35) 0%, rgba(29, 99, 184, 0.12) 100%);
      color: #FFFFFF;
      border-color: rgba(123, 180, 227, 0.4);
      border-left: 4px solid var(--adastra-red);
      font-weight: 600;
    }

    .nav-list.locked .nav-item:not(.active) {
      opacity: 0.35;
      cursor: not-allowed;
    }

    .sidebar-footer {
      padding: 14px 16px;
      border-top: 1px solid rgba(255, 255, 255, 0.1);
      background: rgba(0, 0, 0, 0.18);
    }

    .ifsc-logo-box {
      display: flex;
      align-items: center;
      justify-content: space-between;
      margin-bottom: 10px;
      padding-bottom: 10px;
      border-bottom: 1px solid rgba(255, 255, 255, 0.08);
    }

    .ifsc-logo-box img {
      height: 32px;
      width: auto;
      object-fit: contain;
    }

    .status-pill-row {
      display: flex;
      align-items: center;
      justify-content: space-between;
      font-size: 0.76rem;
      color: #B6C8E2;
      margin-bottom: 3px;
    }

    .status-dot {
      display: inline-block;
      width: 8px;
      height: 8px;
      border-radius: 50%;
      background: #32A041;
      margin-right: 6px;
      box-shadow: 0 0 8px #32A041;
    }

    /* ==========================================================================
       3. CABEÇALHO SUPERIOR E LAYOUT PRINCIPAL
       ========================================================================== */
    .main-wrapper {
      margin-left: var(--sidebar-width);
      flex-grow: 1;
      display: flex;
      flex-direction: column;
      min-height: 100vh;
      width: calc(100% - var(--sidebar-width));
    }

    .captive-banner {
      background: linear-gradient(90deg, #0C3C88, #1D63B8);
      color: #FFFFFF;
      font-size: 0.78rem;
      padding: 7px 16px;
      display: flex;
      align-items: center;
      justify-content: space-between;
      flex-wrap: wrap;
      gap: 8px;
    }

    .top-header {
      background: var(--bg-header);
      backdrop-filter: blur(10px);
      border-bottom: 1px solid var(--border);
      padding: 13px 24px;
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
      border-radius: 8px;
      color: var(--text);
      font-size: 1.35rem;
      width: 40px;
      height: 40px;
      align-items: center;
      justify-content: center;
      cursor: pointer;
    }

    .header-actions {
      display: flex;
      align-items: center;
      gap: 10px;
    }

    .content-container {
      padding: 24px;
      max-width: 1220px;
      margin: 0 auto;
      width: 100%;
      flex-grow: 1;
    }

    /* ==========================================================================
       4. CARTÕES, KPIS, BOTÕES E FORMULÁRIOS
       ========================================================================== */
    .grid-kpi {
      display: grid;
      grid-template-columns: repeat(auto-fit, minmax(210px, 1fr));
      gap: 16px;
      margin-bottom: 22px;
    }

    .card {
      background: var(--bg-surface);
      border: 1px solid var(--border);
      border-radius: 12px;
      padding: 20px;
      box-shadow: var(--shadow);
      margin-bottom: 22px;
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
      font-size: 1.08rem;
      font-weight: 700;
      color: var(--text);
      margin-bottom: 16px;
      display: flex;
      align-items: center;
      justify-content: space-between;
      flex-wrap: wrap;
      gap: 10px;
    }

    .kpi-title {
      font-size: 0.78rem;
      color: var(--text-muted);
      text-transform: uppercase;
      letter-spacing: 0.06em;
      font-weight: 600;
      margin-bottom: 6px;
    }

    .kpi-val {
      font-size: 1.75rem;
      font-weight: 800;
      color: var(--primary-bright);
      line-height: 1.15;
    }
    :root[data-theme="light"] .kpi-val {
      color: var(--primary);
    }

    .kpi-sub {
      font-size: 0.76rem;
      color: var(--text-muted);
      margin-top: 5px;
    }

    /* Botões */
    .btn {
      padding: 10px 16px;
      border-radius: 8px;
      font-size: 0.88rem;
      font-weight: 600;
      cursor: pointer;
      border: 1px solid transparent;
      display: inline-flex;
      align-items: center;
      justify-content: center;
      gap: 8px;
      transition: all 0.2s ease;
      user-select: none;
      text-decoration: none;
    }

    .btn:disabled {
      opacity: 0.45;
      cursor: not-allowed;
      transform: none !important;
    }

    .btn-primary {
      background: linear-gradient(135deg, #1D63B8, #0077E6);
      color: #FFFFFF;
      box-shadow: 0 3px 10px rgba(0, 119, 230, 0.28);
    }
    .btn-primary:hover:not(:disabled) {
      filter: brightness(1.1);
      transform: translateY(-1px);
    }

    .btn-ifsc {
      background: var(--ifsc-green);
      color: #FFFFFF;
    }
    .btn-ifsc:hover:not(:disabled) {
      filter: brightness(1.08);
      transform: translateY(-1px);
    }

    .btn-outline {
      background: var(--bg-surface-alt);
      border-color: var(--border);
      color: var(--text);
    }
    .btn-outline:hover:not(:disabled) {
      border-color: var(--primary-bright);
    }

    .btn-theme {
      padding: 8px 12px;
      border-radius: 8px;
      background: var(--bg-surface-alt);
      border: 1px solid var(--border);
      color: var(--text);
      font-size: 0.84rem;
      font-weight: 600;
      cursor: pointer;
      display: inline-flex;
      align-items: center;
      gap: 6px;
    }

    /* Seleção de Modos de Ensaio */
    .modes-grid {
      display: grid;
      grid-template-columns: repeat(auto-fit, minmax(220px, 1fr));
      gap: 14px;
      margin-bottom: 20px;
    }

    .mode-card {
      background: var(--bg-surface-alt);
      border: 2px solid var(--border);
      border-radius: 10px;
      padding: 16px;
      cursor: pointer;
      transition: all 0.2s ease;
    }

    .mode-card:hover {
      border-color: var(--primary-bright);
    }

    .mode-card.selected {
      border-color: var(--primary-bright);
      background: rgba(29, 99, 184, 0.12);
      box-shadow: 0 0 0 3px rgba(29, 99, 184, 0.15);
    }

    .mode-tag {
      display: inline-block;
      font-size: 0.68rem;
      padding: 3px 8px;
      border-radius: 4px;
      font-weight: 700;
      text-transform: uppercase;
      margin-bottom: 8px;
    }

    /* ==========================================================================
       5. PAINEL DE EXECUÇÃO ATIVA & E-STOP (COM TRAVA DE SEGURANÇA)
       ========================================================================== */
    .running-panel {
      display: none;
      background: var(--bg-surface);
      border: 2px solid var(--adastra-red);
      border-radius: 16px;
      padding: 28px 22px;
      text-align: center;
      box-shadow: 0 0 35px rgba(217, 35, 35, 0.22);
      margin-bottom: 24px;
      position: relative;
    }

    .running-badge {
      display: inline-flex;
      align-items: center;
      gap: 8px;
      padding: 6px 14px;
      border-radius: 999px;
      background: var(--danger-bg);
      color: var(--danger);
      border: 1px solid var(--danger);
      font-size: 0.78rem;
      font-weight: 800;
      letter-spacing: 0.06em;
      text-transform: uppercase;
      margin-bottom: 12px;
    }

    .timer-giant {
      font-size: 4.2rem;
      font-weight: 900;
      color: var(--text);
      font-family: 'Courier New', Consolas, monospace;
      letter-spacing: 2px;
      line-height: 1.1;
    }

    .progress-track {
      width: 100%;
      max-width: 520px;
      height: 10px;
      background: var(--bg-input);
      border: 1px solid var(--border);
      border-radius: 99px;
      margin: 14px auto 20px;
      overflow: hidden;
    }

    .progress-fill {
      height: 100%;
      width: 0%;
      background: linear-gradient(90deg, var(--adastra-blue), var(--ifsc-green));
      transition: width 0.35s ease;
    }

    .live-telemetry-box {
      background: var(--bg-surface-alt);
      border: 1px solid var(--border);
      padding: 14px;
      border-radius: 10px;
    }

    .estop-bar {
      margin-top: 24px;
      display: flex;
      flex-direction: column;
      align-items: center;
      gap: 10px;
    }

    .btn-estop {
      background: linear-gradient(135deg, #ED1C24, #B91C1C);
      color: #FFFFFF;
      font-size: 1.2rem;
      font-weight: 900;
      padding: 18px 38px;
      border-radius: 14px;
      border: 3px solid #FCA5A5;
      box-shadow: 0 0 28px rgba(237, 28, 36, 0.55);
      cursor: pointer;
      letter-spacing: 0.05em;
      animation: pulseEstop 1.4s infinite;
      width: 100%;
      max-width: 460px;
    }

    @keyframes pulseEstop {
      0% { transform: scale(1); box-shadow: 0 0 20px rgba(237, 28, 36, 0.5); }
      50% { transform: scale(1.025); box-shadow: 0 0 34px rgba(237, 28, 36, 0.85); }
      100% { transform: scale(1); box-shadow: 0 0 20px rgba(237, 28, 36, 0.5); }
    }

    /* ==========================================================================
       6. FORMULÁRIOS, TABELAS E BADGES (VERDE IFSC PARA APROVADO)
       ========================================================================== */
    .form-group {
      margin-bottom: 15px;
    }
    label {
      display: block;
      font-size: 0.82rem;
      font-weight: 600;
      color: var(--text-muted);
      margin-bottom: 6px;
    }
    input, select, textarea {
      width: 100%;
      background: var(--bg-input);
      border: 1px solid var(--border);
      border-radius: 8px;
      padding: 10px 13px;
      color: var(--text);
      font-size: 0.9rem;
      outline: none;
      transition: border-color 0.2s;
    }
    input:focus, select:focus, textarea:focus {
      border-color: var(--primary-bright);
    }

    table {
      width: 100%;
      border-collapse: collapse;
      margin-top: 10px;
      font-size: 0.86rem;
    }
    th, td {
      border: 1px solid var(--border);
      padding: 10px 12px;
      text-align: left;
    }
    th {
      background: var(--bg-surface-alt);
      color: var(--text);
      font-weight: 700;
    }

    .badge-status {
      display: inline-flex;
      align-items: center;
      gap: 4px;
      padding: 4px 10px;
      border-radius: 999px;
      font-size: 0.74rem;
      font-weight: 700;
    }
    .badge-aprovado {
      background: var(--ifsc-green-bg);
      color: var(--ifsc-green);
      border: 1px solid var(--ifsc-green);
    }
    .badge-ressalvas {
      background: var(--warning-bg);
      color: var(--warning);
      border: 1px solid var(--warning);
    }
    .badge-reprovado {
      background: var(--danger-bg);
      color: var(--danger);
      border: 1px solid var(--danger);
    }

    .chart-canvas {
      width: 100%;
      height: 240px;
      background: var(--bg-canvas);
      border: 1px solid var(--border);
      border-radius: 8px;
      display: block;
    }

    .tab-section { display: none; }
    .tab-section.active { display: block; }

    /* Toast de Notificação */
    .toast-box {
      position: fixed;
      bottom: 22px;
      right: 22px;
      background: #082352;
      color: #FFFFFF;
      border-left: 4px solid var(--ifsc-green);
      padding: 13px 18px;
      border-radius: 10px;
      box-shadow: 0 10px 25px rgba(0,0,0,0.45);
      font-size: 0.88rem;
      font-weight: 600;
      z-index: 2000;
      display: none;
      max-width: 360px;
    }

    .backdrop {
      display: none;
      position: fixed;
      inset: 0;
      background: rgba(0, 0, 0, 0.65);
      z-index: 900;
      backdrop-filter: blur(2px);
    }

    @media (max-width: 900px) {
      .sidebar { transform: translateX(-100%); }
      .sidebar.open { transform: translateX(0); }
      .backdrop.open { display: block; }
      .main-wrapper { margin-left: 0; width: 100%; }
      .mobile-menu-btn { display: inline-flex; }
      .timer-giant { font-size: 3.1rem; }
      .content-container { padding: 16px; }
      .top-header { padding: 12px 16px; }
      .hide-mobile { display: none; }
    }
  </style>
</head>
<body>

<div class="backdrop" id="backdrop" onclick="closeSidebar()"></div>
<div class="toast-box" id="toastBox"></div>

<!-- ================= BARRA LATERAL (AD ASTRA + IFSC) ================= -->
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
      <div class="brand-sub">BANCADA INERCIAL OBSAT</div>
    </div>
  </div>

  <div class="nav-lock-banner" id="navLockBanner">
    🔒 <b>ENSAIO EM EXECUÇÃO</b><br>
    Troca de abas bloqueada para manter o E-STOP acessível.
  </div>

  <ul class="nav-list" id="navList">
    <li class="nav-item active" data-tab="dashboard" onclick="switchTab('dashboard')">
      <span>📊</span> Dashboard Geral
    </li>
    <li class="nav-item" data-tab="controle" onclick="switchTab('controle')">
      <span>🎮</span> Controle de Ensaio
    </li>
    <li class="nav-item" data-tab="analise" onclick="switchTab('analise')">
      <span>📈</span> Análise, FFT & Laudo
    </li>
    <li class="nav-item" data-tab="historico" onclick="switchTab('historico')">
      <span>📋</span> Histórico & Nuvem
    </li>
    <li class="nav-item" data-tab="rede" onclick="switchTab('rede')">
      <span>⚙️</span> Rede Wi-Fi & ESP32
    </li>
  </ul>

  <div class="sidebar-footer">
    <div class="ifsc-logo-box">
      <img src="data:image/png;base64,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" alt="Logo IFSC">
      <span style="font-size:0.68rem; color:#7BB4E3; font-weight:700;">6ª FASE MECATRÔNICA</span>
    </div>
    <div class="status-pill-row">
      <span><span class="status-dot" id="connDot"></span><b id="connText">ESP32: Conectada</b></span>
      <span id="sidebarStateBadge" style="color:#32A041; font-weight:700;">STANDBY</span>
    </div>
    <div class="status-pill-row">
      <span>AP: <code>192.168.4.1</code></span>
      <span><code>bancada.local</code></span>
    </div>
  </div>
</aside>

<!-- ================= ÁREA PRINCIPAL ================= -->
<div class="main-wrapper">
  <!-- Faixa superior tricolor Ad Astra -->
  <div class="tricolor-bar">
    <div class="seg-red"></div><div class="seg-blue"></div><div class="seg-sky"></div>
  </div>

  <!-- Dica de Captive Portal / Acesso Direto -->
  <div class="captive-banner" id="captiveBanner">
    <span>📡 <b>Rede Local Bancada-OBSAT:</b> Acesse pelo navegador em <b>http://bancada.local</b> ou <b>http://192.168.4.1</b></span>
    <button onclick="document.getElementById('captiveBanner').style.display='none'" style="background:rgba(255,255,255,0.18); border:none; color:#fff; padding:2px 8px; border-radius:4px; cursor:pointer; font-size:0.75rem;">✕ Fechar</button>
  </div>

  <header class="top-header">
    <div style="display:flex; align-items:center; gap:12px;">
      <button class="mobile-menu-btn" id="mobileMenuBtn" onclick="toggleSidebar()" title="Menu">☰</button>
      <div>
        <h2 style="font-size:1.12rem; font-weight:700;" id="pageTitle">Dashboard Geral</h2>
        <div style="font-size:0.73rem; color:var(--text-muted);" class="hide-mobile">Qualificação Estrutural de CubeSats 1U • 0 a 233 Hz</div>
      </div>
    </div>

    <div class="header-actions">
      <button class="btn-theme" onclick="toggleTheme()" id="themeBtn" title="Alternar Tema Claro/Escuro">
        <span id="themeIcon">☀️</span> <span id="themeLabel" class="hide-mobile">Tema Claro</span>
      </button>
      <button class="btn btn-primary" id="btnQuickObsat" onclick="dispararObsatRapido()">
        🚀 <span class="hide-mobile">Disparo</span> OBSAT (230 Hz)
      </button>
    </div>
  </header>

  <div class="content-container">

    <!-- ================= 1. ABA DASHBOARD GERAL ================= -->
    <section id="tab-dashboard" class="tab-section active">
      <div class="grid-kpi">
        <div class="card card-accent-top">
          <div class="kpi-title">Status da Bancada</div>
          <div class="kpi-val" id="dashState" style="color:var(--ifsc-green);">PRONTA</div>
          <div class="kpi-sub">ESC Armada (1000 µs) • Sincronizada com LCD</div>
        </div>
        <div class="card card-accent-top">
          <div class="kpi-title">Frequência Atual / Última</div>
          <div class="kpi-val" id="dashFreq">0.0 Hz</div>
          <div class="kpi-sub">Alvo normativo OBSAT: 230.0 Hz</div>
        </div>
        <div class="card card-accent-top">
          <div class="kpi-title">Aceleração Pico (Eixo Z)</div>
          <div class="kpi-val" id="dashGZ">0.00 g</div>
          <div class="kpi-sub">ADXL345 I2C (400 kHz • ODR 1 kHz)</div>
        </div>
        <div class="card card-accent-top">
          <div class="kpi-title">Último Parecer Técnico</div>
          <div class="kpi-val" id="dashLastStatus" style="color:var(--ifsc-green); font-size:1.4rem;">APROVADO</div>
          <div class="kpi-sub" id="dashLastNotes">Sem anomalias estruturais registradas</div>
        </div>
      </div>

      <div class="card">
        <div class="card-title">
          <span>🛰️ Painel de Operação & Qualificação OBSAT — Equipe Ad Astra</span>
          <img id="dashIfscLogo" src="data:image/png;base64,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" alt="IFSC" style="height:30px;">
        </div>
        <p style="color:var(--text-muted); font-size:0.92rem; line-height:1.55; margin-bottom:18px;">
          Esta plataforma embarcada permite o comando remoto da bancada vibratória, monitoramento triaxial em tempo real ($A_X, A_Y, A_Z$), processamento espectral via <b>Transformada Rápida de Fourier (FFT)</b> calculada diretamente no seu dispositivo e emissão de laudos estruturais com persistência local (<code>.CSV</code>) e em nuvem (<b>Google Planilhas</b>).
        </p>
        <div style="display:flex; flex-wrap:wrap; gap:12px;">
          <button class="btn btn-primary" onclick="dispararObsatRapido()">▶ Executar Ensaio Normativo OBSAT (230 Hz / 60s)</button>
          <button class="btn btn-outline" onclick="switchTab('controle')">🎛️ Configurar Ensaio Customizado</button>
          <button class="btn btn-outline" onclick="switchTab('analise')">📈 Ver Última Análise & FFT</button>
        </div>
      </div>

      <div class="grid-kpi">
        <div class="card">
          <div class="kpi-title">Pulso PWM da ESC</div>
          <div class="kpi-val" id="dashPWM" style="font-size:1.45rem;">1000 µs</div>
          <div class="kpi-sub">Faixa segura: 1000 a 1750 µs (GPIO 13)</div>
        </div>
        <div class="card">
          <div class="kpi-title">Decomposição Lateral (X / Y)</div>
          <div class="kpi-val" id="dashXY" style="font-size:1.35rem;">X: 0.00g | Y: 0.00g</div>
          <div class="kpi-sub">Monitoramento de vibração transversal</div>
        </div>
        <div class="card">
          <div class="kpi-title">Ensaios Arquivados</div>
          <div class="kpi-val" id="dashHistCount" style="font-size:1.45rem;">0</div>
          <div class="kpi-sub">Armazenados no banco do navegador</div>
        </div>
      </div>
    </section>

    <!-- ================= 2. ABA CONTROLE DE ENSAIO ================= -->
    <section id="tab-controle" class="tab-section">
      <!-- PAINEL DE EXECUÇÃO ATIVA (BLOQUEIA TROCA DE ABAS) -->
      <div class="running-panel" id="runningPanel">
        <div class="running-badge">
          <span>⚡ ENSAIO VIBRATÓRIO EM ANDAMENTO • MALHA FECHADA ATIVA</span>
        </div>
        <div style="font-size:0.88rem; color:var(--text-muted); margin-bottom:4px;">
          Modo: <b id="liveModeName" style="color:var(--text);">OBSAT</b> • Setpoint Dinâmico: <b id="liveSetpoint" style="color:var(--primary-bright);">230.0 Hz</b>
        </div>

        <div class="timer-giant" id="liveTimer">01:00</div>

        <div class="progress-track">
          <div class="progress-fill" id="liveProgress"></div>
        </div>

        <!-- TELEMETRIA TRIAXIAL AO VIVO -->
        <div class="grid-kpi" style="margin-bottom: 8px;">
          <div class="live-telemetry-box">
            <div class="kpi-title">Frequência Medida</div>
            <div style="font-size:1.65rem; font-weight:800; color:var(--text);" id="liveFreq">0.0 Hz</div>
            <div class="kpi-sub" id="livePWM">PWM: 1000 µs</div>
          </div>
          <div class="live-telemetry-box">
            <div class="kpi-title">Eixo X (Lateral)</div>
            <div style="font-size:1.65rem; font-weight:800; color:var(--adastra-red);" id="liveGX">0.00 g</div>
            <div class="kpi-sub">Cisalhamento X</div>
          </div>
          <div class="live-telemetry-box">
            <div class="kpi-title">Eixo Y (Longitudinal)</div>
            <div style="font-size:1.65rem; font-weight:800; color:var(--primary-bright);" id="liveGY">0.00 g</div>
            <div class="kpi-sub">Cisalhamento Y</div>
          </div>
          <div class="live-telemetry-box">
            <div class="kpi-title">Eixo Z (Vertical Mesa)</div>
            <div style="font-size:1.65rem; font-weight:800; color:var(--ifsc-green);" id="liveGZ">0.00 g</div>
            <div class="kpi-sub">Excitação Principal</div>
          </div>
        </div>

        <div class="estop-bar">
          <button class="btn-estop" onclick="acionarEstopWeb()">
            🛑 PARADA DE EMERGÊNCIA (E-STOP)
          </button>
          <span style="font-size:0.78rem; color:var(--text-muted);">
            Corta imediatamente o pulso PWM da ESC para 1000 µs (0%) • Navegação travada por segurança
          </span>
        </div>
      </div>

      <!-- CONFIGURAÇÃO DO PERFIL DE ENSAIO -->
      <div id="setupEnsaioCard">
        <div class="card card-accent-top">
          <div class="card-title">
            <span>Selecione o Perfil de Excitação da Bancada</span>
            <span style="font-size:0.78rem; color:var(--text-muted);">Sincronizado com a FSM do Display LCD 16x2</span>
          </div>

          <div class="modes-grid">
            <div class="mode-card selected" id="modeCardOBSAT" onclick="selectMode('OBSAT')">
              <span class="mode-tag" style="background:var(--ifsc-green-bg); color:var(--ifsc-green);">NORMATIVO</span>
              <h3 style="font-size:1.05rem; margin-bottom:4px;">OBSAT Padrão</h3>
              <p style="color:var(--text-muted); font-size:0.82rem;">Patamar fixo em <b>230 Hz</b> durante <b>60 segundos</b> conforme edital da competição.</p>
            </div>

            <div class="mode-card" id="modeCardFIXA" onclick="selectMode('FIXA')">
              <span class="mode-tag" style="background:rgba(29,99,184,0.18); color:var(--primary-bright);">CUSTOM</span>
              <h3 style="font-size:1.05rem; margin-bottom:4px;">Frequência Fixa</h3>
              <p style="color:var(--text-muted); font-size:0.82rem;">Permite parametrizar a frequência alvo (10–250 Hz) e o tempo de exposição.</p>
            </div>

            <div class="mode-card" id="modeCardRAMPA" onclick="selectMode('RAMPA')">
              <span class="mode-tag" style="background:var(--warning-bg); color:var(--warning);">VARREDURA</span>
              <h3 style="font-size:1.05rem; margin-bottom:4px;">Rampa Progressiva</h3>
              <p style="color:var(--text-muted); font-size:0.82rem;">Varredura 70% subida (20 Hz até Fmáx) e 30% desaceleração controlada.</p>
            </div>

            <div class="mode-card" id="modeCardRANDOM" onclick="selectMode('RANDOM')">
              <span class="mode-tag" style="background:var(--danger-bg); color:var(--adastra-red);">MULTIPATAMAR</span>
              <h3 style="font-size:1.05rem; margin-bottom:4px;">Degraus (Random)</h3>
              <p style="color:var(--text-muted); font-size:0.82rem;">Saltos automáticos a cada 5s entre 7 patamares (40 a 230 Hz).</p>
            </div>
          </div>

          <div id="customParamsArea" style="display:none; border-top:1px solid var(--border); padding-top:18px; margin-top:8px;">
            <div style="display:grid; grid-template-columns:repeat(auto-fit, minmax(240px, 1fr)); gap:18px;">
              <div class="form-group">
                <label>Frequência Alvo: <b id="valFreqSlider" style="color:var(--primary-bright); font-size:1rem;">230</b> Hz</label>
                <input type="range" min="10" max="250" step="5" value="230" id="sliderFreq" oninput="document.getElementById('valFreqSlider').innerText = this.value">
                <div style="display:flex; justify-content:space-between; font-size:0.72rem; color:var(--text-muted); margin-top:4px;">
                  <span>10 Hz</span><span>130 Hz</span><span>230 Hz (OBSAT)</span><span>250 Hz</span>
                </div>
              </div>
              <div class="form-group">
                <label>Duração do Ensaio: <b id="valTimeSlider" style="color:var(--primary-bright); font-size:1rem;">60</b> segundos</label>
                <input type="range" min="15" max="300" step="15" value="60" id="sliderTime" oninput="document.getElementById('valTimeSlider').innerText = this.value">
                <div style="display:flex; justify-content:space-between; font-size:0.72rem; color:var(--text-muted); margin-top:4px;">
                  <span>15 s</span><span>60 s (1 min)</span><span>180 s</span><span>300 s (5 min)</span>
                </div>
              </div>
            </div>
          </div>

          <div style="display:flex; flex-wrap:wrap; justify-content:space-between; align-items:center; gap:14px; margin-top:18px; padding-top:16px; border-top:1px solid var(--border);">
            <label style="display:flex; align-items:center; gap:8px; cursor:pointer; margin:0; font-size:0.86rem; color:var(--text);">
              <input type="checkbox" id="chkFastSim" style="width:18px; height:18px;">
              <span>⚡ Ensaio Rápido de Demonstração (6 segundos)</span>
            </label>
            <button class="btn btn-primary" style="padding:12px 24px; font-size:0.96rem;" onclick="iniciarEnsaioWeb()">
              ▶ Iniciar Ensaio na Bancada
            </button>
          </div>
        </div>
      </div>
    </section>

    <!-- ================= 3. ABA ANÁLISE, FFT & RELATÓRIOS ================= -->
    <section id="tab-analise" class="tab-section">
      <div class="grid-kpi">
        <div class="card card-accent-top">
          <div class="kpi-title">Pico Fundamental (FFT)</div>
          <div class="kpi-val" id="postFreq">230.0 Hz</div>
          <div class="kpi-sub">Média temporal: <b id="postFreqMedia">229.8 Hz</b></div>
        </div>
        <div class="card card-accent-top">
          <div class="kpi-title">Picos Triaxiais (X, Y, Z)</div>
          <div class="kpi-val" style="font-size:1.12rem;" id="postTriaxial">
            X: 0.48g | Y: 0.39g | Z: 4.52g
          </div>
          <div class="kpi-sub">Resultante: <b id="postResG" style="color:var(--ifsc-green);">4.56 g</b></div>
        </div>
        <div class="card card-accent-top">
          <div class="kpi-title">Energia Vibratória (RMS)</div>
          <div class="kpi-val" id="postRMS">3.20 g</div>
          <div class="kpi-sub">Janela FFT: <span id="postSamplesCount">1024</span> pts (1 kHz)</div>
        </div>
        <div class="card card-accent-top">
          <div class="kpi-title">Diagnóstico Dinâmico</div>
          <div class="kpi-val" style="font-size:1.1rem; color:var(--ifsc-green);" id="postDiagnostic">🟢 ESTABILIDADE ALTA</div>
          <div class="kpi-sub" id="postDiagSub">Harmônicos dentro da tolerância</div>
        </div>
      </div>

      <!-- GRÁFICO 1: SÉRIE TEMPORAL TRIAXIAL -->
      <div class="card">
        <div class="card-title">
          <span>1. Série Temporal de Aceleração ($A_X, A_Y, A_Z$ ao longo do ensaio)</span>
          <span style="font-size:0.78rem; color:var(--text-muted);" id="timeChartMeta">Amostragem consolidada (10 Hz)</span>
        </div>
        <canvas id="chartTime" width="960" height="240" class="chart-canvas"></canvas>
        <div style="display:flex; flex-wrap:wrap; gap:18px; justify-content:center; margin-top:10px; font-size:0.8rem;">
          <span style="color:#32A041; font-weight:700;">■ Eixo Z (Vertical Principal - Mesa)</span>
          <span style="color:#D92323; font-weight:600;">■ Eixo X (Lateral)</span>
          <span style="color:#38BDF8; font-weight:600;">■ Eixo Y (Longitudinal)</span>
        </div>
      </div>

      <!-- GRÁFICO 2: ESPECTRO DE FREQUÊNCIAS (FFT CALCULADA EM JAVASCRIPT) -->
      <div class="card">
        <div class="card-title">
          <span>2. Espectro de Frequências — FFT Radix-2 (Janela de Hann • 0 a 300 Hz)</span>
          <button class="btn btn-outline" style="padding:5px 10px; font-size:0.76rem;" onclick="carregarDadosPosEnsaio()">🔄 Recalcular FFT</button>
        </div>
        <canvas id="chartFFT" width="960" height="230" class="chart-canvas"></canvas>
        <div style="display:flex; justify-content:space-between; flex-wrap:wrap; font-size:0.76rem; color:var(--text-muted); margin-top:8px;">
          <span>Processado no navegador (Cooley-Tukey Radix-2 + Remoção DC + Janela de Hann)</span>
          <span id="fftCalcTime">Tempo de cálculo JS: 1.4 ms</span>
        </div>
      </div>

      <!-- FORMULÁRIO DE EMISSÃO DE LAUDO TÉCNICO -->
      <div class="card card-accent-top">
        <div class="card-title">
          <span>📝 Emissão de Laudo Técnico de Qualificação (CubeSat / OBSAT)</span>
          <span class="badge-status badge-aprovado" id="previewBadgeVerdict">🟢 APROVADO (IFSC)</span>
        </div>

        <div style="display:grid; grid-template-columns:repeat(auto-fit, minmax(220px, 1fr)); gap:15px;">
          <div class="form-group">
            <label>ID do Ensaio</label>
            <input type="text" id="reportId" value="ENS-01" readonly>
          </div>
          <div class="form-group">
            <label>Operador Responsável</label>
            <select id="reportOperator">
              <option value="Gaby (Ad Astra)">Gaby (Ad Astra)</option>
              <option value="Laura (Ad Astra)">Laura (Ad Astra)</option>
              <option value="Lucas (Ad Astra)">Lucas (Ad Astra)</option>
              <option value="Equipe Ad Astra / IFSC">Equipe Ad Astra / IFSC</option>
            </select>
          </div>
          <div class="form-group">
            <label>Carga Útil / Subsistema</label>
            <input type="text" id="reportPayload" value="CubeSat 1U - Estrutura & Payloads">
          </div>
          <div class="form-group">
            <label>Parecer Técnico Pós-Vibração</label>
            <select id="reportStatus" onchange="atualizarPreviewBadge(this.value)">
              <option value="Aprovado">🟢 Aprovado (Integridade Total)</option>
              <option value="Ressalvas">🟡 Aprovado com Ressalvas</option>
              <option value="Reprovado">🔴 Reprovado (Falha Estrutural)</option>
            </select>
          </div>
        </div>

        <div class="form-group">
          <label>Anotações Técnicas, Inspeção Visual & Anomalias Observadas</label>
          <textarea id="reportNotes" rows="3" placeholder="Ex: Fixadores M3 íntegros, ausência de folgas mecânicas ou trincas de solda após 60s a 230 Hz."></textarea>
        </div>

        <div style="display:flex; flex-wrap:wrap; gap:12px; justify-content:flex-end; margin-top:10px;">
          <button class="btn btn-outline" onclick="exportarCSVAtual()">📥 Baixar Relatório + FFT (.CSV)</button>
          <button class="btn btn-outline" onclick="sincronizarPlanilhaNuvem()">☁️ Enviar para Google Planilhas</button>
          <button class="btn btn-ifsc" onclick="salvarEnsaioNoHistorico()">💾 Arquivar Laudo no Histórico</button>
        </div>
      </div>
    </section>

    <!-- ================= 4. ABA HISTÓRICO & NUVEM ================= -->
    <section id="tab-historico" class="tab-section">
      <div class="card card-accent-top">
        <div class="card-title">
          <span>📋 Histórico de Ensaios Realizados (Local & Google Planilhas)</span>
          <div style="display:flex; flex-wrap:wrap; gap:8px;">
            <button class="btn btn-outline" onclick="carregarHistoricoNuvem()">☁️ Buscar Testes do Google Planilhas</button>
            <button class="btn btn-outline" onclick="exportarTudoCSV()">📥 Exportar Tabela (.CSV)</button>
          </div>
        </div>

        <div style="overflow-x:auto;">
          <table id="historyTable">
            <thead>
              <tr>
                <th>ID</th>
                <th>Data / Hora</th>
                <th>Modo</th>
                <th>Freq. Média</th>
                <th>Pico FFT</th>
                <th>Pico Z (g)</th>
                <th>Resultante</th>
                <th>Operador</th>
                <th>Parecer</th>
                <th>Origem</th>
                <th>Observações</th>
              </tr>
            </thead>
            <tbody></tbody>
          </table>
        </div>
      </div>
    </section>

    <!-- ================= 5. ABA REDE WI-FI & ESP32 ================= -->
    <section id="tab-rede" class="tab-section">
      <div class="card card-accent-top">
        <div class="card-title">
          <span>🌐 Conexão Wi-Fi da ESP32 (Modo Híbrido AP + STA) & Google Planilhas</span>
          <span class="badge-status badge-aprovado" id="wifiStaBadge">AP Ativo: Bancada-OBSAT</span>
        </div>
        <p style="color:var(--text-muted); font-size:0.88rem; line-height:1.5; margin-bottom:18px;">
          A ESP32 mantém permanentemente a rede local <b>Bancada-OBSAT</b> (com <i>Captive Portal</i> em <code>192.168.4.1</code> e <code>http://bancada.local</code>). Para salvar relatórios ou consultar testes anteriores no <b>Google Planilhas</b>, conecte a placa a uma rede Wi-Fi com internet abaixo:
        </p>

        <div style="display:grid; grid-template-columns:repeat(auto-fit, minmax(250px, 1fr)); gap:16px;">
          <div class="form-group">
            <label style="display:flex; justify-content:space-between;">
              <span>Rede Wi-Fi (SSID)</span>
              <a href="javascript:void(0)" onclick="escanearRedesWifi()" style="color:var(--primary-bright); text-decoration:none; font-size:0.78rem;">🔍 Escanear Redes</a>
            </label>
            <select id="wifiList" onchange="if(this.value==='_custom'){document.getElementById('customSsidGroup').style.display='block';}else{document.getElementById('customSsidGroup').style.display='none';}">
              <option value="IFSC-Academico">IFSC-Academico (-54 dBm)</option>
              <option value="Hotspot-AdAstra">Hotspot-AdAstra (-41 dBm)</option>
              <option value="Visitantes-IFSC">Visitantes-IFSC (-68 dBm)</option>
              <option value="_custom">+ Digitar outro SSID manualmente...</option>
            </select>
          </div>

          <div class="form-group" id="customSsidGroup" style="display:none;">
            <label>Digite o SSID da Rede</label>
            <input type="text" id="wifiCustomSsid" placeholder="Nome exato da rede Wi-Fi">
          </div>

          <div class="form-group">
            <label>Senha do Wi-Fi (WPA2)</label>
            <input type="password" id="wifiPassword" placeholder="Digite a senha da rede">
          </div>
        </div>

        <div class="form-group">
          <label>URL do App da Web (Google Apps Script Webhook — termina em <code>/exec</code>)</label>
          <input type="text" id="webhookUrl" placeholder="https://script.google.com/macros/s/AKfycb.../exec">
          <div style="font-size:0.75rem; color:var(--text-muted); margin-top:4px;">
            O código pronto do Google Apps Script encontra-se em <code>software/web_simulator/google_sheets_webhook.gs</code>.
          </div>
        </div>

        <div style="display:flex; flex-wrap:wrap; gap:12px; align-items:center;">
          <button class="btn btn-primary" onclick="conectarWifiESP32()">
            📡 Conectar ESP32 ao Wi-Fi & Salvar Nuvem
          </button>
          <span id="wifiConnectFeedback" style="font-size:0.84rem; color:var(--text-muted);"></span>
        </div>
      </div>

      <div class="card">
        <div class="card-title">🔧 Diagnóstico em Tempo Real do Microcontrolador (ESP32 Dual-Core)</div>
        <div class="grid-kpi" style="margin-bottom:0;">
          <div>
            <div class="kpi-title">Memória RAM (Heap Livre)</div>
            <div style="font-size:1.35rem; font-weight:700;" id="diagHeap">268 KB</div>
            <div class="kpi-sub">Buffers FFT + Temporal: ~11 KB</div>
          </div>
          <div>
            <div class="kpi-title">IP na Rede Externa (STA)</div>
            <div style="font-size:1.35rem; font-weight:700; color:var(--primary-bright);" id="diagStaIp">Desconectado</div>
            <div class="kpi-sub">IP do Ponto de Acesso: 192.168.4.1</div>
          </div>
          <div>
            <div class="kpi-title">Barramento Inercial I2C</div>
            <div style="font-size:1.35rem; font-weight:700; color:var(--ifsc-green);">400 kHz OK</div>
            <div class="kpi-sub">ADXL345 (0x53) + LCD 16x2 (0x27)</div>
          </div>
          <div>
            <div class="kpi-title">Arquitetura de Núcleos</div>
            <div style="font-size:1.35rem; font-weight:700;">Core 0: Web | Core 1: RT</div>
            <div class="kpi-sub">Laço de 1 kHz isolado do Wi-Fi</div>
          </div>
        </div>
      </div>
    </section>

  </div>
</div>

<!-- ==========================================================================
     SCRIPT PRINCIPAL DA PLATAFORMA (CONTROLE, FFT RADIX-2, CANVAS & NUVEM)
     ========================================================================== -->
<script>
  // Logos do IFSC em Base64 para alternância automática entre Tema Escuro e Tema Claro
  const LOGO_IFSC_WHITE = "data:image/png;base64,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";
  const LOGO_IFSC_DARK  = "data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAALoAAABACAMAAACa2Z28AAAAwFBMVEUAAAA0mC8AAAA4ojMAAAAAAAAAAAAAAAAAAAAAAADMDA81mC8zlS4zly9VqlUzli4A/wA3ljA9fz0AfwC2AQE4jRw1mTD/AADHDA/IDA4zly/JDQ8zfxkyoy0zoDLDCg1/AADLCg8zjCx//39/f3+9FRJmZjPBERGiIhdItiRFoi5VVVU/vz+qOBw5oTTODg7JCw9/fwDJEBAzZjMAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAB8QtolAAAAQHRSTlMA+vb+0rFxL49R/LFsTgMuAQ4EAgQJzgJuzo6wCg1xGAI5DgICRgU6FgcLAwQJMVqFAo8FAAAAAAAAAAAAAAAAwN/U1QAABEVJREFUeNrtmQtz2zYMgGGaAEjHiqLEs/NY27Rr92r3/v//bXiQlu04Xbpzz1JPuItFQRD1EYJAEgGYZJJJJpnk87JZrVYba10VOWwPVVb2+yjwRzEHzL6BN3/c3r7VBnTvOpVXou6KvBuyz28XKg+rK1jOZy4X0K1Lc9bAx2GTLxZ3v8FFRZ9BW5vzJVwPNVoWVW730GdDR++dLm4fG/qfW/TFeL0+OvS3W/KHcaHD5vGuov80NvTNm7uaYBR9bqLJsbSGiw6P8PPfAv/wAX6E5qLIErr72m7hZtALsFEuG39ZirzWnw7apcvrBv66rDLU5dclNPMqjcR6jfBu+D4X9J1U0meY7yb0CX1CHyJ6Mzr0+TGvfz989B/6dZZsQu8L+nx9fQUjqGW0VQBeldbv3U4J4wpGJ796XeOfofLdQFurFuv2aDFD1O/VMkYA1B/gmAAohoCMIcgxcA4EwduQYnbzJArREIhKmuRP1HaIcr8Zsxwi6g17CjZL6VgvBPqCz3R+pJih/UjnQs0BIQt4DIzGEZlEH70NGLKZC6QSCzKacSGwAaEAySFKXza8VPSu0CFYF6qXC/RFyfHpLkm7Mw8buvWnPslyop7pH1LRWQcZzUTb5DyVxO9wCzHIe4qoNjnIC3oh+vIF6ClEQ6cQ7aX+F7o/26Ci6Xt0ZOYyuGQ99grrIgVOfjwNugEorYX6y9DRn10OMniUj0VegoV2eS/2ZQTziwZX9Aeqk06HLk/hQmt0/wNdxF5bSlTQaVdhI7Dh5Kz3nwxdCJLRFpYXBQx6B/mZWNc+dxUWWmivRVqn+kwNRzMMlxh+im6k/lE6GAcP2YPPFLfopOPcQbcRS0YiwpoRnkuO26pFKWbMjhUzPDmW7Ga5pgRM3IL498juLoLqdY+R4vQevcR6NU5bhXVE1q/l2J2bYe9fFt3F2moWa6la1GLG+l7UB8UM1C8GvZUgy+xknymj4mZUHrK5BVgSurfALoJZJ89I1SijinaGSNwrvD95hJslZL+Q4ZuST02pYDQ7xQzx9OWNy4CLGe3RYsY1jHaDd2SrkTN/rqdMxy/T+Td4ETE+DyULPixLA9gfIp59W03OnZMuu5jIFqOSjZN/+iX3ZjnlKOlGLGQ9wpkg60HTC1Pis6CzZVZGkvWHTH6oi47Eek42a7uRnso6gSClFHW6kjOdbGQppapwnmJGjraFUPdr6tVNgU8x2L8TPy3ZPfiAol1En6H4TMWMLLuhqNOGckRWdLJVoI6rRBXKLkLfg5gF1wo6Grqq+DwZRiiyOF69vkXXOPC1lXnaT8VIlQfo5OZfI68Xr3tz3R1ORIQa3zJBR0cXCon1iGUfIYsYDRXUtVeKJOFdvR4KOquKT5tk2qbIJXS12T4tYRDZMoV0J6PLLk0Z7OcW2kS5XJZfzfJcdoBmLn+5mk6iMVNF1pG1eTO5ZZJJJplkXPIvI+A7mFb+PlsAAAAASUVORK5CYII=";

  // Estado Global da Aplicação
  let activeTab = 'dashboard';
  let activeMode = 'OBSAT';
  let isRunning = false;
  let totalDurationSec = 60;
  let pollTimer = null;

  // Dados brutos e processados do último ensaio (Série Temporal + Espectro FFT)
  let currentEnsaioData = {
    id: 'ENS-01',
    timestamp: new Date().toLocaleString('pt-BR'),
    mode: 'OBSAT',
    targetFreq: 230,
    duration: 60,
    freqMedia: 230.0,
    fftPeakFreq: 230.0,
    fftPeakAmp: 4.52,
    gxPico: 0.48,
    gyPico: 0.39,
    gzPico: 4.52,
    gresPico: 4.56,
    arms: 3.19,
    operator: 'Gaby (Ad Astra)',
    payload: 'CubeSat 1U - Estrutura & Payloads',
    status: 'Aprovado',
    notes: 'Ensaio normativo concluído com estabilidade estrutural.',
    timeSeries: [],
    fftFreqs: [],
    fftMags: []
  };

  // Histórico Local (LocalStorage)
  let historicoEnsaios = JSON.parse(localStorage.getItem('adastra_obsat_history') || 'null') || [
    {
      id: 'ENS-00',
      timestamp: '18/11/2026, 16:20:00',
      mode: 'OBSAT',
      targetFreq: 230,
      freqMedia: 230.1,
      fftPeakFreq: 230.0,
      fftPeakAmp: 4.51,
      gxPico: 0.46,
      gyPico: 0.38,
      gzPico: 4.51,
      gresPico: 4.55,
      arms: 3.18,
      duration: 60,
      operator: 'Gaby (Ad Astra)',
      payload: 'CubeSat 1U - Calibração Inicial',
      status: 'Aprovado',
      notes: 'Validação de bancada pré-SNCT.',
      source: 'local'
    }
  ];

  // ==========================================================================
  // 1. GERENCIAMENTO DE TEMA (ESCURO / CLARO)
  // ==========================================================================
  function applyTheme(theme) {
    document.documentElement.setAttribute('data-theme', theme);
    localStorage.setItem('adastra_theme', theme);
    const icon = document.getElementById('themeIcon');
    const label = document.getElementById('themeLabel');
    const dashLogo = document.getElementById('dashIfscLogo');

    if (theme === 'light') {
      icon.innerText = '🌙';
      label.innerText = 'Tema Escuro';
      if (dashLogo) dashLogo.src = LOGO_IFSC_DARK;
    } else {
      icon.innerText = '☀️';
      label.innerText = 'Tema Claro';
      if (dashLogo) dashLogo.src = LOGO_IFSC_WHITE;
    }

    if (activeTab === 'analise') {
      desenharGraficoTemporal();
      desenharGraficoFFT();
    }
  }

  function toggleTheme() {
    const cur = document.documentElement.getAttribute('data-theme') || 'dark';
    applyTheme(cur === 'dark' ? 'light' : 'dark');
  }

  // ==========================================================================
  // 2. NAVEGAÇÃO ENTRE ABAS & TRAVA DE SEGURANÇA DURANTE O ENSAIO
  // ==========================================================================
  function showToast(msg, isAlert = false) {
    const box = document.getElementById('toastBox');
    box.style.borderLeftColor = isAlert ? '#ED1C24' : '#32A041';
    box.innerText = msg;
    box.style.display = 'block';
    clearTimeout(box._t);
    box._t = setTimeout(() => { box.style.display = 'none'; }, 3800);
  }

  function setSecurityLock(locked) {
    const navList = document.getElementById('navList');
    const lockBanner = document.getElementById('navLockBanner');
    const btnQuick = document.getElementById('btnQuickObsat');

    if (locked) {
      navList.classList.add('locked');
      lockBanner.style.display = 'block';
      btnQuick.disabled = true;
    } else {
      navList.classList.remove('locked');
      lockBanner.style.display = 'none';
      btnQuick.disabled = false;
    }
  }

  function switchTab(tabId, force = false) {
    if (isRunning && !force && tabId !== 'controle') {
      showToast('🔒 Navegação bloqueada durante o ensaio! Mantenha o botão E-STOP visível.', true);
      return;
    }

    activeTab = tabId;
    document.querySelectorAll('.tab-section').forEach(el => el.classList.remove('active'));
    document.querySelectorAll('.nav-item').forEach(el => {
      el.classList.toggle('active', el.getAttribute('data-tab') === tabId);
    });

    const target = document.getElementById('tab-' + tabId);
    if (target) target.classList.add('active');

    const titles = {
      'dashboard': 'Dashboard Geral',
      'controle': 'Controle & Execução de Ensaio',
      'analise': 'Análise Espectral (FFT) & Relatório Técnico',
      'historico': 'Histórico de Ensaios (Local & Nuvem)',
      'rede': 'Provisionamento Wi-Fi & Diagnóstico ESP32'
    };
    document.getElementById('pageTitle').innerText = titles[tabId] || 'Bancada OBSAT';

    if (window.innerWidth <= 900) closeSidebar();

    if (tabId === 'analise') {
      setTimeout(() => {
        desenharGraficoTemporal();
        desenharGraficoFFT();
      }, 30);
    } else if (tabId === 'historico') {
      renderizarTabelaHistorico();
    }
  }

  function toggleSidebar() {
    if (isRunning) {
      showToast('🔒 Menu bloqueado durante a vibração da bancada.', true);
      return;
    }
    document.getElementById('sidebar').classList.toggle('open');
    document.getElementById('backdrop').classList.toggle('open');
  }

  function closeSidebar() {
    document.getElementById('sidebar').classList.remove('open');
    document.getElementById('backdrop').classList.remove('open');
  }

  // ==========================================================================
  // 3. CONTROLE DE MODOS E ACIONAMENTO DE ENSAIO (API REST)
  // ==========================================================================
  function selectMode(mode) {
    activeMode = mode;
    document.querySelectorAll('.mode-card').forEach(el => el.classList.remove('selected'));
    const card = document.getElementById('modeCard' + mode);
    if (card) card.classList.add('selected');

    const customArea = document.getElementById('customParamsArea');
    customArea.style.display = (mode === 'OBSAT' || mode === 'RANDOM') ? 'none' : 'block';
  }

  function dispararObsatRapido() {
    if (isRunning) return;
    selectMode('OBSAT');
    switchTab('controle', true);
    iniciarEnsaioWeb();
  }

  function iniciarEnsaioWeb() {
    if (isRunning) return;

    const fastSim = document.getElementById('chkFastSim').checked;
    let freq = 230;
    let dur = 60;

    if (activeMode === 'FIXA' || activeMode === 'RAMPA') {
      freq = parseInt(document.getElementById('sliderFreq').value) || 230;
      dur = parseInt(document.getElementById('sliderTime').value) || 60;
    }
    if (fastSim) dur = 6;

    totalDurationSec = dur;

    fetch(`/api/start?mode=${activeMode}&freq=${freq}&time=${dur}`)
      .then(r => r.json())
      .then(d => {
        ativarModoExecucaoUI(activeMode, freq, dur);
        showToast(`🚀 Ensaio ${activeMode} (${freq} Hz / ${dur}s) iniciado!`);
      })
      .catch(() => {
        // Fallback caso testado sem servidor
        ativarModoExecucaoUI(activeMode, freq, dur);
      });
  }

  function ativarModoExecucaoUI(modo, freq, dur) {
    isRunning = true;
    setSecurityLock(true);
    switchTab('controle', true);
    document.getElementById('setupEnsaioCard').style.display = 'none';
    document.getElementById('runningPanel').style.display = 'block';
    document.getElementById('liveModeName').innerText = modo;
    document.getElementById('liveSetpoint').innerText = freq.toFixed(1) + ' Hz';
  }

  function acionarEstopWeb() {
    fetch('/api/estop')
      .then(r => r.json())
      .then(() => finalizarPorEstopUI())
      .catch(() => finalizarPorEstopUI());
  }

  function finalizarPorEstopUI() {
    isRunning = false;
    setSecurityLock(false);
    document.getElementById('runningPanel').style.display = 'none';
    document.getElementById('setupEnsaioCard').style.display = 'block';
    document.getElementById('dashState').innerText = 'E-STOP';
    document.getElementById('dashState').style.color = 'var(--danger)';
    showToast('🛑 PARADA DE EMERGÊNCIA ACIONADA! Pulso PWM cortado para 1000 µs.', true);
  }

  // ==========================================================================
  // 4. MOTOR MATEMÁTICO DE FFT EM JAVASCRIPT (COOLEY-TUKEY RADIX-2 + HANN)
  //    Equivalente direto a: numpy.hanning(N) + numpy.fft.rfft(signal)
  // ==========================================================================
  function calcularFFT_JS(rawSignal, fs) {
    const t0 = performance.now();
    // Garante potência de 2 (ex: N = 1024)
    let N = 1;
    while (N * 2 <= rawSignal.length) N *= 2;
    if (N < 64) return { freqs: [], mags: [], peakFreq: 0, peakAmp: 0, rms: 0, calcMs: 0 };

    // 1. Remoção da Componente DC (média estática) e cálculo do RMS temporal
    let sum = 0;
    for (let i = 0; i < N; i++) sum += rawSignal[i];
    const mean = sum / N;

    let sumSq = 0;
    const re = new Float64Array(N);
    const im = new Float64Array(N);
    let windowSum = 0;

    // 2. Aplicação da Janela de Hann: w[n] = 0.5 * (1 - cos(2*pi*n / (N-1)))
    for (let n = 0; n < N; n++) {
      const ac = rawSignal[n] - mean;
      sumSq += ac * ac;
      const w = 0.5 * (1.0 - Math.cos((2.0 * Math.PI * n) / (N - 1)));
      windowSum += w;
      re[n] = ac * w;
      im[n] = 0.0;
    }
    const rms = Math.sqrt(sumSq / N);

    // 3. Permutação Bit-Reversal In-Place
    let j = 0;
    for (let i = 0; i < N; i++) {
      if (i < j) {
        let tr = re[i]; re[i] = re[j]; re[j] = tr;
        let ti = im[i]; im[i] = im[j]; im[j] = ti;
      }
      let m = N >> 1;
      while (m >= 1 && j >= m) {
        j -= m;
        m >>= 1;
      }
      j += m;
    }

    // 4. Borboletas de Cooley-Tukey Radix-2
    for (let len = 2; len <= N; len <<= 1) {
      const half = len >> 1;
      const angle = (-2.0 * Math.PI) / len;
      const wStepRe = Math.cos(angle);
      const wStepIm = Math.sin(angle);

      for (let i = 0; i < N; i += len) {
        let wRe = 1.0;
        let wIm = 0.0;
        for (let k = 0; k < half; k++) {
          const evenIdx = i + k;
          const oddIdx = i + k + half;

          const uRe = re[evenIdx];
          const uIm = im[evenIdx];
          const vRe = re[oddIdx] * wRe - im[oddIdx] * wIm;
          const vIm = re[oddIdx] * wIm + im[oddIdx] * wRe;

          re[evenIdx] = uRe + vRe;
          im[evenIdx] = uIm + vIm;
          re[oddIdx]  = uRe - vRe;
          im[oddIdx]  = uIm - vIm;

          const nextWRe = wRe * wStepRe - wIm * wStepIm;
          wIm = wRe * wStepIm + wIm * wStepRe;
          wRe = nextWRe;
        }
      }
    }

    // 5. Extração do Espectro Unilateral Normalizado (0 a 300 Hz)
    const freqs = [];
    const mags = [];
    let peakFreq = 0;
    let peakAmp = 0;
    const maxBin = Math.min(N >> 1, Math.floor((300.0 * N) / fs));

    for (let k = 1; k <= maxBin; k++) {
      const f = (k * fs) / N;
      const mag = (2.0 * Math.sqrt(re[k] * re[k] + im[k] * im[k])) / windowSum;
      freqs.push(f);
      mags.push(mag);
      if (f >= 5.0 && mag > peakAmp) {
        peakAmp = mag;
        peakFreq = f;
      }
    }

    // Interpolação Parabólica nos 3 bins do pico para precisão submétrica de frequência
    const peakBin = Math.round((peakFreq * N) / fs) - 1;
    if (peakBin > 0 && peakBin < mags.length - 1) {
      const a = mags[peakBin - 1];
      const b = mags[peakBin];
      const c = mags[peakBin + 1];
      const denom = a - 2 * b + c;
      if (Math.abs(denom) > 1e-6) {
        const delta = 0.5 * (a - c) / denom;
        peakFreq = ((peakBin + 1 + delta) * fs) / N;
      }
    }

    const calcMs = (performance.now() - t0).toFixed(2);
    return { freqs, mags, peakFreq, peakAmp, rms, calcMs, N };
  }

  // ==========================================================================
  // 5. AQUISIÇÃO DOS VETORES PÓS-ENSAIO E ATUALIZAÇÃO DE KPIS / GRÁFICOS
  // ==========================================================================
  function carregarDadosPosEnsaio() {
    fetch('/api/ensaio-dados')
      .then(r => r.json())
      .then(dados => processarPacotePosEnsaio(dados))
      .catch(() => {
        // Caso offline sem backend, gera vetor sintético de 1024 amostras para demonstração
        processarPacotePosEnsaio(gerarPacoteSinteticoFallback(230, 60));
      });
  }

  function processarPacotePosEnsaio(dados) {
    const fs = dados.sampleRate || 1000;
    const rawZ = dados.rawZ || [];
    const ts = dados.timeSeries || [];

    // Calcula a FFT em JavaScript a partir das 1024 leituras brutas do ADXL345
    const fftResult = calcularFFT_JS(rawZ, fs);

    // Calcula estatísticas da série temporal
    let sumF = 0, maxX = 0, maxY = 0, maxZ = 0;
    ts.forEach(pt => {
      sumF += pt.freq;
      if (Math.abs(pt.gx) > maxX) maxX = Math.abs(pt.gx);
      if (Math.abs(pt.gy) > maxY) maxY = Math.abs(pt.gy);
      if (Math.abs(pt.gz) > maxZ) maxZ = Math.abs(pt.gz);
    });
    const freqMedia = ts.length > 0 ? (sumF / ts.length) : (dados.targetFreq || 230);
    if (fftResult.peakAmp > maxZ) maxZ = fftResult.peakAmp;
    const gres = Math.sqrt(maxX * maxX + maxY * maxY + maxZ * maxZ);

    const nextNum = historicoEnsaios.length + 1;
    const nextId = 'ENS-' + nextNum.toString().padStart(2, '0');

    currentEnsaioData = {
      id: nextId,
      timestamp: new Date().toLocaleString('pt-BR'),
      mode: dados.mode || activeMode,
      targetFreq: dados.targetFreq || 230,
      duration: dados.duration || totalDurationSec,
      freqMedia: Number(freqMedia.toFixed(1)),
      fftPeakFreq: Number(fftResult.peakFreq.toFixed(1)),
      fftPeakAmp: Number(fftResult.peakAmp.toFixed(2)),
      gxPico: Number(maxX.toFixed(2)),
      gyPico: Number(maxY.toFixed(2)),
      gzPico: Number(maxZ.toFixed(2)),
      gresPico: Number(gres.toFixed(2)),
      arms: Number(fftResult.rms.toFixed(2)),
      operator: document.getElementById('reportOperator').value,
      payload: document.getElementById('reportPayload').value,
      status: document.getElementById('reportStatus').value,
      notes: document.getElementById('reportNotes').value,
      timeSeries: ts,
      fftFreqs: fftResult.freqs,
      fftMags: fftResult.mags
    };

    // Atualiza Cartões de KPI na aba Análise
    document.getElementById('postFreq').innerText = currentEnsaioData.fftPeakFreq.toFixed(1) + ' Hz';
    document.getElementById('postFreqMedia').innerText = currentEnsaioData.freqMedia.toFixed(1) + ' Hz';
    document.getElementById('postTriaxial').innerText = `X: ${currentEnsaioData.gxPico}g | Y: ${currentEnsaioData.gyPico}g | Z: ${currentEnsaioData.gzPico}g`;
    document.getElementById('postResG').innerText = currentEnsaioData.gresPico + ' g';
    document.getElementById('postRMS').innerText = currentEnsaioData.arms + ' g';
    document.getElementById('postSamplesCount').innerText = fftResult.N || 1024;
    document.getElementById('fftCalcTime').innerText = `Tempo de cálculo FFT no navegador: ${fftResult.calcMs} ms (${fftResult.N} amostras @ ${fs} Hz)`;
    document.getElementById('reportId').value = nextId;

    // Diagnóstico automático de estabilidade transversal
    const ratioTransversal = currentEnsaioData.gzPico > 0 ? (Math.max(currentEnsaioData.gxPico, currentEnsaioData.gyPico) / currentEnsaioData.gzPico) : 0;
    const diagEl = document.getElementById('postDiagnostic');
    const diagSub = document.getElementById('postDiagSub');
    if (ratioTransversal < 0.25) {
      diagEl.innerText = '🟢 ESTABILIDADE ALTA';
      diagEl.style.color = 'var(--ifsc-green)';
      diagSub.innerText = `Vibração transversal controlada (${(ratioTransversal * 100).toFixed(0)}% do eixo Z)`;
    } else {
      diagEl.innerText = '🟡 ATENÇÃO TRANSVERSAL';
      diagEl.style.color = 'var(--warning)';
      diagSub.innerText = `Acoplamento lateral elevado (${(ratioTransversal * 100).toFixed(0)}% do eixo Z)`;
    }

    desenharGraficoTemporal();
    desenharGraficoFFT();
  }

  // ==========================================================================
  // 6. RENDERIZAÇÃO DOS GRÁFICOS EM CANVAS 2D (ADAPTATIVO AO TEMA)
  // ==========================================================================
  function desenharGraficoTemporal() {
    const canvas = document.getElementById('chartTime');
    if (!canvas) return;
    const ctx = canvas.getContext('2d');
    const w = canvas.width;
    const h = canvas.height;
    ctx.clearRect(0, 0, w, h);

    const isLight = document.documentElement.getAttribute('data-theme') === 'light';
    const gridColor = isLight ? '#DCE5F2' : '#152E57';
    const textColor = isLight ? '#4A607A' : '#94A8C6';

    const padL = 48, padR = 20, padT = 20, padB = 30;
    const plotW = w - padL - padR;
    const plotH = h - padT - padB;

    const ts = currentEnsaioData.timeSeries || [];
    const maxG = Math.max(6.0, Math.ceil((currentEnsaioData.gzPico || 4.5) * 1.25));

    // Grade Horizontal e Rótulos de Aceleração (g)
    ctx.strokeStyle = gridColor;
    ctx.fillStyle = textColor;
    ctx.font = '11px system-ui, sans-serif';
    ctx.lineWidth = 1;

    for (let i = 0; i <= 4; i++) {
      const y = padT + (plotH * i) / 4;
      const valG = (maxG * (4 - i) / 4).toFixed(1);
      ctx.beginPath();
      ctx.moveTo(padL, y);
      ctx.lineTo(w - padR, y);
      ctx.stroke();
      ctx.fillText(valG + 'g', 8, y + 4);
    }

    if (ts.length < 2) return;

    // Rótulos de Tempo (eixo X)
    const totalT = ts[ts.length - 1].t || currentEnsaioData.duration || 60;
    for (let i = 0; i <= 6; i++) {
      const x = padL + (plotW * i) / 6;
      const tVal = ((totalT * i) / 6).toFixed(0) + 's';
      ctx.fillText(tVal, x - 10, h - 8);
    }

    function plotCurve(key, color, width) {
      ctx.strokeStyle = color;
      ctx.lineWidth = width;
      ctx.beginPath();
      ts.forEach((pt, idx) => {
        const x = padL + (idx / (ts.length - 1)) * plotW;
        const val = Math.min(maxG, Math.max(0, Math.abs(pt[key] || 0)));
        const y = padT + plotH - (val / maxG) * plotH;
        if (idx === 0) ctx.moveTo(x, y);
        else ctx.lineTo(x, y);
      });
      ctx.stroke();
    }

    // Desenha curvas Y (Azul), X (Vermelho Ad Astra) e Z (Verde IFSC)
    plotCurve('gy', '#38BDF8', 1.6);
    plotCurve('gx', '#D92323', 1.8);
    plotCurve('gz', '#32A041', 2.6);
  }

  function desenharGraficoFFT() {
    const canvas = document.getElementById('chartFFT');
    if (!canvas) return;
    const ctx = canvas.getContext('2d');
    const w = canvas.width;
    const h = canvas.height;
    ctx.clearRect(0, 0, w, h);

    const isLight = document.documentElement.getAttribute('data-theme') === 'light';
    const gridColor = isLight ? '#DCE5F2' : '#152E57';
    const textColor = isLight ? '#4A607A' : '#94A8C6';
    const spectrumColor = isLight ? '#0C3C88' : '#38BDF8';

    const padL = 48, padR = 20, padT = 28, padB = 30;
    const plotW = w - padL - padR;
    const plotH = h - padT - padB;

    const freqs = currentEnsaioData.fftFreqs || [];
    const mags = currentEnsaioData.fftMags || [];
    const maxAmp = Math.max(5.0, Math.ceil((currentEnsaioData.fftPeakAmp || 4.5) * 1.25));

    // Grade Horizontal
    ctx.strokeStyle = gridColor;
    ctx.fillStyle = textColor;
    ctx.font = '11px system-ui, sans-serif';
    ctx.lineWidth = 1;

    for (let i = 0; i <= 4; i++) {
      const y = padT + (plotH * i) / 4;
      const valG = (maxAmp * (4 - i) / 4).toFixed(1);
      ctx.beginPath();
      ctx.moveTo(padL, y);
      ctx.lineTo(w - padR, y);
      ctx.stroke();
      ctx.fillText(valG + 'g', 8, y + 4);
    }

    // Grade Vertical de Frequências (0 a 300 Hz)
    for (let f = 0; f <= 300; f += 50) {
      const x = padL + (f / 300.0) * plotW;
      ctx.beginPath();
      ctx.moveTo(x, padT);
      ctx.lineTo(x, padT + plotH);
      ctx.stroke();
      ctx.fillText(f + ' Hz', x - 14, h - 8);
    }

    if (freqs.length < 2) return;

    // Preenchimento sob a curva FFT
    ctx.beginPath();
    ctx.moveTo(padL, padT + plotH);
    for (let i = 0; i < freqs.length; i++) {
      const x = padL + (freqs[i] / 300.0) * plotW;
      const y = padT + plotH - (Math.min(maxAmp, mags[i]) / maxAmp) * plotH;
      ctx.lineTo(x, y);
    }
    ctx.lineTo(padL + (freqs[freqs.length - 1] / 300.0) * plotW, padT + plotH);
    ctx.closePath();
    ctx.fillStyle = isLight ? 'rgba(12, 60, 136, 0.14)' : 'rgba(56, 189, 248, 0.16)';
    ctx.fill();

    // Linha do Espectro FFT
    ctx.beginPath();
    ctx.strokeStyle = spectrumColor;
    ctx.lineWidth = 2.2;
    for (let i = 0; i < freqs.length; i++) {
      const x = padL + (freqs[i] / 300.0) * plotW;
      const y = padT + plotH - (Math.min(maxAmp, mags[i]) / maxAmp) * plotH;
      if (i === 0) ctx.moveTo(x, y);
      else ctx.lineTo(x, y);
    }
    ctx.stroke();

    // Marcador do Pico Fundamental
    const pf = currentEnsaioData.fftPeakFreq || 230;
    const pa = currentEnsaioData.fftPeakAmp || 4.52;
    const px = padL + (pf / 300.0) * plotW;
    const py = padT + plotH - (Math.min(maxAmp, pa) / maxAmp) * plotH;

    ctx.fillStyle = '#D92323';
    ctx.beginPath();
    ctx.arc(px, py, 5, 0, 2 * Math.PI);
    ctx.fill();

    ctx.fillStyle = isLight ? '#04142C' : '#FFFFFF';
    ctx.font = 'bold 12px system-ui, sans-serif';
    const label = `Pico FFT: ${pf.toFixed(1)} Hz (${pa.toFixed(2)} g)`;
    const textX = Math.min(w - 210, Math.max(padL + 10, px - 80));
    ctx.fillText(label, textX, Math.max(18, py - 10));
  }

  // ==========================================================================
  // 7. POLLING DE TELEMETRIA EM TEMPO REAL (A CADA 350 ms)
  // ==========================================================================
  function iniciarPollingTelemetria() {
    pollTimer = setInterval(() => {
      fetch('/api/telemetria')
        .then(r => r.json())
        .then(d => atualizarTelemetriaUI(d))
        .catch(() => {});
    }, 350);
  }

  function atualizarTelemetriaUI(d) {
    document.getElementById('dashFreq').innerText = d.freq.toFixed(1) + ' Hz';
    document.getElementById('dashGZ').innerText = d.gz.toFixed(2) + ' g';
    document.getElementById('dashPWM').innerText = d.pwm + ' µs';
    document.getElementById('dashXY').innerText = `X: ${d.gx.toFixed(2)}g | Y: ${d.gy.toFixed(2)}g`;
    document.getElementById('sidebarStateBadge').innerText = d.stateStr || 'STANDBY';

    if (d.heap) {
      document.getElementById('diagHeap').innerText = (d.heap / 1024).toFixed(0) + ' KB';
    }
    if (d.staIp) {
      document.getElementById('diagStaIp').innerText = d.staIp;
      if (d.staIp !== '0.0.0.0' && d.staIp !== 'Desconectado') {
        document.getElementById('wifiStaBadge').innerText = 'STA Conectado: ' + d.staIp;
      }
    }

    const dashStateEl = document.getElementById('dashState');
    dashStateEl.innerText = d.stateStr || 'PRONTA';
    if (d.stateStr === 'E-STOP') {
      dashStateEl.style.color = 'var(--danger)';
    } else if (d.running) {
      dashStateEl.style.color = 'var(--warning)';
    } else {
      dashStateEl.style.color = 'var(--ifsc-green)';
    }

    if (d.running) {
      if (!isRunning) {
        ativarModoExecucaoUI(d.mode || activeMode, d.targetFreq || 230, d.targetTime || 60);
      }
      const rem = d.remaining || 0;
      const min = Math.floor(rem / 60).toString().padStart(2, '0');
      const sec = (rem % 60).toString().padStart(2, '0');
      document.getElementById('liveTimer').innerText = `${min}:${sec}`;
      document.getElementById('liveFreq').innerText = d.freq.toFixed(1) + ' Hz';
      document.getElementById('liveGX').innerText = d.gx.toFixed(2) + ' g';
      document.getElementById('liveGY').innerText = d.gy.toFixed(2) + ' g';
      document.getElementById('liveGZ').innerText = d.gz.toFixed(2) + ' g';
      document.getElementById('livePWM').innerText = `PWM: ${d.pwm} µs`;
      if (d.setpoint) {
        document.getElementById('liveSetpoint').innerText = d.setpoint.toFixed(1) + ' Hz';
      }
      const total = d.targetTime || totalDurationSec || 60;
      const pct = Math.min(100, Math.max(0, ((total - rem) / total) * 100));
      document.getElementById('liveProgress').style.width = pct + '%';
    } else if (isRunning) {
      // O ensaio acabou de terminar na ESP32!
      isRunning = false;
      setSecurityLock(false);
      document.getElementById('runningPanel').style.display = 'none';
      document.getElementById('setupEnsaioCard').style.display = 'block';

      if (d.stateStr === 'E-STOP') {
        showToast('🛑 Ensaio interrompido por Parada de Emergência!', true);
      } else {
        showToast('✅ Ensaio finalizado! Calculando FFT das leituras do acelerômetro...');
        carregarDadosPosEnsaio();
        switchTab('analise', true);
      }
    }
  }

  // ==========================================================================
  // 8. RELATÓRIOS, HISTÓRICO LOCAL, EXPORTAÇÃO CSV & GOOGLE PLANILHAS
  // ==========================================================================
  function atualizarPreviewBadge(val) {
    const b = document.getElementById('previewBadgeVerdict');
    b.className = 'badge-status';
    if (val === 'Aprovado') {
      b.classList.add('badge-aprovado');
      b.innerText = '🟢 APROVADO (IFSC)';
    } else if (val === 'Ressalvas') {
      b.classList.add('badge-ressalvas');
      b.innerText = '🟡 COM RESSALVAS';
    } else {
      b.classList.add('badge-reprovado');
      b.innerText = '🔴 REPROVADO';
    }
  }

  function atualizarCamposRelatorioAtual() {
    currentEnsaioData.operator = document.getElementById('reportOperator').value;
    currentEnsaioData.payload = document.getElementById('reportPayload').value;
    currentEnsaioData.status = document.getElementById('reportStatus').value;
    currentEnsaioData.notes = document.getElementById('reportNotes').value || 'Sem anomalias observadas.';
  }

  function salvarEnsaioNoHistorico() {
    atualizarCamposRelatorioAtual();

    const item = {
      id: currentEnsaioData.id,
      timestamp: currentEnsaioData.timestamp,
      mode: currentEnsaioData.mode,
      targetFreq: currentEnsaioData.targetFreq,
      freqMedia: currentEnsaioData.freqMedia,
      fftPeakFreq: currentEnsaioData.fftPeakFreq,
      fftPeakAmp: currentEnsaioData.fftPeakAmp,
      gxPico: currentEnsaioData.gxPico,
      gyPico: currentEnsaioData.gyPico,
      gzPico: currentEnsaioData.gzPico,
      gresPico: currentEnsaioData.gresPico,
      arms: currentEnsaioData.arms,
      duration: currentEnsaioData.duration,
      operator: currentEnsaioData.operator,
      payload: currentEnsaioData.payload,
      status: currentEnsaioData.status,
      notes: currentEnsaioData.notes,
      source: 'local'
    };

    historicoEnsaios.unshift(item);
    localStorage.setItem('adastra_obsat_history', JSON.stringify(historicoEnsaios));

    document.getElementById('dashLastStatus').innerText = item.status.toUpperCase();
    document.getElementById('dashLastStatus').style.color =
      item.status === 'Aprovado' ? 'var(--ifsc-green)' : (item.status === 'Ressalvas' ? 'var(--warning)' : 'var(--danger)');
    document.getElementById('dashLastNotes').innerText = item.notes;
    document.getElementById('dashHistCount').innerText = historicoEnsaios.length;

    showToast(`💾 Laudo ${item.id} salvo no histórico local!`);
    switchTab('historico');
  }

  function renderizarTabelaHistorico() {
    const tbody = document.querySelector('#historyTable tbody');
    if (!tbody) return;
    tbody.innerHTML = '';
    document.getElementById('dashHistCount').innerText = historicoEnsaios.length;

    historicoEnsaios.forEach(item => {
      const tr = document.createElement('tr');
      let badgeClass = 'badge-aprovado';
      if (item.status === 'Reprovado') badgeClass = 'badge-reprovado';
      else if (item.status === 'Ressalvas') badgeClass = 'badge-ressalvas';

      const origemTag = item.source === 'cloud' ? '☁️ Planilha' : '💻 Local';

      tr.innerHTML = `
        <td><b>${item.id}</b></td>
        <td>${item.timestamp}</td>
        <td>${item.mode}</td>
        <td>${item.freqMedia || item.freq} Hz</td>
        <td><b>${item.fftPeakFreq || item.freqMedia || item.freq} Hz</b></td>
        <td>${item.gzPico || item.gz} g</td>
        <td>${item.gresPico || item.gz} g</td>
        <td>${item.operator}</td>
        <td><span class="badge-status ${badgeClass}">${item.status}</span></td>
        <td>${origemTag}</td>
        <td>${item.notes}</td>
      `;
      tbody.appendChild(tr);
    });
  }

  function exportarCSVAtual() {
    atualizarCamposRelatorioAtual();
    const d = currentEnsaioData;

    let csv = "RELATORIO TECNICO DE QUALIFICACAO VIBRATORIA - AD ASTRA / IFSC (OBSAT)\n";
    csv += `ID_Ensaio,Data_Hora,Modo,Freq_Alvo_Hz,Freq_Media_Hz,Freq_Pico_FFT_Hz,Amp_Pico_FFT_g,Pico_X_g,Pico_Y_g,Pico_Z_g,Resultante_g,RMS_g,Duracao_s,Operador,Carga_Util,Parecer,Anotacoes\n`;
    csv += `${d.id},"${d.timestamp}",${d.mode},${d.targetFreq},${d.freqMedia},${d.fftPeakFreq},${d.fftPeakAmp},${d.gxPico},${d.gyPico},${d.gzPico},${d.gresPico},${d.arms},${d.duration},"${d.operator}","${d.payload}","${d.status}","${d.notes}"\n\n`;

    csv += "SERIE TEMPORAL CONSOLIDADA (t_s,Freq_Hz,Acel_X_g,Acel_Y_g,Acel_Z_g)\n";
    (d.timeSeries || []).forEach(pt => {
      csv += `${pt.t},${pt.freq},${pt.gx},${pt.gy},${pt.gz}\n`;
    });

    csv += "\nESPECTRO DE FREQUENCIAS FFT (Freq_Hz,Magnitude_g)\n";
    for (let i = 0; i < (d.fftFreqs || []).length; i++) {
      csv += `${d.fftFreqs[i].toFixed(2)},${d.fftMags[i].toFixed(4)}\n`;
    }

    baixarArquivoTexto(csv, `laudo_obsat_${d.id}.csv`);
    showToast(`📥 Arquivo laudo_obsat_${d.id}.csv baixado!`);
  }

  function exportarTudoCSV() {
    let csv = "ID,Data_Hora,Modo,Freq_Media_Hz,Pico_FFT_Hz,Pico_Z_g,Resultante_g,RMS_g,Operador,Carga_Util,Parecer,Origem,Anotacoes\n";
    historicoEnsaios.forEach(i => {
      csv += `${i.id},"${i.timestamp}",${i.mode},${i.freqMedia || i.freq},${i.fftPeakFreq || i.freqMedia || i.freq},${i.gzPico || i.gz},${i.gresPico || i.gz},${i.arms || ''},"${i.operator}","${i.payload || 'CubeSat 1U'}","${i.status}","${i.source || 'local'}","${i.notes}"\n`;
    });
    baixarArquivoTexto(csv, "historico_geral_bancada_adastra.csv");
    showToast("📥 Histórico completo exportado para CSV!");
  }

  function baixarArquivoTexto(conteudo, nomeArquivo) {
    const blob = new Blob(["\uFEFF" + conteudo], { type: 'text/csv;charset=utf-8;' });
    const url = URL.createObjectURL(blob);
    const a = document.createElement('a');
    a.href = url;
    a.download = nomeArquivo;
    document.body.appendChild(a);
    a.click();
    document.body.removeChild(a);
    URL.revokeObjectURL(url);
  }

  // ==========================================================================
  // 9. INTEGRAÇÃO COM WI-FI & GOOGLE PLANILHAS (NUVEM)
  // ==========================================================================
  function escanearRedesWifi() {
    showToast('🔍 Escaneando redes Wi-Fi próximas na ESP32...');
    fetch('/api/wifi/scan')
      .then(r => r.json())
      .then(d => {
        const sel = document.getElementById('wifiList');
        sel.innerHTML = '';
        (d.networks || []).forEach(net => {
          const opt = document.createElement('option');
          opt.value = net.ssid;
          opt.innerText = `${net.ssid} (${net.rssi} dBm)`;
          sel.appendChild(opt);
        });
        const customOpt = document.createElement('option');
        customOpt.value = '_custom';
        customOpt.innerText = '+ Digitar outro SSID manualmente...';
        sel.appendChild(customOpt);
        showToast(`✅ ${(d.networks || []).length} redes Wi-Fi encontradas!`);
      })
      .catch(() => showToast('⚠️ Não foi possível escanear agora.', true));
  }

  function conectarWifiESP32() {
    const selVal = document.getElementById('wifiList').value;
    const ssid = selVal === '_custom' ? document.getElementById('wifiCustomSsid').value : selVal;
    const pass = document.getElementById('wifiPassword').value;
    const webhook = document.getElementById('webhookUrl').value.trim();

    if (webhook) {
      localStorage.setItem('adastra_webhook_url', webhook);
    }

    const fb = document.getElementById('wifiConnectFeedback');
    fb.innerText = `Conectando ESP32 à rede "${ssid}"...`;

    fetch('/api/wifi/connect', {
      method: 'POST',
      headers: { 'Content-Type': 'application/json' },
      body: JSON.stringify({ ssid, password: pass, webhookUrl: webhook })
    })
      .then(r => r.json())
      .then(d => {
        fb.innerText = d.msg || 'Configurações salvas!';
        if (d.staIp) {
          document.getElementById('diagStaIp').innerText = d.staIp;
          document.getElementById('wifiStaBadge').innerText = 'STA Conectado: ' + d.staIp;
        }
        showToast('📡 Credenciais Wi-Fi e URL do Google Planilhas salvas!');
      })
      .catch(() => {
        fb.innerText = 'URL salva no navegador.';
        showToast('💾 Configuração salva localmente!');
      });
  }

  function sincronizarPlanilhaNuvem() {
    atualizarCamposRelatorioAtual();
    const webhook = document.getElementById('webhookUrl').value.trim() || localStorage.getItem('adastra_webhook_url') || '';

    if (!webhook) {
      showToast('⚠️ Configure a URL do Google Planilhas na aba "Rede Wi-Fi & ESP32" primeiro!', true);
      switchTab('rede');
      return;
    }

    showToast('☁️ Enviando relatório do ensaio para o Google Planilhas...');

    const payload = {
      id: currentEnsaioData.id,
      timestamp: currentEnsaioData.timestamp,
      mode: currentEnsaioData.mode,
      targetFreq: currentEnsaioData.targetFreq,
      freqMedia: currentEnsaioData.freqMedia,
      fftPeakFreq: currentEnsaioData.fftPeakFreq,
      fftPeakAmp: currentEnsaioData.fftPeakAmp,
      gxPico: currentEnsaioData.gxPico,
      gyPico: currentEnsaioData.gyPico,
      gzPico: currentEnsaioData.gzPico,
      gresPico: currentEnsaioData.gresPico,
      arms: currentEnsaioData.arms,
      duration: currentEnsaioData.duration,
      operator: currentEnsaioData.operator,
      payload: currentEnsaioData.payload,
      status: currentEnsaioData.status,
      notes: currentEnsaioData.notes
    };

    // Envia via backend da ESP32/Simulador (ou fallback direto no navegador)
    fetch('/api/cloud/sync', {
      method: 'POST',
      headers: { 'Content-Type': 'application/json' },
      body: JSON.stringify({ webhookUrl: webhook, report: payload })
    })
      .then(r => r.json())
      .then(d => {
        if (d.status === 'ok') {
          showToast(`☁️ Ensaio ${payload.id} sincronizado com sucesso no Google Planilhas!`);
        } else {
          throw new Error(d.msg || 'Falha no proxy');
        }
      })
      .catch(() => {
        // Fallback direto do navegador via fetch no-cors para o Google Apps Script
        fetch(webhook, {
          method: 'POST',
          mode: 'no-cors',
          headers: { 'Content-Type': 'text/plain;charset=utf-8' },
          body: JSON.stringify(payload)
        }).then(() => {
          showToast(`☁️ Ensaio ${payload.id} enviado ao Google Planilhas pelo navegador!`);
        }).catch(() => {
          showToast('❌ Sem conexão com a internet para acessar o Google Planilhas.', true);
        });
      });
  }

  function carregarHistoricoNuvem() {
    const webhook = document.getElementById('webhookUrl').value.trim() || localStorage.getItem('adastra_webhook_url') || '';
    showToast('☁️ Buscando histórico de ensaios anteriores na nuvem...');

    fetch(`/api/cloud/history?webhookUrl=${encodeURIComponent(webhook)}`)
      .then(r => r.json())
      .then(d => {
        if (d.history && d.history.length > 0) {
          const existingIds = new Set(historicoEnsaios.map(h => h.id + '_' + h.timestamp));
          let added = 0;
          d.history.forEach(item => {
            const key = item.id + '_' + item.timestamp;
            if (!existingIds.has(key)) {
              item.source = 'cloud';
              historicoEnsaios.push(item);
              added++;
            }
          });
          renderizarTabelaHistorico();
          showToast(`☁️ Sincronização concluída! ${added} ensaio(s) carregado(s) da nuvem.`);
        } else {
          showToast('ℹ️ Nenhum novo teste encontrado na planilha remota.');
        }
      })
      .catch(() => {
        showToast('⚠️ Configure a URL do Google Apps Script na aba Rede para puxar da nuvem.', true);
      });
  }

  // Gera dados de demonstração iniciais ao abrir a página pela primeira vez
  function gerarPacoteSinteticoFallback(targetFreq, duration) {
    const fs = 1000;
    const N = 1024;
    const rawZ = [];
    for (let n = 0; n < N; n++) {
      const t = n / fs;
      const val = 1.0
        + 4.52 * Math.sin(2 * Math.PI * targetFreq * t)
        + 0.32 * Math.sin(2 * Math.PI * (targetFreq * 2) * t)
        + (Math.random() - 0.5) * 0.25;
      rawZ.push(val);
    }
    const timeSeries = [];
    const pts = 120;
    for (let i = 0; i < pts; i++) {
      const t = Number(((i / pts) * duration).toFixed(1));
      const ramp = i < 12 ? (i / 12) : 1.0;
      timeSeries.push({
        t,
        freq: Number((targetFreq * ramp + (Math.random() - 0.5) * 0.6).toFixed(1)),
        gx: Number((0.46 * ramp + (Math.random() - 0.5) * 0.05).toFixed(2)),
        gy: Number((0.38 * ramp + (Math.random() - 0.5) * 0.05).toFixed(2)),
        gz: Number((4.52 * ramp + (Math.random() - 0.5) * 0.12).toFixed(2))
      });
    }
    return { mode: 'OBSAT', targetFreq, duration, sampleRate: fs, rawZ, timeSeries };
  }

  // Inicialização Geral
  window.addEventListener('DOMContentLoaded', () => {
    const savedTheme = localStorage.getItem('adastra_theme') || 'dark';
    applyTheme(savedTheme);

    const savedWebhook = localStorage.getItem('adastra_webhook_url');
    if (savedWebhook) {
      document.getElementById('webhookUrl').value = savedWebhook;
    }

    renderizarTabelaHistorico();
    carregarDadosPosEnsaio();
    iniciarPollingTelemetria();
  });

  window.addEventListener('resize', () => {
    if (activeTab === 'analise') {
      desenharGraficoTemporal();
      desenharGraficoFFT();
    }
  });
</script>
</body>
</html>

)rawliteral";

#endif
