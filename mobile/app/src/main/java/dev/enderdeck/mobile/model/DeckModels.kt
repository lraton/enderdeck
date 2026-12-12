package dev.enderdeck.mobile.model

enum class VolumeKeysMode(val id: Int, val label: String) {
    PC_VOLUME(0, "PC Master Volume"),
    BRIGHTNESS(1, "Screen Brightness"),
    PHONE_VOLUME(2, "Phone System Volume");

    companion object {
        fun fromId(id: Int): VolumeKeysMode = entries.firstOrNull { it.id == id } ?: PC_VOLUME
    }
}

enum class RotationLockMode(val id: Int, val label: String) {
    SENSOR_LANDSCAPE(0, "Auto Landscape"),
    LANDSCAPE_LEFT(1, "Lock Left"),
    LANDSCAPE_RIGHT(2, "Lock Right");

    companion object {
        fun fromId(id: Int): RotationLockMode = entries.firstOrNull { it.id == id } ?: SENSOR_LANDSCAPE
    }
}

data class DeckButton(
    val page: Int,
    val index: Int,
    val id: String,
    val label: String,
    val color: Long,
    val activeToggle: Boolean = false
)

data class DeckPage(
    val index: Int,
    val name: String,
    val cols: Int = 4,
    val rows: Int = 2
)

data class SysStats(
    val cpu: Int = 0,
    val ram: Int = 0,
    val gpu: Int = 0,
    val tempC: Int = 0,
    val diskPct: Int = 0,
    val netRxMbps: Int = 0,
    val netTxMbps: Int = 0,
    val procs: Int = 0
)

data class MixerChannel(
    val id: String,
    val ch: Int,
    val name: String,
    val kind: String = "out",
    val vol: Int = 75,
    val muted: Boolean = false
)

data class TrackInfo(
    val title: String = "No Track Playing",
    val artist: String = "EnderDeck Media",
    val pct: Int = 0,
    val posMs: Long = 0L,
    val durMs: Long = 0L,
    val updatedAtMs: Long = 0L,
    val playing: Boolean = false
)

data class AgentInfo(
    val id: String,
    val name: String,
    val kind: String,
    val model: String,
    val state: String,
    val msg: String,
    val timestampMs: Long = System.currentTimeMillis()
)

data class AgentLogLine(
    val ts: String,
    val agentId: String,
    val state: String,
    val text: String
)

data class NotifyItem(
    val app: String,
    val title: String,
    val body: String,
    val timestampMs: Long = System.currentTimeMillis()
)

data class MobileSettings(
    val brightness: Int = 85,
    val keepScreenOn: Boolean = true,
    val immersiveFullscreen: Boolean = true,
    val amoledBlack: Boolean = false,
    val uiStyle: Int = 0, // 0=Rounded, 1=Flat, 2=Minimal
    val dimTimeoutIdx: Int = 0, // 0=Off, 1=60s, 2=180s, 3=300s
    val volumeKeysMode: VolumeKeysMode = VolumeKeysMode.PC_VOLUME,
    val hapticsEnabled: Boolean = true,
    val soundsEnabled: Boolean = true,
    val startupTab: Int = 0, // 0=Deck, 1=Telem, 2=Audio, 3=Agents, 4=Settings
    val rotationLock: RotationLockMode = RotationLockMode.SENSOR_LANDSCAPE,
    val usbPort: Int = 17351
)

data class DeckUiState(
    val pcConnected: Boolean = false,
    val lastError: String? = null,
    val rxCount: Long = 0,
    val txCount: Long = 0,
    val clockHhmm: String = "--:--",
    val clockDate: String = "USB Cable Mode",
    val sys: SysStats = SysStats(),
    val masterVol: Int = 75,
    val masterMuted: Boolean = false,
    val micMuted: Boolean = false,
    val track: TrackInfo = TrackInfo(),
    val mixer: List<MixerChannel> = listOf(
        MixerChannel("master", 0, "Master", "out", 75, false)
    ),
    val pages: List<DeckPage> = defaultDeckPages(),
    val buttons: List<DeckButton> = defaultDeckButtons(),
    val agents: List<AgentInfo> = emptyList(),
    val agentLogs: List<AgentLogLine> = emptyList(),
    val notifications: List<NotifyItem> = emptyList(),
    val activeBanner: NotifyItem? = null
)

fun defaultDeckPages(): List<DeckPage> = listOf(
    DeckPage(0, "Apps", 4, 2),
    DeckPage(1, "Dev & Media", 4, 2)
)

fun defaultDeckButtons(): List<DeckButton> = listOf(
    DeckButton(0, 0, "browser", "Browser", 0x38BDF8),
    DeckButton(0, 1, "terminal", "Terminal", 0x3FD975),
    DeckButton(0, 2, "files", "Files", 0xF59E0B),
    DeckButton(0, 3, "editor", "Editor", 0xA78BFA),
    DeckButton(0, 4, "mail", "Mail", 0x38BDF8),
    DeckButton(0, 5, "music", "Music", 0xEF4444),
    DeckButton(0, 6, "calc", "Calc", 0xF59E0B),
    DeckButton(0, 7, "settings", "Settings", 0x94A3B8),
    DeckButton(1, 0, "git_sync", "Git Sync", 0xF59E0B),
    DeckButton(1, 1, "docker", "Docker", 0x38BDF8),
    DeckButton(1, 2, "build", "Build", 0x3FD975),
    DeckButton(1, 3, "tests", "Run Tests", 0xA78BFA),
    DeckButton(1, 4, "obs_rec", "OBS Rec", 0xEF4444),
    DeckButton(1, 5, "mic_mute", "Mic Mute", 0xEF4444),
    DeckButton(1, 6, "screenshot", "Snip", 0xF59E0B),
    DeckButton(1, 7, "lock_pc", "Lock PC", 0x64748B)
)
