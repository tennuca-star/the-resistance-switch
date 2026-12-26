export const APP_VERSION = '1.0.0';
export const DEFAULT_NRO_INSTALL_PATH = 'sdmc:/switch/the-resistance-switch.nro';

export function normalizeUpdateServerUrl(raw) {
  const cleaned = String(raw || '').trim().replace(/\/+$/, '');
  if (!cleaned) return null;
  if (/^https?:\/\//i.test(cleaned)) {
    return cleaned;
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

export function isValidNroBuffer(arrayBuffer) {
  if (!arrayBuffer || arrayBuffer.byteLength < 32) return false;
  const view = new Uint8Array(arrayBuffer);
  // Nintendo Switch NRO format has ASCII "NRO0" magic at offset 0x10 (16).
  return view[16] === 0x4e && view[17] === 0x52 && view[18] === 0x4f && view[19] === 0x30;
}

export async function checkForUpdate({ serverUrl, currentVersion = APP_VERSION, fetchImpl = globalThis.fetch } = {}) {
  const base = normalizeUpdateServerUrl(serverUrl);
  if (!base) {
    return { ok: false, error: 'Informe o IP do seu PC (ex.: 192.168.1.15).' };
  }
  if (typeof fetchImpl !== 'function') {
    return { ok: false, error: 'Rede indisponível neste ambiente.' };
  }
  try {
    const res = await fetchImpl(`${base}/manifest.json`, { cache: 'no-store' });
    if (!res || !res.ok) {
      return { ok: false, error: `Servidor do PC não respondeu (HTTP ${res ? res.status : '?'}).` };
    }
    const manifest = await res.json();
    if (!manifest || !manifest.version) {
      return { ok: false, error: 'Manifesto inválido recebido do PC.' };
    }
    const hasUpdate = compareSemver(manifest.version, currentVersion) > 0;
    return {
      ok: true,
      baseUrl: base,
      hasUpdate,
      remoteVersion: manifest.version,
      buildDate: manifest.buildDate || '',
      changelog: manifest.changelog || 'Melhorias e correções.',
      nroPath: manifest.nroPath || '/the-resistance-switch.nro',
      sizeBytes: manifest.sizeBytes || 0,
      manifest,
    };
  } catch (err) {
    return { ok: false, error: `Não foi possível conectar ao PC (${err?.message || 'verifique Wi-Fi e IP'}).` };
  }
}

export async function downloadAndInstallUpdate({
  serverUrl,
  manifest,
  targetPath = DEFAULT_NRO_INSTALL_PATH,
  fetchImpl = globalThis.fetch,
  writeBinary = null,
} = {}) {
  const base = normalizeUpdateServerUrl(serverUrl);
  if (!base || !manifest) {
    return { ok: false, error: 'Verifique a atualização antes de baixar.' };
  }
  if (typeof writeBinary !== 'function') {
    return { ok: false, error: 'Instalação direta no cartão SD disponível apenas rodando no Nintendo Switch.' };
  }
  const nroPath = manifest.nroPath || '/the-resistance-switch.nro';
  const url = nroPath.startsWith('http') ? nroPath : `${base}${nroPath.startsWith('/') ? '' : '/'}${nroPath}`;
  try {
    const res = await fetchImpl(url, { cache: 'no-store' });
    if (!res || !res.ok) {
      return { ok: false, error: `Falha ao baixar .nro do PC (HTTP ${res ? res.status : '?'}).` };
    }
    const buf = await res.arrayBuffer();
    if (!isValidNroBuffer(buf)) {
      return { ok: false, error: 'Arquivo baixado não é um .nro válido (cabeçalho NRO0 ausente). Atualização cancelada.' };
    }
    writeBinary(targetPath, new Uint8Array(buf));
    return {
      ok: true,
      version: manifest.version,
      bytes: buf.byteLength,
      targetPath,
    };
  } catch (err) {
    return { ok: false, error: `Erro ao instalar atualização: ${err?.message || 'falha de rede/SD'}` };
  }
}
