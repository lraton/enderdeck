import React, { useState } from 'react';
import Link from '@docusaurus/Link';
import useBaseUrl from '@docusaurus/useBaseUrl';
import Layout from '@theme/Layout';
import DeckPreview from '../components/DeckPreview';
import styles from './index.module.css';

const OS_VIEWS = [
  {
    id: 'windows',
    label: 'Windows 11',
    img: '/img/companion_windows.png',
    caption: 'Native Core Audio (Master + Mic), Windows Media Session Now Playing, and 16-key Deck Editor.',
  },
  {
    id: 'macos',
    label: 'macOS',
    img: '/img/companion_macos.png',
    caption: 'Remote TFT Settings, Startup Page & Subpage selector, WS2812B halo, and 5-Point Touch Calibration.',
  },
  {
    id: 'linux',
    label: 'Linux',
    img: '/img/companion_linux.png',
    caption: 'Automatic dialout/udev, playerctl, and pactl diagnostics with XDG tray autostart.',
  },
] as const;

export default function Home(): JSX.Element {
  const [osTab, setOsTab] = useState<'windows' | 'macos' | 'linux'>('windows');
  const winImg = useBaseUrl('/img/companion_windows.png');
  const macImg = useBaseUrl('/img/companion_macos.png');
  const linImg = useBaseUrl('/img/companion_linux.png');
  const activeView = OS_VIEWS.find((v) => v.id === osTab) ?? OS_VIEWS[0];
  const activeImg = osTab === 'windows' ? winImg : osTab === 'macos' ? macImg : linImg;
  return (
    <Layout
      title="EnderDeck"
      description="A second life for your TFT35 E3 V3.0. One touch for your apps, audio, system stats, and AI agents."
    >
      <section className={styles.heroSection}>
        <div className={styles.container}>
          <div className={styles.heroHeader}>
            <div className={styles.eyebrow}>
              <span className={styles.eyebrowDot} />
              <span>OLD HARDWARE. NEW POSSIBILITIES.</span>
            </div>

            <h1 className={styles.heroTitle}>
              EnderDeck<span className={styles.heroDot}>.</span>
            </h1>

            <p className={styles.heroTagline}>
              Your desktop. <span className={styles.heroTaglineMuted}>At your fingertips.</span>
            </p>

            <p className={styles.heroDesc}>
              A second life for your TFT35. One touch for your apps, audio, system stats, and AI
              agents. All on a display you already own.
            </p>

            <div className={styles.heroActions}>
              <Link className={styles.btnPrimary} to="/docs/quickstart">
                Build your deck <span aria-hidden="true">→</span>
              </Link>
              <Link className={styles.btnGhost} to="/docs/reference/serial-protocol">
                Explore the protocol <span aria-hidden="true">&gt;</span>
              </Link>
            </div>
          </div>

          <div className={styles.stageRow}>
            <aside className={styles.calloutLeft}>
              <div className={styles.calloutCode}>01 / THE DISPLAY</div>
              <div className={styles.calloutText}>
                Small footprint.
                <br />
                Full control.
              </div>
              <div className={styles.calloutRule}>
                <span className={styles.calloutLine} />
                <span className={styles.calloutKnob} />
              </div>
            </aside>

            <div className={styles.stageCenter}>
              <DeckPreview />
            </div>

            <aside className={styles.calloutRight}>
              <div className={styles.calloutCode}>480 × 320</div>
              <div className={styles.calloutText}>
                Every pixel
                <br />
                has a purpose.
              </div>
              <div className={styles.calloutRuleRight}>
                <span className={styles.calloutKnob} />
                <span className={styles.calloutLine} />
              </div>
            </aside>
          </div>

          <div className={styles.scrollCue} aria-hidden="true">
            ↓
          </div>
        </div>
      </section>

      <section className={styles.specStripSection}>
        <div className={styles.container}>
          <div className={styles.specStrip}>
            <div className={styles.specChip}>
              <span className={styles.specChipIcon}>▢</span>
              <div>
                <strong>480 × 320</strong>
                <span>16-bit FSMC 8080</span>
              </div>
            </div>
            <div className={styles.specChip}>
              <span className={styles.specChipIcon}>◈</span>
              <div>
                <strong>TFT35 E3 V3.0</strong>
                <span>STM32F207 @ 120 MHz</span>
              </div>
            </div>
            <div className={styles.specChip}>
              <span className={styles.specChipIcon}>⚡</span>
              <div>
                <strong>FreeRTOS + LVGL</strong>
                <span>4 Concurrent Tasks</span>
              </div>
            </div>
            <div className={styles.specChip}>
              <span className={styles.specChipIcon}>⛁</span>
              <div>
                <strong>W25Q64 + SD / USB</strong>
                <span>CRC32 Config &amp; R/O Media</span>
              </div>
            </div>
          </div>
        </div>
      </section>

      <section className={styles.sectionScreen}>
        <div className={styles.container}>
          <div className={styles.twoCol}>
            <div>
              <div className={styles.sectionKicker}>02 / ARCHITECTURE</div>
              <h2 className={styles.sectionH2}>Four concurrent tasks on 128 KB SRAM</h2>
              <p className={styles.lead}>
                Hardware polling, USART2 NDJSON parsing, LVGL rendering, and read-only FatFs
                storage run in separate FreeRTOS tasks. Plugging an SD card or USB stick never
                stalls a button press or an agent approval prompt.
              </p>
            </div>
            <div className={styles.specTable}>
              <div className={styles.specRow}>
                <span>MCU</span>
                <strong>STM32F207VCT6 @ 120 MHz</strong>
              </div>
              <div className={styles.specRow}>
                <span>Bootloader Offset</span>
                <strong>0x08008000 (Stock BTT SD)</strong>
              </div>
              <div className={styles.specRow}>
                <span>Display Bus</span>
                <strong>480×320 16-bit FSMC 8080</strong>
              </div>
              <div className={styles.specRow}>
                <span>Settings Flash</span>
                <strong>Onboard W25Q64 (CRC32)</strong>
              </div>
              <div className={styles.specRow}>
                <span>External Media</span>
                <strong>Read-Only SD (0:) &amp; USB (1:)</strong>
              </div>
            </div>
          </div>
        </div>
      </section>

      <section className={styles.sectionScreen}>
        <div className={styles.container}>
          <div className={styles.companionHeader}>
            <div>
              <div className={styles.sectionKicker}>03 / COMPANION APP</div>
              <h2 className={styles.sectionH2}>Native desktop tray app for every OS</h2>
              <p className={styles.lead}>
                Configure all 16 Deck buttons, tune backlight, buzzers, and startup subpage, stream
                Now Playing track progress, and launch 5-point calibration straight from your desktop.
              </p>
            </div>
            <div className={styles.companionActions}>
              <div className={styles.osSwitcher} role="tablist" aria-label="Companion OS previews">
                {OS_VIEWS.map((view) => (
                  <button
                    key={view.id}
                    type="button"
                    role="tab"
                    aria-selected={osTab === view.id}
                    className={`${styles.osTab} ${osTab === view.id ? styles.osTabActive : ''}`}
                    onClick={() => setOsTab(view.id)}
                  >
                    {view.label}
                  </button>
                ))}
              </div>
              <a
                className={styles.btnPrimary}
                href="https://github.com/lraton/tft35deck/releases"
                target="_blank"
                rel="noopener noreferrer"
              >
                Download Releases <span aria-hidden="true">→</span>
              </a>
            </div>
          </div>

          <div className={styles.companionStage}>
            <img
              className={styles.companionFrame}
              src={activeImg}
              alt={`EnderDeck Companion on ${activeView.label}`}
            />
            <p className={styles.companionCaption}>{activeView.caption}</p>
          </div>
        </div>
      </section>

      <section className={styles.sectionScreen}>
        <div className={styles.container}>
          <div className={styles.sectionKicker}>04 / DOCUMENTATION</div>
          <h2 className={styles.sectionTitle}>Start where you need</h2>
          <div className={styles.linkGrid}>
            <Link className={styles.linkCard} to="/docs/quickstart">
              <h3>Flash &amp; Calibrate</h3>
              <p>Build the binary, drop it on a FAT32 SD card, and run 5-point touch calibration.</p>
            </Link>
            <Link className={styles.linkCard} to="/docs/guides/hardware-wiring">
              <h3>Power &amp; Serial Wiring</h3>
              <p>Wire 5 V power and a USB-TTL adapter to the 5-pin RS232 header.</p>
            </Link>
            <Link className={styles.linkCard} to="/docs/reference/serial-protocol">
              <h3>NDJSON Wire Protocol</h3>
              <p>Push stats, deck layouts, notifications, and agent prompts from any host OS.</p>
            </Link>
          </div>
        </div>
      </section>
    </Layout>
  );
}
