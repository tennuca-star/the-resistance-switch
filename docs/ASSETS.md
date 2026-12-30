# Assets do jogo — onde ficam, como baixar e como trocar

Todos os assets do The Resistance (retratos do Figma, ícones de botões, ícones de interface, fundos e fontes) estão em [`native/romfs/`](../native/romfs/). São **74 arquivos** (3.43 MB no total), limpos na **v0.16.0** (sem headers base64 e sem arquivos legados mortos).

## Catálogo rápido

- **Catálogo em JSON:** [`assets/catalogo.json`](../assets/catalogo.json)
- **Identidade Visual (Figma):** [`docs/IDENTIDADE_VISUAL.md`](./IDENTIDADE_VISUAL.md)
- **Previews reais v0.16.0:** [`docs/PREVIEW_VISUAL_ATUAL.html`](./PREVIEW_VISUAL_ATUAL.html) e pasta [`preview_real/`](../preview_real/)

## Inventário completo (`native/romfs/`)

| Arquivo | Categoria | Dimensões | Tamanho |
|---|---|---:|---:|
| `native/romfs/cacert.pem` | romfs | — | 177.2 KB |
| `native/romfs/backgrounds/bg_redalert_v16.png` | backgrounds | 1280x720 | 68.1 KB |
| `native/romfs/backgrounds/bg_warroom_v16.png` | backgrounds | 1280x720 | 69.7 KB |
| `native/romfs/fonts/Barlow-Bold.ttf` | fonts | — | 105.7 KB |
| `native/romfs/fonts/Barlow-ExtraBold.ttf` | fonts | — | 107.6 KB |
| `native/romfs/fonts/Barlow-Medium.ttf` | fonts | — | 101.1 KB |
| `native/romfs/fonts/Barlow-SemiBold.ttf` | fonts | — | 105.8 KB |
| `native/romfs/fonts/SairaCondensed-Bold.ttf` | fonts | — | 94.2 KB |
| `native/romfs/fonts/SairaCondensed-ExtraBold.ttf` | fonts | — | 94.3 KB |
| `native/romfs/fonts/SairaCondensed-SemiBold.ttf` | fonts | — | 93.8 KB |
| `native/romfs/sprites/agente_01.png` | sprites | 224x224 | 68.7 KB |
| `native/romfs/sprites/agente_02.png` | sprites | 224x224 | 77.2 KB |
| `native/romfs/sprites/agente_03.png` | sprites | 224x224 | 69.3 KB |
| `native/romfs/sprites/agente_04.png` | sprites | 224x224 | 76.2 KB |
| `native/romfs/sprites/agente_05.png` | sprites | 224x224 | 66.7 KB |
| `native/romfs/sprites/agente_06.png` | sprites | 224x224 | 69.0 KB |
| `native/romfs/sprites/agente_07.png` | sprites | 224x224 | 70.4 KB |
| `native/romfs/sprites/agente_08.png` | sprites | 224x224 | 71.7 KB |
| `native/romfs/sprites/agente_09.png` | sprites | 224x224 | 63.1 KB |
| `native/romfs/sprites/agente_10.png` | sprites | 224x224 | 70.3 KB |
| `native/romfs/sprites/agente_11.png` | sprites | 224x224 | 66.9 KB |
| `native/romfs/sprites/agente_12.png` | sprites | 224x224 | 70.8 KB |
| `native/romfs/sprites/agente_13.png` | sprites | 224x224 | 70.9 KB |
| `native/romfs/sprites/agente_14.png` | sprites | 224x224 | 71.7 KB |
| `native/romfs/sprites/agente_15.png` | sprites | 224x224 | 71.3 KB |
| `native/romfs/sprites/agente_16.png` | sprites | 224x224 | 72.6 KB |
| `native/romfs/sprites/agente_17.png` | sprites | 224x224 | 66.3 KB |
| `native/romfs/sprites/agente_18.png` | sprites | 224x224 | 70.6 KB |
| `native/romfs/sprites/assassin_crosshair.png` | sprites | 256x256 | 94.7 KB |
| `native/romfs/sprites/blind_spy.png` | sprites | 256x256 | 81.4 KB |
| `native/romfs/sprites/bodyguard_shield.png` | sprites | 256x256 | 74.9 KB |
| `native/romfs/sprites/btn_a.png` | sprites | 128x128 | 12.6 KB |
| `native/romfs/sprites/btn_b.png` | sprites | 128x128 | 12.2 KB |
| `native/romfs/sprites/btn_dpad.png` | sprites | 128x128 | 8.6 KB |
| `native/romfs/sprites/btn_l.png` | sprites | 128x128 | 2.6 KB |
| `native/romfs/sprites/btn_minus.png` | sprites | 128x128 | 10.1 KB |
| `native/romfs/sprites/btn_plus.png` | sprites | 128x128 | 10.6 KB |
| `native/romfs/sprites/btn_r.png` | sprites | 128x128 | 3.7 KB |
| `native/romfs/sprites/btn_sl.png` | sprites | 128x128 | 4.2 KB |
| `native/romfs/sprites/btn_sr.png` | sprites | 128x128 | 5.1 KB |
| `native/romfs/sprites/btn_x.png` | sprites | 128x128 | 13.3 KB |
| `native/romfs/sprites/btn_y.png` | sprites | 128x128 | 11.9 KB |
| `native/romfs/sprites/btn_zl.png` | sprites | 128x128 | 5.9 KB |
| `native/romfs/sprites/btn_zr.png` | sprites | 128x128 | 6.9 KB |
| `native/romfs/sprites/card_sabotage.png` | sprites | 256x256 | 103.0 KB |
| `native/romfs/sprites/commander_star.png` | sprites | 256x256 | 90.5 KB |
| `native/romfs/sprites/deep_cover.png` | sprites | 256x256 | 87.6 KB |
| `native/romfs/sprites/false_commander.png` | sprites | 256x256 | 98.8 KB |
| `native/romfs/sprites/leader_crown.png` | sprites | 256x256 | 85.1 KB |
| `native/romfs/sprites/resistance_shield.png` | sprites | 256x256 | 109.1 KB |
| `native/romfs/sprites/skull_alert.png` | sprites | 256x256 | 113.4 KB |
| `native/romfs/sprites/spy_mask.png` | sprites | 256x256 | 87.2 KB |
| `native/romfs/sprites/v16_agent.png` | sprites | 256x256 | 3.7 KB |
| `native/romfs/sprites/v16_book.png` | sprites | 256x256 | 3.5 KB |
| `native/romfs/sprites/v16_check.png` | sprites | 256x256 | 3.4 KB |
| `native/romfs/sprites/v16_clock.png` | sprites | 256x256 | 6.2 KB |
| `native/romfs/sprites/v16_crosshair.png` | sprites | 256x256 | 5.6 KB |
| `native/romfs/sprites/v16_crown.png` | sprites | 256x256 | 4.4 KB |
| `native/romfs/sprites/v16_dossier.png` | sprites | 256x256 | 2.3 KB |
| `native/romfs/sprites/v16_exit.png` | sprites | 256x256 | 2.9 KB |
| `native/romfs/sprites/v16_eye.png` | sprites | 256x256 | 6.6 KB |
| `native/romfs/sprites/v16_eye_off.png` | sprites | 256x256 | 6.3 KB |
| `native/romfs/sprites/v16_gamepad.png` | sprites | 256x256 | 5.3 KB |
| `native/romfs/sprites/v16_gamepads.png` | sprites | 256x256 | 5.5 KB |
| `native/romfs/sprites/v16_history.png` | sprites | 256x256 | 6.4 KB |
| `native/romfs/sprites/v16_lock.png` | sprites | 256x256 | 3.7 KB |
| `native/romfs/sprites/v16_mask.png` | sprites | 256x256 | 5.6 KB |
| `native/romfs/sprites/v16_play.png` | sprites | 256x256 | 1.7 KB |
| `native/romfs/sprites/v16_shield.png` | sprites | 256x256 | 4.8 KB |
| `native/romfs/sprites/v16_swords.png` | sprites | 256x256 | 3.0 KB |
| `native/romfs/sprites/v16_trophy.png` | sprites | 256x256 | 4.6 KB |
| `native/romfs/sprites/v16_users.png` | sprites | 256x256 | 6.2 KB |
| `native/romfs/sprites/v16_warning.png` | sprites | 256x256 | 3.6 KB |
| `native/romfs/sprites/v16_x.png` | sprites | 256x256 | 2.9 KB |
