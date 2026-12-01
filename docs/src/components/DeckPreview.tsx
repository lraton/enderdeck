import React, { useState } from 'react';
import styles from './DeckPreview.module.css';

type Tab = 'home' | 'deck' | 'agents' | 'storage';
type StylePreset = 'rounded' | 'flat' | 'minimal';

const AGENTS = [
  {
    id: 'a1',
    brand: 'ANTIGRAVITY',
    name: 'Antigravity',
    model: 'Gemini Pro',
    color: '#4285F4',
    status: 'WAITING',
    statusColor: '#F59E0B',
    msg: 'Run git push origin main?',
    ascii: [
      { color: '#4285F4', text: '       ████      ' },
      { color: '#4285F4', text: '      ██████     ' },
      { color: '#EA4335', text: '     ███  ███    ' },
      { color: '#EA4335', text: '    ███    ███   ' },
      { color: '#FBBC05', text: '   ███      ███  ' },
      { color: '#FBBC05', text: '  ████      ████ ' },
      { color: '#34A853', text: ' ████        ████' },
      { color: '#34A853', text: ' ████        ████' },
    ],
  },
  {
    id: 'a2',
    brand: 'CLAUDE CODE',
    name: 'Claude Code',
    model: 'Sonnet 4',
    color: '#D97757',
    status: 'RUNNING',
    statusColor: '#00E5FF',
    msg: 'Running 24 unit tests...',
    ascii: [
      { color: '#D97757', text: '  ████████████  ' },
      { color: '#D97757', text: '████  ████  ████' },
      { color: '#D97757', text: '████████████████' },
      { color: '#D97757', text: '  ████████████  ' },
      { color: '#D97757', text: '  ██ ██  ██ ██  ' },
    ],
  },
  {
    id: 'a3',
    brand: 'CODEX',
    name: 'Codex CLI',
    model: 'o3-codex',
    color: '#10B981',
    status: 'IDLE',
    statusColor: '#8B97AB',
    msg: 'Waiting for build artifact',
    ascii: [
      { color: '#10B981', text: '      ,d8888b,      ' },
      { color: '#10B981', text: '    ,d88P""Y88b,    ' },
      { color: '#ECF2F8', text: '  d88P\' ,d88b, `Y88b' },
      { color: '#ECF2F8', text: ' 888  888\'  `888 888' },
      { color: '#ECF2F8', text: ' 888  888 db 888 888' },
      { color: '#10B981', text: '  `Y88b,    ,d88P\'  ' },
      { color: '#10B981', text: '     `Y8888P\'       ' },
    ],
  },
  {
    id: 'a4',
    brand: 'COPILOT',
    name: 'GitHub Copilot',
    model: 'Copilot Agent',
    color: '#58A6FF',
    status: 'RUNNING',
    statusColor: '#00E5FF',
    msg: 'Reviewing PR #42 diff...',
    ascii: [
      { color: '#8B5CF6', text: '  ▄▄████████▄▄  ' },
      { color: '#8B5CF6', text: '▄███▀      ▀███▄' },
      { color: '#58A6FF', text: '▐███  ▀  ▀  ███▌' },
      { color: '#58A6FF', text: '▐███  ▄  ▄  ███▌' },
      { color: '#8B5CF6', text: '▀███▄      ▄███▀' },
      { color: '#8B5CF6', text: '  ▀▀████████▀▀  ' },
    ],
  },
];

const DECK_BTNS = [
  { label: 'VS Code', color: '#00E5FF' },
  { label: 'Terminal', color: '#10B981' },
  { label: 'Browser', color: '#3B82F6' },
  { label: 'Spotify', color: '#22C55E' },
  { label: 'Mic Mute', color: '#F43F5E' },
  { label: 'Discord', color: '#8B5CF6' },
  { label: 'Snip', color: '#F59E0B' },
  { label: 'Lock PC', color: '#64748B' },
];

export default function DeckPreview(): JSX.Element {
  const [tab, setTab] = useState<Tab>('home');
  const [agentIdx, setAgentIdx] = useState(0);
  const [preset, setPreset] = useState<StylePreset>('rounded');
  const [approvedMsg, setApprovedMsg] = useState<string | null>(null);

  const agent = AGENTS[agentIdx];
  const cardClass =
    preset === 'flat'
      ? styles.cardFlat
      : preset === 'minimal'
      ? styles.cardMinimal
      : styles.cardRounded;

  return (
    <div className={styles.wrapper}>
      <div className={styles.presetBar}>
        {(['rounded', 'flat', 'minimal'] as StylePreset[]).map((p) => (
          <button
            key={p}
            type="button"
            className={`${styles.presetBtn} ${preset === p ? styles.presetActive : ''}`}
            onClick={() => setPreset(p)}
          >
            {p.charAt(0).toUpperCase() + p.slice(1)}
          </button>
        ))}
      </div>

      <div className={styles.bezel}>
        <div className={styles.screen}>
          <div className={styles.hud}>
            <span className={styles.hudLive}>LIVE</span>
            <span className={styles.hudSys}>CPU 29% RAM 58%</span>
            <span className={styles.hudSd}>SD</span>
            <span className={styles.hudUsb}>USB</span>
            <button
              type="button"
              className={styles.hudAgentPill}
              onClick={() => setTab('agents')}
            >
              2 RUN | 1 WAIT
            </button>
            <span className={styles.hudVol}>VOL 72%</span>
          </div>

          <div className={styles.viewport}>
            {tab === 'home' && (
              <div className={styles.homeGrid}>
                <div className={styles.metricsGrid}>
                  {[
                    { name: 'CPU', val: '29%', pct: 29, color: '#00E5FF' },
                    { name: 'RAM', val: '58%', pct: 58, color: '#8B5CF6' },
                    { name: 'GPU', val: '24%', pct: 24, color: '#10B981' },
                    { name: 'TEMP', val: '52C', pct: 52, color: '#F59E0B' },
                  ].map((m) => (
                    <div key={m.name} className={`${styles.metricCard} ${cardClass}`}>
                      <span className={styles.strip} style={{ background: m.color }} />
                      <div className={styles.metricName}>{m.name}</div>
                      <div className={styles.metricVal}>{m.val}</div>
                      <div className={styles.barTrack}>
                        <div
                          className={styles.barFill}
                          style={{ width: `${m.pct}%`, background: m.color }}
                        />
                      </div>
                    </div>
                  ))}
                </div>

                <div className={styles.homeRight}>
                  <div className={`${styles.rapidCard} ${cardClass}`}>
                    <div className={styles.cardLabel}>RAPID ACTIONS</div>
                    <div className={styles.rapidGrid}>
                      {DECK_BTNS.slice(0, 4).map((b) => (
                        <button
                          key={b.label}
                          type="button"
                          className={styles.rapidBtn}
                          style={{ borderColor: b.color }}
                        >
                          {b.label}
                        </button>
                      ))}
                    </div>
                  </div>
                  <button
                    type="button"
                    className={`${styles.agentSpot} ${cardClass}`}
                    onClick={() => setTab('agents')}
                  >
                    <div className={styles.cardLabel}>AGENTS LIVE</div>
                    <div className={styles.agentSpotVal}>2 running • 1 waiting</div>
                  </button>
                </div>
              </div>
            )}

            {tab === 'deck' && (
              <div className={styles.deckGrid}>
                {DECK_BTNS.map((b) => (
                  <button key={b.label} type="button" className={`${styles.deckBtn} ${cardClass}`}>
                    <span className={styles.deckBar} style={{ background: b.color }} />
                    <span>{b.label}</span>
                  </button>
                ))}
              </div>
            )}

            {tab === 'agents' && (
              <div className={styles.agentsWrap}>
                <div className={styles.pager}>
                  <button
                    type="button"
                    className={styles.pagerBtn}
                    onClick={() => {
                      setApprovedMsg(null);
                      setAgentIdx((agentIdx + AGENTS.length - 1) % AGENTS.length);
                    }}
                  >
                    &lt; Prev
                  </button>
                  <span className={styles.pagerTitle}>
                    {agentIdx + 1} / {AGENTS.length} &nbsp; {agent.brand}
                  </span>
                  <button
                    type="button"
                    className={styles.pagerBtn}
                    onClick={() => {
                      setApprovedMsg(null);
                      setAgentIdx((agentIdx + 1) % AGENTS.length);
                    }}
                  >
                    Next &gt;
                  </button>
                </div>

                <div className={styles.agentSplit}>
                  <div
                    className={`${styles.termCard} ${cardClass}`}
                    style={{ borderColor: agent.color }}
                  >
                    <pre className={styles.asciiPre}>
                      {agent.ascii.map((line, i) => (
                        <div key={i} style={{ color: line.color }}>
                          {line.text}
                        </div>
                      ))}
                    </pre>
                    <div className={styles.termBrand} style={{ color: agent.color }}>
                      {agent.brand}
                    </div>
                  </div>

                  <div className={`${styles.infoCard} ${cardClass}`}>
                    <div className={styles.infoHead}>
                      <strong>{agent.name}</strong>
                      <span
                        className={styles.statusBadge}
                        style={{ background: approvedMsg ? '#10B981' : agent.statusColor }}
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
              </div>
            )}

            {tab === 'storage' && (
              <div className={`${styles.storageCard} ${cardClass}`}>
                <div className={styles.storageHdr}>
                  SD (0:): Mounted (Read-Only) — 4 items shown
                </div>
                <pre className={styles.storagePre}>
                  {'[FILE] BIGTRE~1.CUR    218 KB\n[FILE] DECK.TXT          1 KB\n[DIR]  PROFILES\n[DIR]  ICONS'}
                </pre>
              </div>
            )}
          </div>

          <div className={styles.dock}>
            {(
              [
                ['home', 'Home'],
                ['deck', 'Deck'],
                ['agents', 'Agents'],
                ['storage', 'Quick'],
              ] as [Tab, string][]
            ).map(([k, label]) => (
              <button
                key={k}
                type="button"
                className={`${styles.dockBtn} ${tab === k ? styles.dockActive : ''}`}
                onClick={() => setTab(k)}
              >
                {tab === k && <span className={styles.dockBar} />}
                {label}
              </button>
            ))}
          </div>
        </div>
      </div>
    </div>
  );
}
