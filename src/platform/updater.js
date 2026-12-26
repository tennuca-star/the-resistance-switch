import { GAME_DIR } from './cache-store.js';

export const APP_VERSION = '1.1.8';
export const DEFAULT_NRO_INSTALL_PATH = 'sdmc:/switch/the-resistance-switch.nro';

// Atualização direta pelo GitHub (botão dentro do jogo, sem PC ligado).
// O repositório do código é PRIVADO: o Switch não baixa dele sem credencial
// e token embutido no .nro é proibido (qualquer pessoa extrai do arquivo).
// Por isso o manifesto aponta para um repositório PÚBLICO só de downloads
// (sem código-fonte e sem nomes da família), que o dono precisa criar uma
// única vez. Enquanto ele não existir, o jogo mostra o erro e o Plano B
// (servidor no PC) continua funcionando.
export const GITHUB_MANIFEST_URL =
  'https://raw.githubusercontent.com/tennuca-star/the-resistance-switch-downloads/main/manifest.json';

const ALLOWED_DOWNLOAD_HOSTS = new Set([
  'github.com',
  'raw.githubusercontent.com',
  'objects.githubusercontent.com',
  'release-assets.githubusercontent.com',
]);

export function normalizeUpdateServerUrl(raw) {
  const cleaned = String(raw || '').trim().replace(/\/+$/, '');
  if (!cleaned) return null;
  if (/^https?:\/\//i.test(cleaned)) {
    // Sem porta explícita, assume a porta do servidor do PC.
    return /:\d+(\/|$)/.test(cleaned.replace(/^https?:\/\//i, ''))
      ? cleaned
      : `${cleaned}:8787`;
  }
  if (/:\d+$/.test(cleaned)) {
    return `http://${cleaned}`;
  }
  return `http://${cleaned}:8787`;
}

export function compareSemver(a, b) {
  const pa = String(a || '0.0.0').replace(/^v/i, '').split('.').map((n) => parseInt(n, 10) || 0);
  const pb = String(b || '0.0.0').replace(/^v/i, '').split('.').map((n) => parseInt(n, 10) || 0);
  for (let i = 0; i < 3; i++) {
    const da = pa[i] || 0;
    const db = pb[i] || 0;
    if (da > db) return 1;
    if (da < db) return -1;
  }
  return 0;
}

// Progresso do download (v1.1.4): redesenhar a tela acumula memoria
// nativa no Switch, entao o progresso so e reportado a cada 500ms ou
// +5% (100% sempre). Quem chama decide a mensagem; aqui so o ritmo.
export function shouldReportProgress(last, nowMs, pct) {
  if (!last) return true;
  if (typeof pct === 'number' && pct >= 100) return true;
  if (typeof pct === 'number' && typeof last.pct === 'number' && pct - last.pct >= 5) return true;
  return nowMs - last.atMs >= 500;
}

export function isValidNroBuffer(arrayBuffer) {
  if (!arrayBuffer || arrayBuffer.byteLength < 32) return false;
  const view = new Uint8Array(arrayBuffer);
  // Nintendo Switch NRO format has ASCII "NRO0" magic at offset 0x10 (16).
  return view[16] === 0x4e && view[17] === 0x52 && view[18] === 0x4f && view[19] === 0x30;
}

// SHA-256 puro em JS: o nx.js pode não expor crypto.subtle em todo modo,
// e a conferência de integridade não pode depender disso.
const SHA256_K = [
  0x428a2f98, 0x71374491, 0xb5c0fbcf, 0xe9b5dba5, 0x3956c25b, 0x59f111f1, 0x923f82a4, 0xab1c5ed5,
  0xd807aa98, 0x12835b01, 0x243185be, 0x550c7dc3, 0x72be5d74, 0x80deb1fe, 0x9bdc06a7, 0xc19bf174,
  0xe49b69c1, 0xefbe4786, 0x0fc19dc6, 0x240ca1cc, 0x2de92c6f, 0x4a7484aa, 0x5cb0a9dc, 0x76f988da,
  0x983e5152, 0xa831c66d, 0xb00327c8, 0xbf597fc7, 0xc6e00bf3, 0xd5a79147, 0x06ca6351, 0x14292967,
  0x27b70a85, 0x2e1b2138, 0x4d2c6dfc, 0x53380d13, 0x650a7354, 0x766a0abb, 0x81c2c92e, 0x92722c85,
  0xa2bfe8a1, 0xa81a664b, 0xc24b8b70, 0xc76c51a3, 0xd192e819, 0xd6990624, 0xf40e3585, 0x106aa070,
  0x19a4c116, 0x1e376c08, 0x2748774c, 0x34b0bcb5, 0x391c0cb3, 0x4ed8aa4a, 0x5b9cca4f, 0x682e6ff3,
  0x748f82ee, 0x78a5636f, 0x84c87814, 0x8cc70208, 0x90befffa, 0xa4506ceb, 0xbef9a3f7, 0xc67178f2,
];

export function sha256Hex(bytes) {
  const data = bytes instanceof Uint8Array ? bytes : new Uint8Array(bytes);
  const bitLenHi = Math.floor(data.length / 0x20000000);
  const bitLenLo = (data.length << 3) >>> 0;
  const paddedLen = (((data.length + 9 + 63) >> 6) << 6);
  const msg = new Uint8Array(paddedLen);
  msg.set(data);
  msg[data.length] = 0x80;
  const view = new DataView(msg.buffer);
  view.setUint32(paddedLen - 4, bitLenLo);
  view.setUint32(paddedLen - 8, bitLenHi);

  let h0 = 0x6a09e667, h1 = 0xbb67ae85, h2 = 0x3c6ef372, h3 = 0xa54ff53a;
  let h4 = 0x510e527f, h5 = 0x9b05688c, h6 = 0x1f83d9ab, h7 = 0x5be0cd19;
  const w = new Uint32Array(64);
  const rotr = (x, n) => (x >>> n) | (x << (32 - n));

  for (let chunk = 0; chunk < paddedLen; chunk += 64) {
    for (let i = 0; i < 16; i++) w[i] = view.getUint32(chunk + i * 4);
    for (let i = 16; i < 64; i++) {
      const s0 = rotr(w[i - 15], 7) ^ rotr(w[i - 15], 18) ^ (w[i - 15] >>> 3);
      const s1 = rotr(w[i - 2], 17) ^ rotr(w[i - 2], 19) ^ (w[i - 2] >>> 10);
      w[i] = (w[i - 16] + s0 + w[i - 7] + s1) >>> 0;
    }
    let a = h0, b = h1, c = h2, d = h3, e = h4, f = h5, g = h6, h = h7;
    for (let i = 0; i < 64; i++) {
      const s1 = rotr(e, 6) ^ rotr(e, 11) ^ rotr(e, 25);
      const ch = (e & f) ^ (~e & g);
      const t1 = (h + s1 + ch + SHA256_K[i] + w[i]) >>> 0;
      const s0 = rotr(a, 2) ^ rotr(a, 13) ^ rotr(a, 22);
      const maj = (a & b) ^ (a & c) ^ (b & c);
      const t2 = (s0 + maj) >>> 0;
      h = g; g = f; f = e; e = (d + t1) >>> 0;
      d = c; c = b; b = a; a = (t1 + t2) >>> 0;
    }
    h0 = (h0 + a) >>> 0; h1 = (h1 + b) >>> 0; h2 = (h2 + c) >>> 0; h3 = (h3 + d) >>> 0;
    h4 = (h4 + e) >>> 0; h5 = (h5 + f) >>> 0; h6 = (h6 + g) >>> 0; h7 = (h7 + h) >>> 0;
  }
  return [h0, h1, h2, h3, h4, h5, h6, h7]
    .map((x) => x.toString(16).padStart(8, '0'))
    .join('');
}

async function fetchWithTimeout(fetchImpl, url, timeoutMs) {
  const opts = { cache: 'no-store' };
  let timer = null;
  let timedOut = false;
  if (typeof AbortController !== 'undefined' && timeoutMs > 0) {
    const controller = new AbortController();
    opts.signal = controller.signal;
    timer = setTimeout(() => {
      timedOut = true;
      try { controller.abort(); } catch { /* ignore */ }
    }, timeoutMs);
  }
  try {
    return await fetchImpl(url, opts);
  } catch (err) {
    // Timeout legível (v1.1.7): o dono via só "sem conexão" sem saber
    // se era Wi-Fi, DNS ou demora. O detalhe vai para tela e log.
    if (timedOut || (err && err.name === 'AbortError')) {
      throw new Error(`demorou demais (timeout de ${Math.round(timeoutMs / 1000)}s)`);
    }
    throw err;
  } finally {
    if (timer) clearTimeout(timer);
  }
}

// Cache-bust (v1.1.7): o raw do GitHub pode servir manifest velho em
// cache por minutos; o ?t= força leitura nova a cada tentativa.
export function cacheBustUrl(url, nowMs = Date.now()) {
  return `${url}${String(url).includes('?') ? '&' : '?'}t=${nowMs}`;
}

function updaterSleep(ms) {
  return ms > 0 ? new Promise((resolve) => setTimeout(resolve, ms)) : Promise.resolve();
}

// Busca com retry (v1.1.7): 3 tentativas com espera crescente. O erro
// de conexão da v1.1.5 (manifest público estava certo) não pode ser
// definitivo na primeira falha de Wi-Fi/DNS. onEvent detalha no log.
async function fetchWithRetry({
  fetchImpl, url, timeoutMs, attempts = 3, retryDelayMs = 1500,
  cacheBust = false, onEvent = null, label = 'busca',
}) {
  const total = Math.max(1, attempts | 0);
  let lastError = null;
  let lastStatus = null;
  for (let attempt = 1; attempt <= total; attempt++) {
    const attemptUrl = cacheBust ? cacheBustUrl(url) : url;
    try {
      if (onEvent) onEvent(label, `tentativa ${attempt}/${total} GET ${attemptUrl}`);
      const res = await fetchWithTimeout(fetchImpl, attemptUrl, timeoutMs);
      if (res && res.ok) {
        if (onEvent) onEvent(label, `tentativa ${attempt}/${total} ok (HTTP ${res.status})`);
        return { res, attempts: attempt, url: attemptUrl };
      }
      lastStatus = res ? res.status : null;
      lastError = new Error(`HTTP ${lastStatus ?? '?'}`);
      if (onEvent) onEvent(label, `tentativa ${attempt}/${total} falhou: HTTP ${lastStatus ?? '?'}`);
      // 4xx não melhora com retry (404 = manifest/asset não existe).
      if (lastStatus >= 400 && lastStatus < 500) break;
    } catch (err) {
      lastError = err;
      if (onEvent) onEvent(label, `tentativa ${attempt}/${total} falhou: ${err?.message || err}`);
    }
    if (attempt < total) await updaterSleep(retryDelayMs * attempt);
  }
  const failure = lastError || new Error('falha de rede');
  failure.attempts = total;
  failure.status = lastStatus;
  failure.url = url;
  throw failure;
}

function validateManifest(manifest, { allowRelativePath }) {
  if (!manifest || typeof manifest !== 'object' || !manifest.version) {
    return 'Manifesto de atualização inválido.';
  }
  const size = Number(manifest.sizeBytes || 0);
  if (!Number.isFinite(size) || size < 0) return 'Manifesto com tamanho inválido.';
  if (manifest.sha256 && !/^[0-9a-f]{64}$/i.test(String(manifest.sha256))) {
    return 'Manifesto com SHA-256 inválido.';
  }
  const url = manifest.url || manifest.nroUrl || '';
  if (url) {
    let parsed;
    try {
      parsed = new URL(url);
    } catch {
      return 'Manifesto com endereço de download inválido.';
    }
    if (parsed.protocol !== 'https:' || !ALLOWED_DOWNLOAD_HOSTS.has(parsed.hostname)) {
      return 'Download recusado: endereço fora da lista permitida (GitHub).';
    }
  } else if (!allowRelativePath) {
    return 'Manifesto sem endereço de download.';
  }
  return null;
}

export async function checkForUpdate({
  serverUrl = null,
  manifestUrl = null,
  currentVersion = APP_VERSION,
  fetchImpl = globalThis.fetch,
  timeoutMs = 15000,
  attempts = 3,
  retryDelayMs = 1500,
  onEvent = null,
} = {}) {
  if (typeof fetchImpl !== 'function') {
    return { ok: false, error: 'Rede indisponível neste ambiente.', attempts: 0 };
  }
  const useGithub = Boolean(manifestUrl) || !serverUrl;
  const base = useGithub ? null : normalizeUpdateServerUrl(serverUrl);
  if (!useGithub && !base) {
    return { ok: false, error: 'Informe o IP do seu PC (ex.: 192.168.1.15).', attempts: 0 };
  }
  const url = useGithub ? (manifestUrl || GITHUB_MANIFEST_URL) : `${base}/manifest.json`;
  try {
    const { res, attempts: usedAttempts } = await fetchWithRetry({
      fetchImpl, url, timeoutMs, attempts, retryDelayMs,
      cacheBust: true, onEvent, label: 'verificar',
    });
    const manifest = await res.json();
    const invalid = validateManifest(manifest, { allowRelativePath: !useGithub });
    if (invalid) {
      if (onEvent) onEvent('verificar', `manifest invalido: ${invalid}`);
      return { ok: false, error: invalid, attempts: usedAttempts, url };
    }
    const hasUpdate = compareSemver(manifest.version, currentVersion) > 0;
    if (onEvent) {
      onEvent('verificar', `manifest ok: versao=${manifest.version} atual=${currentVersion} temAtualizacao=${hasUpdate ? 'sim' : 'nao'}`);
    }
    return {
      ok: true,
      source: useGithub ? 'github' : 'pc',
      baseUrl: base,
      manifestUrl: useGithub ? url : null,
      hasUpdate,
      remoteVersion: manifest.version,
      buildDate: manifest.buildDate || manifest.publishedAt || '',
      changelog: manifest.changelog || 'Melhorias e correções.',
      nroPath: manifest.nroPath || '/the-resistance-switch.nro',
      sizeBytes: Number(manifest.sizeBytes || 0),
      manifest,
      attempts: usedAttempts,
      url,
    };
  } catch (err) {
    const usedAttempts = err?.attempts || attempts;
    const cause = err?.message || 'confira o Wi-Fi';
    if (onEvent) onEvent('verificar', `falhou apos ${usedAttempts} tentativas: ${cause} (${url})`);
    return {
      ok: false,
      attempts: usedAttempts,
      url,
      status: err?.status ?? null,
      cause,
      error: useGithub
        ? `Sem conexão com o GitHub após ${usedAttempts} tentativas (${cause}). Confira o Wi-Fi do Switch e tente de novo.`
        : `Não foi possível conectar ao PC após ${usedAttempts} tentativas (${cause}). Verifique Wi-Fi e IP.`,
    };
  }
}

// Instalação à prova de falha:
// 1. baixa e confere tamanho + cabeçalho NRO0 + SHA-256 (se o manifesto trouxer);
// 2. grava em arquivo temporário (.part), nunca por cima do jogo atual;
// 3. renomeia o atual para backup jogável e só então o temporário vira o jogo;
// 4. qualquer falha no meio mantém o jogo atual intacto (ou restaura o backup).
export async function downloadAndInstallUpdate({
  serverUrl = null,
  manifest,
  targetPath = DEFAULT_NRO_INSTALL_PATH,
  fetchImpl = globalThis.fetch,
  writeBinary = null,
  renameSync = null,
  removeSync = null,
  timeoutMs = 120000,
  onProgress = null,
  attempts = 3,
  retryDelayMs = 1500,
  onEvent = null,
} = {}) {
  if (!manifest) {
    return { ok: false, error: 'Verifique a atualização antes de baixar.' };
  }
  if (typeof writeBinary !== 'function') {
    return { ok: false, error: 'Instalação direta no cartão SD disponível apenas rodando no Nintendo Switch.' };
  }
  const base = serverUrl ? normalizeUpdateServerUrl(serverUrl) : null;
  const invalid = validateManifest(manifest, { allowRelativePath: Boolean(base) });
  if (invalid) return { ok: false, error: invalid };

  let url = manifest.url || manifest.nroUrl || '';
  if (!url) {
    const nroPath = manifest.nroPath || '/the-resistance-switch.nro';
    if (/^https?:\/\//i.test(nroPath)) {
      // Manifesto do PC não pode redirecionar para outro servidor.
      return { ok: false, error: 'Download recusado: endereço externo não permitido.' };
    }
    if (!base) return { ok: false, error: 'Informe o IP do PC ou verifique pelo GitHub.' };
    url = `${base}${nroPath.startsWith('/') ? '' : '/'}${nroPath}`;
  }

  // v1.1.7: temporário e backup dentro da pasta única do jogo
  // (nada solto em sdmc:/switch/ além do .nro). Fora do SD (testes/PC),
  // mantém ao lado do alvo.
  const onSd = String(targetPath).startsWith('sdmc:/switch/');
  const tmpPath = onSd ? `${GAME_DIR}/update.part` : `${targetPath}.part`;
  const backupPath = onSd
    ? `${GAME_DIR}/backup.nro`
    : targetPath.replace(/\.nro$/i, '-backup.nro');
  const cleanupTmp = () => {
    if (typeof removeSync === 'function') {
      try { removeSync(tmpPath); } catch { /* ignore */ }
    }
  };

  try {
    if (onProgress) onProgress('baixando');
    if (onEvent) onEvent('baixar', `versao=${manifest.version} url=${url} destino=${targetPath} backup=${backupPath}`);
    let res;
    try {
      ({ res } = await fetchWithRetry({
        fetchImpl, url, timeoutMs, attempts, retryDelayMs,
        cacheBust: false, onEvent, label: 'baixar',
      }));
    } catch (err) {
      const cause = err?.message || 'falha de rede';
      if (onEvent) onEvent('baixar', `falhou apos ${err?.attempts || attempts} tentativas: ${cause}`);
      return {
        ok: false, attempts: err?.attempts || attempts, url, cause,
        error: `Falha ao baixar a atualização após ${err?.attempts || attempts} tentativas (${cause}). O jogo atual não foi mexido.`,
      };
    }
    // Download em fluxo com progresso limitado (v1.1.4): le em pedacos
    // para um buffer pre-alocado (sem copias extras do arquivo inteiro)
    // e reporta % no maximo a cada 500ms/5%. Sem stream, arrayBuffer.
    let buf = null;
    const expectedTotal = Number(manifest.sizeBytes || 0);
    if (res.body && typeof res.body.getReader === 'function' && expectedTotal > 0) {
      try {
        const reader = res.body.getReader();
        const data = new Uint8Array(expectedTotal);
        let received = 0;
        let lastReport = null;
        for (;;) {
          const { done, value } = await reader.read();
          if (done) break;
          if (value && value.length > 0) {
            const room = expectedTotal - received;
            if (room <= 0) break;
            data.set(value.subarray(0, room), received);
            received += Math.min(value.length, room);
            if (onProgress) {
              const pct = Math.floor((received / expectedTotal) * 100);
              const nowMs = Date.now();
              if (shouldReportProgress(lastReport, nowMs, pct)) {
                lastReport = { atMs: nowMs, pct };
                onProgress('baixando', pct);
              }
            }
          }
        }
        buf = data.buffer.slice(0, received);
      } catch {
        buf = null; // cai para arrayBuffer abaixo
      }
    }
    if (!buf) buf = await res.arrayBuffer();
    const expectedSize = Number(manifest.sizeBytes || 0);
    if (expectedSize > 0 && buf.byteLength !== expectedSize) {
      return {
        ok: false,
        error: `Download incompleto (${buf.byteLength} de ${expectedSize} bytes). O jogo atual não foi mexido. Tente de novo.`,
      };
    }
    if (!isValidNroBuffer(buf)) {
      return { ok: false, error: 'Arquivo baixado não é um .nro válido. Atualização cancelada; jogo atual intacto.' };
    }
    if (manifest.sha256) {
      if (onProgress) onProgress('conferindo');
      const digest = sha256Hex(new Uint8Array(buf));
      if (digest.toLowerCase() !== String(manifest.sha256).toLowerCase()) {
        return { ok: false, error: 'O arquivo baixado não confere (SHA-256 diferente). Atualização cancelada; jogo atual intacto.' };
      }
    }

    if (onProgress) onProgress('gravando');
    writeBinary(tmpPath, new Uint8Array(buf));

    if (typeof renameSync !== 'function') {
      // Sem rename não há troca segura: mantém o temporário e avisa,
      // em vez de sobrescrever o jogo em uso.
      return {
        ok: false,
        error: `Baixei e conferi a atualização, mas este ambiente não permite trocar o arquivo com segurança. Ela ficou em ${tmpPath}.`,
        tmpPath,
      };
    }

    // Troca com backup: atual -> backup, temporário -> atual.
    let backedUp = false;
    try {
      if (typeof removeSync === 'function') {
        try { removeSync(backupPath); } catch { /* backup antigo pode não existir */ }
      }
      try {
        renameSync(targetPath, backupPath);
        backedUp = true;
      } catch {
        backedUp = false; // primeira instalação: ainda não existe arquivo atual
      }
      renameSync(tmpPath, targetPath);
    } catch (err) {
      // Tenta restaurar o backup para o jogo nunca ficar sem arquivo.
      if (backedUp) {
        try { renameSync(backupPath, targetPath); } catch { /* ignore */ }
      }
      cleanupTmp();
      return {
        ok: false,
        error: `Falha ao trocar o arquivo no SD (${err?.message || 'erro de escrita'}). O jogo anterior foi mantido.`,
      };
    }

    if (onEvent) onEvent('instalar', `ok versao=${manifest.version} bytes=${buf.byteLength} destino=${targetPath}`);
    return {
      ok: true,
      version: manifest.version,
      bytes: buf.byteLength,
      targetPath,
      backupPath: backedUp ? backupPath : null,
    };
  } catch (err) {
    cleanupTmp();
    if (onEvent) onEvent('instalar', `falhou: ${err?.message || 'falha de rede/SD'} (${url})`);
    return {
      ok: false,
      url,
      cause: err?.message || 'falha de rede/SD',
      error: `Erro ao instalar atualização: ${err?.message || 'falha de rede/SD'}. O jogo atual não foi mexido.`,
    };
  }
}
