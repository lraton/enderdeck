---
id: offline-profiles
title: Offline Profiles (DECK.TXT)
---

Even without a PC companion app connected, you can customize your Stream Deck buttons offline using a read-only `DECK.TXT` file.

## Usage

1. Create a plain text file named `DECK.TXT` in the root of your FAT32 **SD card** (`0:/DECK.TXT`) or **USB flash drive** (`1:/DECK.TXT`).
2. Add one `btn_set` NDJSON command per line (see [Serial Protocol](../reference/serial-protocol.md)):

```json
{"t":"btn_set","p":0,"i":0,"id":"vscode","lbl":"VS Code","col":58623,"on":0}
{"t":"btn_set","p":0,"i":1,"id":"build","lbl":"Build","col":1096065,"on":0}
{"t":"btn_set","p":1,"i":0,"id":"deploy","lbl":"Deploy","col":16096779,"on":0}
```

3. Insert the SD card or USB drive — `Task_Storage` mounts it read-only and applies the layout automatically.
4. Open **Quick → Storage** to inspect mounted files or trigger **Refresh**.
