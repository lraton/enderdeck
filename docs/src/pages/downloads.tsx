import React from 'react';
import Layout from '@theme/Layout';
import Link from '@docusaurus/Link';
import styles from './downloads.module.css';

const LATEST_URL = 'https://github.com/lraton/enderdeck/releases/tag/latest';
const RELEASES_URL = 'https://github.com/lraton/enderdeck/releases';

export default function Downloads(): JSX.Element {
  return (
    <Layout
      title="Downloads"
      description="Download EnderDeck STM32 firmware binaries and cross-platform Companion App installers for Windows, macOS, and Linux."
    >
      <main className={styles.page}>
        <div className={styles.container}>
          <header className={styles.header}>
            <div className={styles.kicker}>RELEASES &amp; BINARIES</div>
            <h1 className={styles.title}>Download EnderDeck</h1>
            <p className={styles.subtitle}>
              Pre-built firmware for BigTreeTech TFT35 E3 V3.0 and native desktop Companion App
              installers for Windows, macOS, and Linux.
            </p>
            <div className={styles.headerActions}>
              <a
                className={styles.btnPrimary}
                href={LATEST_URL}
                target="_blank"
                rel="noopener noreferrer"
              >
                Latest Rolling Build →
              </a>
              <a
                className={styles.btnGhost}
                href={RELEASES_URL}
                target="_blank"
                rel="noopener noreferrer"
              >
                All Tagged Releases
              </a>
            </div>
          </header>

          <section className={styles.section}>
            <div className={styles.kicker}>01 / DISPLAY FIRMWARE</div>
            <h2 className={styles.sectionTitle}>STM32F207VCT6 Firmware</h2>
            <div className={styles.fwCard}>
              <div className={styles.fwInfo}>
                <div className={styles.badge}>v1.0.0-beta.1 · BTT TFT35 E3 V3.0</div>
                <h3>BIGTREE_TFT35_V3.0_E3.EnderDeck.bin</h3>
                <p>
                  Linked at <code>0x08008000</code> for the stock 32 KB BigTreeTech SD bootloader.
                  Copy to a FAT32 SD card root (rename to <code>BIGTREE_TFT35_V3.0_E3.bin</code> if
                  your bootloader requires the stock name) and power on.
                </p>
              </div>
              <div className={styles.fwActions}>
                <a
                  className={styles.btnPrimary}
                  href={LATEST_URL}
                  target="_blank"
                  rel="noopener noreferrer"
                >
                  Download .bin
                </a>
                <Link className={styles.btnGhost} to="/docs/quickstart">
                  Flashing Guide
                </Link>
              </div>
            </div>
          </section>

          <section className={styles.section}>
            <div className={styles.kicker}>02 / DESKTOP COMPANION APP</div>
            <h2 className={styles.sectionTitle}>Tauri v2 Native Installers</h2>
            <div className={styles.grid}>
              <div className={styles.card}>
                <div className={styles.osTag}>Windows 11 / 10 (x64)</div>
                <h3>.exe / .msi Installer</h3>
                <ul>
                  <li>Dynamic Core Audio (Master, Mic &amp; active per-app sessions)</li>
                  <li>Live SMTC Now Playing timeline &amp; N-page Mobile Deck Editor</li>
                  <li>PC OS connect/disconnect alerts &amp; 1-click USB ADB auto-updater</li>
                </ul>
                <a
                  className={styles.btnPrimary}
                  href={LATEST_URL}
                  target="_blank"
                  rel="noopener noreferrer"
                >
                  Download for Windows
                </a>
              </div>

              <div className={styles.card}>
                <div className={styles.osTag}>macOS (Universal · Apple Silicon &amp; Intel)</div>
                <h3>.dmg Disk Image</h3>
                <ul>
                  <li>AppleScript audio, Now Playing &amp; two-way mic/master sync</li>
                  <li>Remote TFT Settings, OS alerts &amp; 1-click Android USB ADB bridge</li>
                  <li>Menu bar tray + LaunchAgent autostart</li>
                  <li>Unsigned build: if Gatekeeper blocks first open, run <code>xattr -cr "/Applications/EnderDeck Companion.app"</code></li>
                </ul>
                <a
                  className={styles.btnPrimary}
                  href={LATEST_URL}
                  target="_blank"
                  rel="noopener noreferrer"
                >
                  Download for macOS
                </a>
              </div>

              <div className={styles.card}>
                <div className={styles.osTag}>Linux (x86_64)</div>
                <h3>.AppImage / .deb Package</h3>
                <ul>
                  <li>PulseAudio / PipeWire (pactl) &amp; MPRIS (playerctl)</li>
                  <li>Built-in dialout / udev diagnostics &amp; OS connect/disconnect alerts</li>
                  <li>XDG autostart, AppIndicator tray &amp; Android USB ADB bridge</li>
                </ul>
                <a
                  className={styles.btnPrimary}
                  href={LATEST_URL}
                  target="_blank"
                  rel="noopener noreferrer"
                >
                  Download for Linux
                </a>
              </div>

              <div className={styles.card}>
                <div className={styles.osTag}>Android 8.0+ (Landscape USB Deck)</div>
                <h3>EnderDeck-Mobile.apk</h3>
                <ul>
                  <li>Swipeable N-page × N-tile Deck over USB ADB (no Wi-Fi required)</li>
                  <li>Dynamic Active Mixer, live track progress &amp; Terminal AI Agents</li>
                  <li>AMOLED black, Volume-Key PC Knob &amp; in-app + USB updates</li>
                </ul>
                <a
                  className={styles.btnPrimary}
                  href={LATEST_URL}
                  target="_blank"
                  rel="noopener noreferrer"
                >
                  Download Android APK
                </a>
              </div>
            </div>
          </section>
        </div>
      </main>
    </Layout>
  );
}
