/**
 * ============================================================================
 * GOOGLE APPS SCRIPT - INTEGRAÇÃO EM NUVEM BANCADA VIBRATÓRIA OBSAT
 * Equipe Ad Astra • IFSC Câmpus Florianópolis
 * ============================================================================
 *
 * COMO CONFIGURAR NA SUA PLANILHA GOOGLE:
 * 1. Crie uma nova planilha no Google Planilhas (Google Sheets).
 * 2. No menu superior, clique em "Extensões" -> "Apps Script".
 * 3. Apague qualquer código existente e cole todo este arquivo.
 * 4. Clique em "Implantar" (canto superior direito) -> "Nova implantação".
 * 5. Em "Selecionar tipo", escolha "App da Web".
 * 6. Configure:
 *    - Executar como: "Eu" (sua conta Google)
 *    - Quem pode acessar: "Qualquer pessoa" (necessário para a ESP32 / navegador enviar sem OAuth complexo)
 * 7. Clique em "Implantar", autorize o acesso e copie a "URL do App da Web"
 *    (termina com /exec).
 * 8. Cole essa URL na aba "Rede & ESP32" da Plataforma Web da Bancada!
 * ============================================================================
 */

const SHEET_NAME = "Ensaios_OBSAT";

function getOrCreateSheet() {
  const ss = SpreadsheetApp.getActiveSpreadsheet();
  let sheet = ss.getSheetByName(SHEET_NAME);
  if (!sheet) {
    sheet = ss.insertSheet(SHEET_NAME);
    const headers = [
      "ID do Ensaio",
      "Data e Hora",
      "Modo de Operação",
      "Freq. Alvo (Hz)",
      "Freq. Média (Hz)",
      "Freq. Pico FFT (Hz)",
      "Amp. Fundamental FFT (g)",
      "Pico Eixo X (g)",
      "Pico Eixo Y (g)",
      "Pico Eixo Z (g)",
      "Acel. Resultante (g)",
      "Acel. RMS (g)",
      "Duração (s)",
      "Operador",
      "Carga Útil / Satélite",
      "Parecer Técnico",
      "Anotações e Anomalias"
    ];
    sheet.appendRow(headers);
    sheet.getRange(1, 1, 1, headers.length)
      .setBackground("#04142C")
      .setFontColor("#FFFFFF")
      .setFontWeight("bold");
    sheet.setFrozenRows(1);
  }
  return sheet;
}

/**
 * Recebe um novo relatório de ensaio (POST JSON) da ESP32 ou do Navegador
 */
function doPost(e) {
  try {
    const sheet = getOrCreateSheet();
    const raw = e.postData ? e.postData.contents : "{}";
    const data = JSON.parse(raw);

    const row = [
      data.id || "ENS-??",
      data.timestamp || new Date().toLocaleString("pt-BR"),
      data.mode || "OBSAT",
      Number(data.targetFreq || 230),
      Number(data.freqMedia || 0),
      Number(data.fftPeakFreq || 0),
      Number(data.fftPeakAmp || 0),
      Number(data.gxPico || 0),
      Number(data.gyPico || 0),
      Number(data.gzPico || 0),
      Number(data.gresPico || 0),
      Number(data.arms || 0),
      Number(data.duration || 60),
      data.operator || "Equipe Ad Astra",
      data.payload || "CubeSat 1U",
      data.status || "Aprovado",
      data.notes || "Sem observações"
    ];

    sheet.appendRow(row);

    return ContentService.createTextOutput(
      JSON.stringify({
        status: "ok",
        msg: "Ensaio registrado com sucesso no Google Planilhas!",
        id: data.id
      })
    ).setMimeType(ContentService.MimeType.JSON);
  } catch (err) {
    return ContentService.createTextOutput(
      JSON.stringify({ status: "error", msg: err.toString() })
    ).setMimeType(ContentService.MimeType.JSON);
  }
}

/**
 * Retorna a lista de ensaios anteriores salvos na planilha (GET JSON)
 */
function doGet(e) {
  try {
    const sheet = getOrCreateSheet();
    const rows = sheet.getDataRange().getValues();
    const history = [];

    // Pula o cabeçalho (linha 0) e lê de trás para frente (mais recentes primeiro)
    for (let i = rows.length - 1; i >= 1; i--) {
      const r = rows[i];
      history.push({
        id: String(r[0]),
        timestamp: String(r[1]),
        mode: String(r[2]),
        targetFreq: Number(r[3]),
        freqMedia: Number(r[4]),
        fftPeakFreq: Number(r[5]),
        fftPeakAmp: Number(r[6]),
        gxPico: Number(r[7]),
        gyPico: Number(r[8]),
        gzPico: Number(r[9]),
        gresPico: Number(r[10]),
        arms: Number(r[11]),
        duration: Number(r[12]),
        operator: String(r[13]),
        payload: String(r[14]),
        status: String(r[15]),
        notes: String(r[16]),
        source: "cloud"
      });
    }

    return ContentService.createTextOutput(
      JSON.stringify({ status: "ok", count: history.length, history: history })
    ).setMimeType(ContentService.MimeType.JSON);
  } catch (err) {
    return ContentService.createTextOutput(
      JSON.stringify({ status: "error", msg: err.toString(), history: [] })
    ).setMimeType(ContentService.MimeType.JSON);
  }
}
