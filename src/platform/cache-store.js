// Cache versionado do jogo no cartão SD (v1.1.5, pedido do dono:
// "pasta dentro da pasta switch, tipo cache/shader cache, limpa e
// rápida"). Layout:
//   sdmc:/switch/the-resistance/cache/v<versão>/manifest.json
// A pasta é por versão: atualizou o jogo ou trocou o tema, a versão
// muda e o cache antigo é invalidado (manifest novo, sem reaproveitar
// nada velho). O conteúdo é pequeno (manifest de poucos KB); as telas
// pré-renderizadas vivem na RAM em bitmaps de meia resolução — o SD
// guarda o registro do que foi preparado, não imagens pesadas.
// Tudo best-effort: se o SD falhar, o jogo abre do mesmo jeito.

export const CACHE_BASE_DIR = 'sdmc:/switch/the-resistance/cache';
export const CACHE_FORMAT = 1;

export function cacheDirForVersion(version) {
  const safe = String(version || '0.0.0').replace(/[^0-9A-Za-z.-]/g, '_');
  return `${CACHE_BASE_DIR}/v${safe}`;
}

export function buildCacheManifest({ version, theme = 'padrao', prewarmed = [], scale = 0.5 } = {}) {
  return {
    format: CACHE_FORMAT,
    version: String(version || ''),
    theme: String(theme || 'padrao'),
    scale,
    prewarmed: Array.isArray(prewarmed) ? prewarmed.slice(0, 32) : [],
  };
}

// Manifest válido só se for exatamente desta versão/tema/formato.
// Qualquer divergência = cache invalidado (atualização ou tema novo).
export function isCacheManifestValid(manifest, { version, theme = 'padrao' } = {}) {
  return !!manifest
    && manifest.format === CACHE_FORMAT
    && manifest.version === String(version || '')
    && manifest.theme === String(theme || 'padrao');
}

// Garante a pasta do cache e o manifest desta versão. fs injetável
// ({mkdirSync?, writeFileSync, readFileSync?}) para testar sem SD.
// Retorna {dir, reused} — reused=true se já existia manifest válido
// (segunda abertura: loading pode pular a preparação pesada).
export function ensureVersionedCache(fs, { version, theme = 'padrao', prewarmed = [], scale = 0.5 } = {}) {
  const dir = cacheDirForVersion(version);
  const manifestPath = `${dir}/manifest.json`;
  let reused = false;
  try {
    if (fs && typeof fs.readFileSync === 'function') {
      const raw = fs.readFileSync(manifestPath);
      if (raw) {
        const text = typeof raw === 'string' ? raw : new TextDecoder().decode(raw);
        reused = isCacheManifestValid(JSON.parse(text), { version, theme });
      }
    }
  } catch {
    reused = false;
  }
  try {
    if (fs && typeof fs.mkdirSync === 'function') {
      // Cria nível a nível; pasta já existente não é erro para nós.
      for (const part of ['sdmc:/switch/the-resistance', CACHE_BASE_DIR, dir]) {
        try { fs.mkdirSync(part); } catch { /* já existe */ }
      }
    }
    if (fs && typeof fs.writeFileSync === 'function') {
      fs.writeFileSync(
        manifestPath,
        JSON.stringify(buildCacheManifest({ version, theme, prewarmed, scale })),
      );
    }
  } catch {
    // SD somente-leitura/cheio: cache é otimização, nunca trava o boot.
  }
  return { dir, manifestPath, reused };
}
