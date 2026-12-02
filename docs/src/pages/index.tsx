import React from 'react';
import Link from '@docusaurus/Link';
import Layout from '@theme/Layout';
import DeckPreview from '../components/DeckPreview';
import styles from './index.module.css';

export default function Home(): JSX.Element {
  return (
    <Layout
      title="EnderDeck"
      description="Custom FreeRTOS and LVGL firmware turning a BTT TFT35 E3 V3.0 into a desktop StreamDeck, PC telemetry monitor, audio mixer, and AI agent approval console."
    >
      <section className={styles.heroScreen}>
        <div className={styles.container}>
          <div className={styles.heroGrid}>
            <div>
              <h1 className={styles.title}>
                EnderDeck: your TFT35 E3 V3.0, rebuilt as a desktop command deck.
              </h1>
              <p className={styles.subtitle}>
                Vertical module scrolling, horizontal per-module pages, 4-arc telemetry, 4-channel
                audio mixer, and AI agent Confirm/Deny prompts over a single 115200-baud serial link.
              </p>
              <div className={styles.actions}>
                <Link className="button button--primary button--lg" to="/docs/quickstart">
                  Quick Start
                </Link>
                <Link className="button button--secondary button--lg" to="/docs/reference/serial-protocol">
                  Serial Protocol
                </Link>
              </div>
            </div>

            <DeckPreview />
          </div>
        </div>
      </section>

      <section className={styles.sectionScreen}>
        <div className={styles.container}>
          <div className={styles.twoCol}>
            <div>
              <h2>Four concurrent tasks on 128 KB SRAM</h2>
              <p className={styles.lead}>
                Hardware polling, USART2 NDJSON parsing, LVGL rendering, and read-only FatFs
                storage run in separate FreeRTOS tasks. Plugging an SD card or USB stick never
                stalls a button press or an agent approval prompt.
              </p>
            </div>
            <div className={styles.specTable}>
              <div className={styles.specRow}><span>MCU</span><strong>STM32F207VCT6 @ 120 MHz</strong></div>
              <div className={styles.specRow}><span>Bootloader Offset</span><strong>0x08008000 (Stock BTT SD)</strong></div>
              <div className={styles.specRow}><span>Display Bus</span><strong>480×320 16-bit FSMC 8080</strong></div>
              <div className={styles.specRow}><span>Settings Flash</span><strong>Onboard W25Q64 (CRC32)</strong></div>
              <div className={styles.specRow}><span>External Media</span><strong>Read-Only SD (0:) &amp; USB (1:)</strong></div>
            </div>
          </div>
        </div>
      </section>

      <section className={styles.sectionScreen}>
        <div className={styles.container}>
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
