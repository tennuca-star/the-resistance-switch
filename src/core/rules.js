export const FAMILY_ROSTER = Object.freeze([
  'Thiago',
  'Bruna 1',
  'Bruna 2',
  'Yasmin',
  'Caio',
  'Jennifer',
  'Letícia',
  'Mateus',
  'João',
  'Fernanda',
  'Lara',
  'Israel',
  'Juliane',
  'Louro',
  'Nana',
  'Igor',
  'Luana',
  'Luan',
]);

export const FACTIONS = Object.freeze({
  RESISTANCE: 'RESISTANCE',
  SPY: 'SPY',
});

export const MODES = Object.freeze({
  CLASSIC: 'CLASSIC',
  COMPLETE: 'COMPLETE',
});

export const ROLES = Object.freeze({
  RESISTANCE: 'RESISTANCE',
  SPY: 'SPY',
  COMMANDER: 'COMMANDER',
  BODYGUARD: 'BODYGUARD',
  ASSASSIN: 'ASSASSIN',
  FALSE_COMMANDER: 'FALSE_COMMANDER',
  DEEP_COVER: 'DEEP_COVER',
  BLIND_SPY: 'BLIND_SPY',
});

export const ROLE_META = Object.freeze({
  [ROLES.RESISTANCE]: Object.freeze({
    id: ROLES.RESISTANCE,
    name: 'Agente da Resistência',
    shortName: 'Resistência',
    faction: FACTIONS.RESISTANCE,
    color: '#0EA5E9',
    spriteKey: 'resistance_shield',
    summary: 'Descubra quem são os espiões e garanta 3 missões de sucesso.',
  }),
  [ROLES.SPY]: Object.freeze({
    id: ROLES.SPY,
    name: 'Espião',
    shortName: 'Espião',
    faction: FACTIONS.SPY,
    color: '#EF4444',
    spriteKey: 'spy_mask',
    summary: 'Sabote 3 missões ou force 5 rejeições seguidas sem ser descoberto.',
  }),
  [ROLES.COMMANDER]: Object.freeze({
    id: ROLES.COMMANDER,
    name: 'Comandante',
    shortName: 'Comandante',
    faction: FACTIONS.RESISTANCE,
    color: '#38BDF8',
    spriteKey: 'commander_star',
    summary: 'Você sabe quem são os espiões. Guie a Resistência sem entregar sua identidade ao Assassino!',
  }),
  [ROLES.BODYGUARD]: Object.freeze({
    id: ROLES.BODYGUARD,
    name: 'Guarda-Costas',
    shortName: 'Guarda-Costas',
    faction: FACTIONS.RESISTANCE,
    color: '#14B8A6',
    spriteKey: 'bodyguard_shield',
    summary: 'Proteja o Comandante verdadeiro e desmascare o Falso Comandante.',
  }),
  [ROLES.ASSASSIN]: Object.freeze({
    id: ROLES.ASSASSIN,
    name: 'Assassino',
    shortName: 'Assassino',
    faction: FACTIONS.SPY,
    color: '#F43F5E',
    spriteKey: 'assassin_crosshair',
    summary: 'Se a Resistência vencer 3 missões, você tem 1 tiro final para matar o Comandante e virar o jogo!',
  }),
  [ROLES.FALSE_COMMANDER]: Object.freeze({
    id: ROLES.FALSE_COMMANDER,
    name: 'Falso Comandante',
    shortName: 'Falso Cmd.',
    faction: FACTIONS.SPY,
    color: '#A855F7',
    spriteKey: 'false_commander',
    summary: 'Você aparece como se fosse o Comandante para o Guarda-Costas. Confunda a Resistência!',
  }),
  [ROLES.DEEP_COVER]: Object.freeze({
    id: ROLES.DEEP_COVER,
    name: 'Espião Infiltrado',
    shortName: 'Infiltrado',
    faction: FACTIONS.SPY,
    color: '#F97316',
    spriteKey: 'deep_cover',
    summary: 'Você é invisível para o Comandante, mas conhece seus aliados espiões.',
  }),
  [ROLES.BLIND_SPY]: Object.freeze({
    id: ROLES.BLIND_SPY,
    name: 'Espião Cego',
    shortName: 'Esp. Cego',
    faction: FACTIONS.SPY,
    color: '#EC4899',
    spriteKey: 'blind_spy',
    summary: 'Você não conhece os outros espiões (e eles não conhecem você), mas o Comandante sabe quem você é.',
  }),
});

export function buildNightNarrationSteps(mode, rawOptions = DEFAULT_COMPLETE_ROLES) {
  const opts = { ...DEFAULT_COMPLETE_ROLES, ...(rawOptions || {}) };
  const steps = [
    {
      id: 'close_eyes',
      badge: 'PASSO 1 • TODOS',
      title: 'TODOS FECHEM OS OLHOS',
      script: 'Coloquem a mão fechada em punho na frente do corpo e mantenham os olhos bem fechados.',
      accent: '#FACC15',
      spriteKey: 'skull_alert',
    },
    {
      id: 'spies_wake',
      badge: 'PASSO 2 • ESPIÕES',
      title: opts.blindSpy ? 'ESPIÕES (EXCETO CEGO), ABRAM OS OLHOS' : 'ESPIÕES, ABRAM OS OLHOS',
      script: 'Olhem ao redor em silêncio e memorizem quem são seus aliados espiões. Depois fechem os olhos.',
      accent: '#EF4444',
      spriteKey: 'spy_mask',
    },
  ];

  if (mode === MODES.COMPLETE) {
    steps.push({
      id: 'commander_wake',
      badge: 'PASSO 3 • COMANDANTE',
      title: 'ESPIÕES LEVANTEM O POLEGAR — COMANDANTE ABRA OS OLHOS',
      script: opts.deepCover
        ? 'Espiões (exceto o Espião Infiltrado) levantem o polegar. Comandante, memorize os Espiões e feche os olhos.'
        : 'Todos os Espiões levantem o polegar. Comandante, abra os olhos, memorize os Espiões e depois feche os olhos.',
      accent: '#38BDF8',
      spriteKey: 'commander_star',
    });

    if (opts.bodyguard) {
      steps.push({
        id: 'bodyguard_wake',
        badge: 'PASSO 4 • GUARDA-COSTAS',
        title: opts.falseCommander
          ? 'GUARDA-COSTAS, ABRA OS OLHOS (COMANDANTE + FALSO COMANDANTE)'
          : 'GUARDA-COSTAS, ABRA OS OLHOS E VEJA O COMANDANTE',
        script: opts.falseCommander
          ? 'Comandante e Falso Comandante levantem o polegar. Guarda-Costas ("Salva-vidas"), veja os 2 candidatos — um é real e o outro é falso!'
          : 'Comandante levante o polegar. Guarda-Costas ("Salva-vidas"), reconheça o Comandante e depois feche os olhos.',
        accent: '#14B8A6',
        spriteKey: 'bodyguard_shield',
      });
    }
  }

  steps.push({
    id: 'everyone_wake',
    badge: 'FINAL • MESA LIBERADA',
    title: 'TODOS ABAIXEM OS POLEGARES E ABRAM OS OLHOS!',
    script: 'Todos já sabem suas identidades. A missão vai começar — que vença quem blefar melhor!',
    accent: '#22C55E',
    spriteKey: 'resistance_shield',
  });

  return steps;
}

export const MISSION_TABLE = Object.freeze({
  5: Object.freeze({ resistance: 3, spies: 2, missions: [2, 3, 2, 3, 3], failsRequired: [1, 1, 1, 1, 1] }),
  6: Object.freeze({ resistance: 4, spies: 2, missions: [2, 3, 4, 3, 4], failsRequired: [1, 1, 1, 1, 1] }),
  7: Object.freeze({ resistance: 4, spies: 3, missions: [2, 3, 3, 4, 4], failsRequired: [1, 1, 1, 2, 1] }),
  8: Object.freeze({ resistance: 5, spies: 3, missions: [3, 4, 4, 5, 5], failsRequired: [1, 1, 1, 2, 1] }),
  9: Object.freeze({ resistance: 6, spies: 3, missions: [3, 4, 4, 5, 5], failsRequired: [1, 1, 1, 2, 1] }),
  10: Object.freeze({ resistance: 6, spies: 4, missions: [3, 4, 4, 5, 5], failsRequired: [1, 1, 1, 2, 1] }),
});

export const DEFAULT_COMPLETE_ROLES = Object.freeze({
  bodyguard: true,
  falseCommander: true,
  deepCover: false,
  blindSpy: false,
});

export function shuffle(list, rng = Math.random) {
  const arr = list.slice();
  for (let i = arr.length - 1; i > 0; i--) {
    const j = Math.floor(rng() * (i + 1));
    [arr[i], arr[j]] = [arr[j], arr[i]];
  }
  return arr;
}

export function getMissionConfig(playerCount, missionIndex) {
  const row = MISSION_TABLE[playerCount];
  if (!row) {
    throw new RangeError(`Contagem de jogadores inválida: ${playerCount} (use 5 a 10).`);
  }
  if (missionIndex < 0 || missionIndex >= row.missions.length) {
    throw new RangeError(`Índice de missão inválido: ${missionIndex} (use 0 a 4).`);
  }
  return {
    teamSize: row.missions[missionIndex],
    failsRequired: row.failsRequired[missionIndex],
  };
}

export function reconcileRoleOptions(playerCount, mode, rawOptions = DEFAULT_COMPLETE_ROLES, preferredKey = null) {
  const row = MISSION_TABLE[playerCount];
  if (!row) {
    throw new RangeError(`Contagem de jogadores inválida: ${playerCount} (use 5 a 10).`);
  }
  const options = {
    bodyguard: Boolean(rawOptions?.bodyguard),
    falseCommander: Boolean(rawOptions?.falseCommander),
    deepCover: Boolean(rawOptions?.deepCover),
    blindSpy: Boolean(rawOptions?.blindSpy),
  };
  const warnings = [];

  if (mode !== MODES.COMPLETE) {
    return { options, warnings };
  }

  // Assassin always occupies 1 Spy slot in Mode 2.
  const maxExtraSpies = Math.max(0, row.spies - 1);
  // Priority order when trimming excess Spy roles: keep newly preferredKey first, then False Commander > Deep Cover > Blind Spy.
  const baseSpyKeys = ['falseCommander', 'deepCover', 'blindSpy'];
  const spyKeys = preferredKey && baseSpyKeys.includes(preferredKey)
    ? [preferredKey, ...baseSpyKeys.filter((k) => k !== preferredKey)]
    : baseSpyKeys;
  const activeSpies = spyKeys.filter((k) => options[k]);
  if (activeSpies.length > maxExtraSpies) {
    for (let i = activeSpies.length - 1; i >= maxExtraSpies; i--) {
      const removed = activeSpies[i];
      options[removed] = false;
      warnings.push(`Papel "${ROLE_META[keyToRole(removed)].shortName}" desativado pelo limite de ${row.spies} espiões.`);
    }
  }

  // Official 5-player balance rule: Bodyguard requires False Commander or Deep Cover.
  if (playerCount === 5 && options.bodyguard && !options.falseCommander && !options.deepCover) {
    if (options.blindSpy) {
      options.blindSpy = false;
    }
    options.falseCommander = true;
    warnings.push('Em 5 jogadores com Guarda-Costas, o Falso Comandante foi ativado para manter o equilíbrio.');
  }

  return { options, warnings };
}

function keyToRole(key) {
  if (key === 'falseCommander') return ROLES.FALSE_COMMANDER;
  if (key === 'deepCover') return ROLES.DEEP_COVER;
  if (key === 'blindSpy') return ROLES.BLIND_SPY;
  return ROLES.BODYGUARD;
}

export function buildRoleDeck(playerCount, mode, rawOptions = DEFAULT_COMPLETE_ROLES) {
  const row = MISSION_TABLE[playerCount];
  if (!row) {
    throw new RangeError(`Contagem de jogadores inválida: ${playerCount} (use 5 a 10).`);
  }

  if (mode !== MODES.COMPLETE) {
    return [
      ...Array(row.resistance).fill(ROLES.RESISTANCE),
      ...Array(row.spies).fill(ROLES.SPY),
    ];
  }

  const { options } = reconcileRoleOptions(playerCount, mode, rawOptions);
  const resRoles = [ROLES.COMMANDER];
  if (options.bodyguard) resRoles.push(ROLES.BODYGUARD);
  while (resRoles.length < row.resistance) resRoles.push(ROLES.RESISTANCE);

  const spyRoles = [ROLES.ASSASSIN];
  if (options.falseCommander) spyRoles.push(ROLES.FALSE_COMMANDER);
  if (options.deepCover) spyRoles.push(ROLES.DEEP_COVER);
  if (options.blindSpy) spyRoles.push(ROLES.BLIND_SPY);
  while (spyRoles.length < row.spies) spyRoles.push(ROLES.SPY);

  return [...resRoles, ...spyRoles];
}

export function assignRoles(players, mode, rawOptions = DEFAULT_COMPLETE_ROLES, rng = Math.random) {
  const deck = shuffle(buildRoleDeck(players.length, mode, rawOptions), rng);
  return players.map((player, index) => {
    const role = deck[index];
    const meta = ROLE_META[role];
    return {
      ...player,
      role,
      faction: meta.faction,
      hasSeenRole: false,
      lastVote: null,
    };
  });
}

export function computeRoleKnowledge(player, allPlayers) {
  if (!player) {
    return { headline: '', knownPlayers: [], note: '' };
  }

  if (player.role === ROLES.RESISTANCE) {
    return {
      headline: 'INFORMAÇÃO CONFIDENCIAL',
      knownPlayers: [],
      note: 'Você não conhece a identidade de nenhum outro jogador. Observe votos e missões!',
    };
  }

  if (player.role === ROLES.COMMANDER) {
    const hasDeepCover = allPlayers.some((p) => p.role === ROLES.DEEP_COVER);
    const visibleSpies = allPlayers
      .filter((p) => p.faction === FACTIONS.SPY && p.role !== ROLES.DEEP_COVER)
      .map((p) => ({ id: p.id, name: p.name, label: 'ESPIÃO DETECTADO', color: '#EF4444' }));
    return {
      headline: 'ESPIÕES IDENTIFICADOS',
      knownPlayers: visibleSpies,
      note: hasDeepCover
        ? 'Atenção: existe 1 Espião Oculto invisível ao seu radar. Esconda sua identidade do Assassino!'
        : 'Guie a equipe com cuidado para não entregar sua identidade ao Assassino.',
    };
  }

  if (player.role === ROLES.BODYGUARD) {
    const candidates = allPlayers
      .filter((p) => p.role === ROLES.COMMANDER || p.role === ROLES.FALSE_COMMANDER)
      .slice()
      .sort((a, b) => a.name.localeCompare(b.name) || a.id - b.id)
      .map((p) => ({
        id: p.id,
        name: p.name,
        label: 'POSSÍVEL COMANDANTE',
        color: '#38BDF8',
      }));
    return {
      headline: candidates.length > 1 ? 'SINAL DE COMANDANTE (2 CANDIDATOS)' : 'COMANDANTE CONFIRMADO',
      knownPlayers: candidates,
      note: candidates.length > 1
        ? 'Um deles é o Comandante real e o outro é o Falso Comandante espião!'
        : 'Proteja o Comandante para que o Assassino não o descubra.',
    };
  }

  if (player.role === ROLES.BLIND_SPY) {
    return {
      headline: 'OPERAÇÃO SOLO',
      knownPlayers: [],
      note: 'Você é o Espião Cego: não sabe quem são seus aliados espiões (e eles também não sabem quem você é).',
    };
  }

  // Standard Spy, Assassin, False Commander, Deep Cover
  const hasBlindSpy = allPlayers.some((p) => p.role === ROLES.BLIND_SPY);
  const allies = allPlayers
    .filter((p) => p.faction === FACTIONS.SPY && p.id !== player.id && p.role !== ROLES.BLIND_SPY)
    .map((p) => ({ id: p.id, name: p.name, label: 'ALIADO ESPIÃO', color: '#EF4444' }));
  return {
    headline: 'SEUS ALIADOS ESPIÕES',
    knownPlayers: allies,
    note: hasBlindSpy
      ? 'Atenção: há 1 Espião Cego na mesa que não aparece nesta lista.'
      : 'Coordene sabotagens com sutileza para não entregar a equipe inteira.',
  };
}
