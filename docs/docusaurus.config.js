// @ts-check
import {themes as prismThemes} from 'prism-react-renderer';

/** @type {import('@docusaurus/types').Config} */
const config = {
  title: 'EnderDeck',
  tagline: 'Turn a BTT TFT35 E3 V3.0 into a Desktop Command Deck',
  favicon: 'img/logo.svg',

  url: 'https://enderdeck.github.io',
  baseUrl: '/',

  organizationName: 'enderdeck',
  projectName: 'enderdeck',

  onBrokenLinks: 'throw',
  markdown: {
    mermaid: true,
    hooks: {
      onBrokenMarkdownLinks: 'warn',
    },
  },
  themes: ['@docusaurus/theme-mermaid'],

  i18n: {
    defaultLocale: 'en',
    locales: ['en'],
  },

  presets: [
    [
      'classic',
      /** @type {import('@docusaurus/preset-classic').Options} */
      ({
        docs: {
          path: 'content',
          sidebarPath: './sidebars.js',
          routeBasePath: 'docs',
        },
        blog: false,
        theme: {
          customCss: './src/css/custom.css',
        },
      }),
    ],
  ],

  themeConfig:
    /** @type {import('@docusaurus/preset-classic').ThemeConfig} */
    ({
      colorMode: {
        defaultMode: 'dark',
        disableSwitch: false,
        respectPrefersColorScheme: true,
      },
      navbar: {
        title: 'EnderDeck.',
        logo: {
          alt: 'EnderDeck',
          src: 'img/logo.svg',
        },
        items: [
          { to: '/docs/learn/architecture', label: 'Overview', position: 'left' },
          { to: '/docs/guides/hardware-wiring', label: 'Hardware', position: 'left' },
          { to: '/docs/reference/serial-protocol', label: 'Protocol </>', position: 'left' },
          { to: '/downloads', label: 'Downloads', position: 'left' },
          {
            to: '/docs/quickstart',
            label: 'Get started ↗',
            position: 'right',
            className: 'navbar-cta-btn',
          },
        ],
      },
      footer: {
        style: 'dark',
        links: [
          {
            title: 'Start',
            items: [
              { label: 'Quick Start', to: '/docs/quickstart' },
              { label: 'Downloads', to: '/downloads' },
              { label: 'Hardware Wiring', to: '/docs/guides/hardware-wiring' },
              { label: 'Offline DECK.TXT', to: '/docs/guides/offline-profiles' },
            ],
          },
          {
            title: 'System',
            items: [
              { label: 'Firmware Architecture', to: '/docs/learn/architecture' },
              { label: 'UI & UX Design', to: '/docs/learn/ui-ux-design' },
              { label: 'Device Settings', to: '/docs/reference/device-settings' },
            ],
          },
          {
            title: 'Host',
            items: [
              { label: 'Serial Protocol (NDJSON)', to: '/docs/reference/serial-protocol' },
              { label: 'Companion App', to: '/docs/guides/companion-app' },
            ],
          },
        ],
        copyright: `Copyright © ${new Date().getFullYear()} EnderDeck Contributors.`,
      },
      prism: {
        theme: prismThemes.github,
        darkTheme: prismThemes.dracula,
        additionalLanguages: ['json', 'bash', 'c', 'ini', 'python'],
      },
    }),
};

export default config;
