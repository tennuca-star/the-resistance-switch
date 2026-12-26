// Pasta única do jogo no cartão SD (v1.1.7, pedido do dono: "tudo
// dentro dessa parte de resistência", 1-2 arquivos no máximo fora do
// cache, para ele mandar a pasta completa). Layout:
//   sdmc:/switch/the-resistance-switch.nro   (o jogo, único solto)
//   sdmc:/switch/the-resistance/diagnostico.log  (log + erros, 1 só)
//   sdmc:/switch/the-resistance/save.json
//   sdmc:/switch/the-resistance/backup.nro   (versão anterior)
//   sdmc:/switch/the-resistance/cache/v<versão>/manifest.json
// A pasta de cache é por versão: atualizou o jogo ou trocou o tema, a
// versão muda e o cache antigo é invalidado (manifest novo, sem
// reaproveitar nada velho). O conteúdo é pequeno (manifest de poucos
// KB); as telas guardadas vivem na RAM em bitmaps de resolução cheia.
// Tudo best-effort: se o SD falhar, o jogo abre do mesmo jeito.

export const GAME_DIR = 'sdmc:/switch/the-resistance';
export const SAVE_PATH = `${GAME_DIR}/save.json`;
export const CACHE_BASE_DIR = `${GAME_DIR}/cache`;
export const CACHE_FORMAT = 1;

// Cria a pasta do jogo + cache da versão, nível a nível (pasta já
// existente não é erro). Chamado ANTES do log nascer, para o log já
// gravar dentro da pasta. fs injetável para testar sem SD.
export function ensureGameDirs(fs, { version } = {}) {
  const dirs = [GAME_DIR, CACHE_BASE_DIR, cacheDirForVersion(version)];
  try {
    if (fs && typeof fs.mkdirSync === 'function') {
      for (const dir of dirs) {
        try { fs.mkdirSync(dir); } catch { /* já existe */ }
      }
    }
  } catch { /* SD somente-leitura: segue sem pasta */ }
  return dirs;
}

export function cacheDirForVersion(version) {
  const safe = String(version || '0.0.0').replace(/[^0-9A-Za-z.-]/g, '_');
  return `${CACHE_BASE_DIR}/v${safe}`;
}

export function buildCacheManifest({ version, theme = 'padrao', prewarmed = [], scale = 1 } = {}) {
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
export function ensureVersionedCache(fs, { version, theme = 'padrao', prewarmed = [], scale = 1 } = {}) {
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
    ensureGameDirs(fs, { version });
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
