// @ts-check

/** @type {import('@docusaurus/plugin-content-docs').SidebarsConfig} */
const sidebars = {
  docsSidebar: [
    'quickstart',
    {
      type: 'category',
      label: 'Learn',
      collapsed: false,
      items: ['learn/architecture', 'learn/ui-ux-design'],
    },
    {
      type: 'category',
      label: 'Guides',
      collapsed: false,
      items: ['guides/hardware-wiring', 'guides/offline-profiles', 'guides/companion-app', 'guides/mobile-app'],
    },
    {
      type: 'category',
      label: 'Reference',
      collapsed: false,
      items: ['reference/serial-protocol', 'reference/device-settings'],
    },
  ],
};

export default sidebars;
