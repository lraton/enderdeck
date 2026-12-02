import React, { useState } from 'react';
import styles from './DeckPreview.module.css';

type Mod = 0 | 1 | 2 | 3 | 4 | 5;
type StylePreset = 'rounded' | 'flat' | 'minimal';

const MOD_TABS: { mod: Mod; label: string; icon: string }[] = [
  { mod: 0, label: 'Apps', icon: '⊞' },
  { mod: 1, label: 'System', icon: '⚙' },
  { mod: 2, label: 'Audio', icon: 'ılı' },
  { mod: 3, label: 'Agents', icon: '⌘' },
  { mod: 4, label: 'Storage', icon: '⛁' },
  { mod: 5, label: 'Settings', icon: '⇄' },
];

const AGENTS = [
  {
    id: 'a1',
    brand: 'CLAUDE',
    name: 'Claude Code',
    model: 'Sonnet 4',
    color: '#D97757',
    status: 'RUNNING',
    statusColor: '#4ADE80',
    msg: 'Running 24 unit tests...',
    ascii: [
      '  ================  ',
      '  ================  ',
      '  === ======== ===  ',
      '====================',
      '  ================  ',
      '  ================  ',
      '    = ==    == =    ',
    ],
  },
  {
    id: 'a2',
    brand: 'ANTIGRAVITY',
    name: 'Antigravity',
    model: 'Gemini Pro',
    color: '#38BDF8',
    status: 'WAITING',
    statusColor: '#F59E0B',
    msg: 'Run git push origin main?',
    ascii: [
      '       ==++      ',
      '      ==++++     ',
      '     =+++++++    ',
      '     ++++++++    ',
      '    +++    +++   ',
      '   +++      +++  ',
      '  ++          ++ ',
    ],
  },
  {
    id: 'a3',
    brand: 'CURSOR',
    name: 'Cursor Agent',
    model: 'Claude 3.7',
    color: '#F4F4F5',
    status: 'DONE',
    statusColor: '#38BDF8',
    msg: 'Refactored ui_app.c',
    ascii: [
      '        @@@@       ',
      '     @@@@@@@@@@    ',
      '   @@@@@@@@@@@@@@  ',
      '  @@@            @ ',
      '  @@@@@@       @@@ ',
      '  @@@@@@@@    @@@@ ',
      '  @@@@@@@@   @@@@@ ',
      '  @@@@@@@@  @@@@@@ ',
      '   @@@@@@@ @@@@@@  ',
      '     @@@@@ @@@@    ',
      '        @@@@       ',
    ],
  },
];

const DECK_PAGES = [
  [
    { label: 'Browser', icon: '🌐', color: '#38BDF8' },
    { label: 'Terminal', icon: '>_', color: '#4ADE80' },
    { label: 'File', icon: '📁', color: '#F59E0B' },
    { label: 'Editor', icon: '<>', color: '#A78BFA' },
    { label: 'Mail', icon: '✉', color: '#38BDF8' },
    { label: 'Music', icon: '♫', color: '#EF4444' },
    { label: 'Calculator', icon: '⊞', color: '#F59E0B' },
    { label: 'Settings', icon: '⚙', color: '#94A3B8' },
  ],
  [
    { label: 'Git Sync', icon: '↻', color: '#F59E0B' },
    { label: 'Docker', icon: '◫', color: '#38BDF8' },
    { label: 'Build', icon: '⚡', color: '#4ADE80' },
    { label: 'Run Tests', icon: '✓', color: '#A78BFA' },
    { label: 'OBS Rec', icon: '●', color: '#EF4444' },
    { label: 'Mic Mute', icon: '🎙', color: '#EF4444' },
    { label: 'Snip', icon: '✂', color: '#F59E0B' },
    { label: 'Lock PC', icon: '⏻', color: '#64748B' },
  ],
];

export default function DeckPreview(): JSX.Element {
  const [mod, setMod] = useState<Mod>(0);
  const [deckPg, setDeckPg] = useState(0);
  const [audioPg, setAudioPg] = useState(0);
  const [agentIdx, setAgentIdx] = useState(1);
  const [storPg, setStorPg] = useState(0);
  const [preset, setPreset] = useState<StylePreset>('rounded');
  const [approvedMsg, setApprovedMsg] = useState<string | null>(null);
  const [mutes, setMutes] = useState([false, false, false, true]);

  const cardClass =
    preset === 'flat'
      ? styles.cardFlat
      : preset === 'minimal'
      ? styles.cardMinimal
      : styles.cardRounded;

  const agent = AGENTS[agentIdx];
  const horCount = mod === 0 ? 2 : mod === 2 ? 2 : mod === 3 ? AGENTS.length : mod === 4 ? 2 : 1;
  const horIdx = mod === 0 ? deckPg : mod === 2 ? audioPg : mod === 3 ? agentIdx : mod === 4 ? storPg : 0;

  const setHor = (idx: number) => {
    if (mod === 0) setDeckPg(idx);
    else if (mod === 2) setAudioPg(idx);
    else if (mod === 3) {
      setApprovedMsg(null);
      setAgentIdx(idx);
    } else if (mod === 4) setStorPg(idx);
  };

  return (
    <div className={styles.wrapper}>
      <div className={styles.topTabs}>
        {MOD_TABS.map((t) => (
          <button
            key={t.mod}
            type="button"
            className={`${styles.topTab} ${mod === t.mod ? styles.topTabActive : ''}`}
            onClick={() => setMod(t.mod)}
          >
            <span className={styles.topTabIcon}>{t.icon}</span>
            <span>{t.label}</span>
          </button>
        ))}
      </div>

      <div className={styles.bezel}>
        <div className={styles.bezelTop}>
          <span className={styles.bezelBrand}>ENDERDECK</span>
          <span className={styles.bezelConn}>
            <span className={styles.connDot} /> CONNECTED
          </span>
        </div>

        <div className={styles.screen}>
          <div className={styles.hud}>
            <span className={styles.hudClock}>20:29</span>
            <span className={styles.hudDate}>Wed 2 Dec</span>
            <button
              type="button"
              className={`${styles.hudAgentBtn} ${!approvedMsg ? styles.hudAgentWait : ''}`}
              onClick={() => setMod(3)}
            >
              {approvedMsg ? '2 active' : '3 active'}
            </button>
            <span className={styles.hudSys}>23%</span>
            <span className={styles.hudSys}>58%</span>
            <button type="button" className={styles.hudVol} onClick={() => setMod(2)}>
              70
            </button>
            <button type="button" className={styles.hudSd} onClick={() => setMod(4)}>
              SD
            </button>
          </div>

          <div className={styles.bodyRow}>
            <div className={styles.mainArea}>
              <div className={styles.viewport}>
                {mod === 0 && (
                  <div className={styles.deckGrid}>
                    {DECK_PAGES[deckPg].map((b) => (
                      <button
                        key={b.label}
                        type="button"
                        className={`${styles.deckBtn} ${cardClass}`}
                        onClick={() => {
                          if (b.label === 'Music') {
                            setMod(2);
                            setAudioPg(1);
                          } else if (b.label === 'Settings') {
                            setMod(5);
                          } else if (b.label === 'File') {
                            setMod(4);
                          }
                        }}
                      >
                        <span className={styles.deckIcon} style={{ color: b.color }}>
                          {b.icon}
                        </span>
                        <span>{b.label}</span>
                      </button>
                    ))}
                  </div>
                )}

                {mod === 1 && (
                  <div className={styles.telWrap}>
                    <div className={styles.telTop}>
                      {[
                        { name: 'CPU', val: 12, unit: '%', sub: '8 core', col: '#4ADE80' },
                        { name: 'RAM', val: 58, unit: '%', sub: '9.3/16G', col: '#38BDF8' },
                        { name: 'GPU', val: 35, unit: '%', sub: 'RTX 4.1G', col: '#A78BFA' },
                        { name: 'TEMP', val: 55, unit: '°C', sub: 'Normal', col: '#F59E0B' },
                      ].map((g) => (
                        <div key={g.name} className={`${styles.gaugeCard} ${cardClass}`}>
                          <div
                            className={styles.gaugeRing}
                            style={{
                              background: `conic-gradient(${g.col} ${g.val * 3.6}deg, #1E232B 0deg)`,
                            }}
                          >
                            <div className={styles.gaugeInner}>
                              <span className={styles.gaugeVal}>{g.val}</span>
                              <span className={styles.gaugeUnit}>{g.unit}</span>
                            </div>
                          </div>
                          <span className={styles.gaugeName}>{g.name}</span>
                          <span className={styles.gaugeSub}>{g.sub}</span>
                        </div>
                      ))}
                    </div>

                    <div className={styles.telBot}>
                      <div className={`${styles.netCard} ${cardClass}`}>
                        <div className={styles.netHdr}>
                          <span>NETWORK</span>
                          <span style={{ color: '#4ADE80' }}>DL 3 MB/s</span>
                          <span style={{ color: '#38BDF8' }}>UL 3 MB/s</span>
                        </div>
                        <svg viewBox="0 0 240 70" className={styles.netSvg}>
                          <polyline
                            points="4,15 40,38 75,50 110,30 145,15 180,35 215,58 236,62"
                            fill="none"
                            stroke="#4ADE80"
                            strokeWidth="2"
                          />
                          <polyline
                            points="4,46 40,58 75,58 110,36 145,36 180,36 215,18 236,28"
                            fill="none"
                            stroke="#38BDF8"
                            strokeWidth="2"
                          />
                        </svg>
                      </div>

                      <div className={`${styles.diskCard} ${cardClass}`}>
                        <div className={styles.diskRow}>
                          <span>DISK</span>
                          <strong>71%</strong>
                        </div>
                        <div className={styles.barTrack}>
                          <div className={styles.barFill} style={{ width: '71%' }} />
                        </div>
                        <div className={styles.diskMeta}>
                          <span>UPTIME</span>
                          <strong>03:14:22</strong>
                          <span>PROCS 312</span>
                        </div>
                      </div>
                    </div>
                  </div>
                )}

                {mod === 2 && audioPg === 0 && (
                  <div className={styles.mixGrid}>
                    {[
                      { name: 'MASTER', val: 70 },
                      { name: 'MIC', val: 55 },
                      { name: 'HEADSET', val: 40 },
                      { name: 'MUSIC', val: 28 },
                    ].map((ch, idx) => (
                      <div key={ch.name} className={`${styles.mixCard} ${cardClass}`}>
                        <span className={styles.mixTitle}>{ch.name}</span>
                        <span className={`${styles.mixVal} ${mutes[idx] ? styles.mixMutedTxt : ''}`}>
                          {mutes[idx] ? 'MUTE' : ch.val}
                        </span>
                        <div className={styles.mixTrack}>
                          <div className={styles.mixFill} style={{ height: `${ch.val}%` }} />
                          <div className={styles.mixThumb} style={{ bottom: `${ch.val}%` }} />
                        </div>
                        <button
                          type="button"
                          className={`${styles.mixMuteBtn} ${mutes[idx] ? styles.mixMuteActive : ''}`}
                          onClick={() =>
                            setMutes((prev) => prev.map((m, i) => (i === idx ? !m : m)))
                          }
                        >
                          {mutes[idx] ? '🔇' : '🔊'}
                        </button>
                      </div>
                    ))}
                  </div>
                )}

                {mod === 2 && audioPg === 1 && (
                  <div className={`${styles.musicCard} ${cardClass}`}>
                    <div className={styles.musicTop}>
                      <div className={styles.albumBox}>♫</div>
                      <div>
                        <div style={{ color: '#4ADE80', fontSize: 10, fontWeight: 700 }}>
                          NOW PLAYING
                        </div>
                        <div style={{ color: '#F4F4F5', fontSize: 16, fontWeight: 700 }}>
                          Midnight Telemetry
                        </div>
                        <div style={{ color: '#71717A', fontSize: 12 }}>EnderDeck Synth</div>
                      </div>
                    </div>
                    <div className={styles.barTrack}>
                      <div
                        className={styles.barFill}
                        style={{ width: '48%', background: '#4ADE80' }}
                      />
                    </div>
                    <div className={styles.musicBtns}>
                      <button type="button" className={styles.musicBtn}>
                        &lt;&lt;
                      </button>
                      <button type="button" className={`${styles.musicBtn} ${styles.musicPlay}`}>
                        ||
                      </button>
                      <button type="button" className={styles.musicBtn}>
                        &gt;&gt;
                      </button>
                      <button type="button" className={styles.musicBtn}>
                        Mute
                      </button>
                    </div>
                  </div>
                )}

                {mod === 3 && (
                  <div className={styles.agentSplit}>
                    <div
                      className={`${styles.termCard} ${cardClass}`}
                      style={{ borderColor: agent.color }}
                    >
                      <pre className={styles.asciiPre} style={{ color: agent.color }}>
                        {agent.ascii.join('\n')}
                      </pre>
                      <div className={styles.termBrand} style={{ color: agent.color }}>
                        {agent.brand}
                      </div>
                    </div>
                    <div
                      className={`${styles.infoCard} ${cardClass}`}
                      style={{
                        borderColor:
                          agent.status === 'WAITING' && !approvedMsg ? '#F59E0B' : undefined,
                      }}
                    >
                      <div className={styles.infoHead}>
                        <strong>{agent.name}</strong>
                        <span
                          className={styles.statusBadge}
                          style={{ background: approvedMsg ? '#4ADE80' : agent.statusColor }}
                        >
                          {approvedMsg ? 'RUNNING' : agent.status}
                        </span>
                      </div>
                      <div className={styles.infoMeta}>
                        Model: {agent.model} • ID: {agent.id}
                      </div>
                      <div className={styles.infoMsg}>{approvedMsg || agent.msg}</div>
                      {agent.status === 'WAITING' && !approvedMsg && (
                        <div className={styles.confirmRow}>
                          <button
                            type="button"
                            className={styles.btnOk}
                            onClick={() => setApprovedMsg('Approved — executing...')}
                          >
                            CONFIRM
                          </button>
                          <button
                            type="button"
                            className={styles.btnNo}
                            onClick={() => setApprovedMsg('Denied by user')}
                          >
                            DENY
                          </button>
                        </div>
                      )}
                    </div>
                  </div>
                )}

                {mod === 4 && (
                  <div className={`${styles.storageCard} ${cardClass}`}>
                    <div className={styles.storageHdr}>
                      <span>{storPg === 0 ? 'SD CARD (0:)' : 'USB FLASH (1:)'}</span>
                      <span className={styles.storageBadge}>
                        {storPg === 0 ? 'MOUNTED · R/O' : 'NOT INSERTED'}
                      </span>
                    </div>
                    <pre className={styles.storagePre}>
                      {storPg === 0
                        ? '[FILE] BIGTRE~1.CUR   210 KB\n[FILE] DECK.TXT         1 KB\n[DIR]  PROFILES\n[DIR]  ICONS'
                        : 'Insert FAT32 USB flash drive\nto browse files or load DECK.TXT.'}
                    </pre>
                  </div>
                )}

                {mod === 5 && (
                  <div className={`${styles.storageCard} ${cardClass}`}>
                    <div className={styles.storageHdr}>
                      <span>ENDERDECK SETTINGS</span>
                      <span className={styles.storageBadge}>W25Q64 FLASH</span>
                    </div>
                    <pre className={styles.storagePre}>
                      {'Backlight     : 85%\nKnob Mode     : Volume\nBuzzer Master : ON (Touch / Enc / Alert)\nSerial Baud   : 115200'}
                    </pre>
                  </div>
                )}
              </div>

              {horCount > 1 && (
                <div className={styles.horDots}>
                  {Array.from({ length: horCount }).map((_, idx) => (
                    <button
                      key={idx}
                      type="button"
                      className={styles.horDotBtn}
                      onClick={() => setHor(idx)}
                      aria-label={`Page ${idx + 1}`}
                    >
                      <span
                        className={`${styles.horDot} ${horIdx === idx ? styles.horDotActive : ''}`}
                      />
                    </button>
                  ))}
                </div>
              )}
            </div>

            <div className={styles.verRail}>
              {MOD_TABS.map((t) => (
                <button
                  key={t.label}
                  type="button"
                  className={styles.verDotBtn}
                  onClick={() => setMod(t.mod)}
                  title={t.label}
                  aria-label={t.label}
                >
                  <span className={`${styles.verDot} ${mod === t.mod ? styles.verDotActive : ''}`} />
                </button>
              ))}
            </div>
          </div>
        </div>

        <div className={styles.bezelBot}>
          <span className={styles.bezelMark}>E / D</span>
          <span className={styles.bezelModel}>TFT35 E3 V3.0</span>
          <span className={styles.bezelHole} />
        </div>
      </div>

      <div className={styles.previewFooter}>
        <div className={styles.liveTag}>
          <span className={styles.connDot} /> LIVE PREVIEW &nbsp;/&nbsp; DEMO DATA
        </div>
        <div className={styles.presetGroup}>
          {(
            [
              ['rounded', 'Rounded', '▢'],
              ['flat', 'Flat', '□'],
              ['minimal', 'Minimal', '⊞'],
            ] as [StylePreset, string, string][]
          ).map(([p, title, sym]) => (
            <button
              key={p}
              type="button"
              title={title}
              aria-label={title}
              className={`${styles.presetBtn} ${preset === p ? styles.presetActive : ''}`}
              onClick={() => setPreset(p)}
            >
              {sym}
            </button>
          ))}
        </div>
      </div>
    </div>
  );
}
