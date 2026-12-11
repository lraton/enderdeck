package dev.enderdeck.mobile.net

import dev.enderdeck.mobile.BuildConfig
import dev.enderdeck.mobile.data.SettingsStore
import dev.enderdeck.mobile.model.AgentInfo
import dev.enderdeck.mobile.model.DeckUiState
import dev.enderdeck.mobile.model.MobileSettings
import dev.enderdeck.mobile.model.NotifyItem
import dev.enderdeck.mobile.model.SysStats
import dev.enderdeck.mobile.model.TrackInfo
import kotlinx.coroutines.CoroutineScope
import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.Job
import kotlinx.coroutines.SupervisorJob
import kotlinx.coroutines.delay
import kotlinx.coroutines.flow.MutableStateFlow
import kotlinx.coroutines.flow.StateFlow
import kotlinx.coroutines.flow.asStateFlow
import kotlinx.coroutines.flow.update
import kotlinx.coroutines.isActive
import kotlinx.coroutines.launch
import org.json.JSONObject
import java.io.BufferedReader
import java.io.BufferedWriter
import java.io.InputStreamReader
import java.io.OutputStreamWriter
import java.net.InetSocketAddress
import java.net.Socket
import java.util.concurrent.LinkedBlockingQueue

class UsbDeckClient(private val store: SettingsStore) {
    private val scope = CoroutineScope(SupervisorJob() + Dispatchers.IO)
    private val txQueue = LinkedBlockingQueue<String>()

    private val _settings = MutableStateFlow(store.loadSettings())
    val settings: StateFlow<MobileSettings> = _settings.asStateFlow()

    private val _uiState = MutableStateFlow(DeckUiState(buttons = store.loadButtons()))
    val uiState: StateFlow<DeckUiState> = _uiState.asStateFlow()

    @Volatile
    private var reconnectFlag = false
    private var workerJob: Job? = null

    fun start() {
        if (workerJob != null) return
        workerJob = scope.launch {
            while (isActive) {
                reconnectFlag = false
                val port = _settings.value.usbPort
                runSession(port)
                _uiState.update { it.copy(pcConnected = false) }
                delay(1500)
            }
        }
    }

    fun stop() {
        workerJob?.cancel()
        workerJob = null
    }

    fun reconnect() {
        reconnectFlag = true
    }

    fun updateSettings(transform: (MobileSettings) -> MobileSettings) {
        val next = transform(_settings.value)
        _settings.value = next
        store.saveSettings(next)
        if (_uiState.value.pcConnected) {
            sendCfgSync(next)
        }
    }

    fun dismissBanner() {
        _uiState.update { it.copy(activeBanner = null) }
    }

    fun sendButtonPress(id: String, ev: String = "click") {
        enqueue(
            JSONObject().apply {
                put("t", "btn")
                put("id", id)
                put("ev", ev)
            }
        )
    }

    fun sendMasterVolume(vol: Int, muted: Boolean, micMuted: Boolean) {
        val clamped = vol.coerceIn(0, 100)
        _uiState.update { st ->
            st.copy(
                masterVol = clamped,
                masterMuted = muted,
                micMuted = micMuted,
                mixer = st.mixer.map { ch ->
                    when (ch.ch) {
                        0 -> ch.copy(vol = clamped, muted = muted)
                        1 -> ch.copy(muted = micMuted)
                        else -> ch
                    }
                }
            )
        }
        enqueue(
            JSONObject().apply {
                put("t", "vol_set")
                put("v", clamped)
                put("m", if (muted) 1 else 0)
                put("mic", if (micMuted) 1 else 0)
            }
        )
    }

    fun sendMixerChannel(chIdx: Int, vol: Int, muted: Boolean) {
        val clamped = vol.coerceIn(0, 100)
        _uiState.update { st ->
            st.copy(
                masterVol = if (chIdx == 0) clamped else st.masterVol,
                masterMuted = if (chIdx == 0) muted else st.masterMuted,
                micMuted = if (chIdx == 1) muted else st.micMuted,
                mixer = st.mixer.map { c ->
                    if (c.ch == chIdx) c.copy(vol = clamped, muted = muted) else c
                }
            )
        }
        enqueue(
            JSONObject().apply {
                put("t", "mix_set")
                put("ch", chIdx)
                put("v", clamped)
                put("m", if (muted) 1 else 0)
            }
        )
    }

    fun sendMedia(cmd: String) {
        enqueue(
            JSONObject().apply {
                put("t", "media")
                put("cmd", cmd)
            }
        )
    }

    fun sendAgentResponse(id: String, confirm: Boolean) {
        _uiState.update { st ->
            st.copy(
                agents = st.agents.map { ag ->
                    if (ag.id == id) {
                        ag.copy(state = if (confirm) "run" else "idle")
                    } else {
                        ag
                    }
                }
            )
        }
        enqueue(
            JSONObject().apply {
                put("t", "agent_resp")
                put("id", id)
                put("act", if (confirm) "confirm" else "deny")
            }
        )
    }

    private fun sendHello() {
        enqueue(
            JSONObject().apply {
                put("t", "hello")
                put("fw", BuildConfig.VERSION_NAME)
                put("hw", "ANDROID_USB")
                put("name", "EnderDeck Mobile")
            }
        )
    }

    private fun sendCfgSync(s: MobileSettings) {
        enqueue(
            JSONObject().apply {
                put("t", "cfg_sync")
                put("bright", s.brightness)
                put("led_en", 1)
                put("led_mode", 0)
                put("beep_m", if (s.soundsEnabled) 1 else 0)
                put("beep_t", if (s.hapticsEnabled) 1 else 0)
                put("beep_e", if (s.soundsEnabled) 1 else 0)
                put("beep_a", if (s.soundsEnabled) 1 else 0)
                put("style", s.uiStyle)
                put("dim", s.dimTimeoutIdx)
                put("knob", if (s.volumeKeysMode.id == 1) 1 else 0)
                put("start_mod", s.startupTab)
                put("start_page", 0)
            }
        )
    }

    private fun enqueue(obj: JSONObject) {
        if (txQueue.size < 96) {
            txQueue.offer(obj.toString())
        }
    }

    private suspend fun runSession(port: Int) {
        var socket: Socket? = null
        try {
            val s = Socket()
            s.connect(InetSocketAddress("127.0.0.1", port), 1500)
            s.tcpNoDelay = true
            s.soTimeout = 100
            socket = s

            txQueue.clear()
            val writer = BufferedWriter(OutputStreamWriter(s.getOutputStream(), Charsets.UTF_8))
            val reader = BufferedReader(InputStreamReader(s.getInputStream(), Charsets.UTF_8))

            sendHello()
            var lastHelloMs = System.currentTimeMillis()
            var lastRxMs = System.currentTimeMillis()

            _uiState.update { it.copy(lastError = null) }

            while (!reconnectFlag && !s.isClosed) {
                while (true) {
                    val line = txQueue.poll() ?: break
                    writer.write(line)
                    writer.write("\n")
                    _uiState.update { it.copy(txCount = it.txCount + 1) }
                }
                writer.flush()

                val now = System.currentTimeMillis()
                if (now - lastHelloMs >= 5000L) {
                    sendHello()
                    lastHelloMs = now
                }

                try {
                    val line = reader.readLine() ?: break
                    if (line.isNotBlank()) {
                        handleIncomingLine(line.trim())
                        lastRxMs = System.currentTimeMillis()
                    }
                } catch (_: java.net.SocketTimeoutException) {
                    if (_uiState.value.pcConnected && now - lastRxMs > 12_000L) {
                        break
                    }
                }
            }
        } catch (e: Exception) {
            _uiState.update {
                it.copy(
                    pcConnected = false,
                    lastError = e.message ?: "Waiting for USB ADB tunnel on 127.0.0.1:$port"
                )
            }
        } finally {
            try {
                socket?.close()
            } catch (_: Exception) {
            }
        }
    }

    private fun handleIncomingLine(line: String) {
        val obj = try {
            JSONObject(line)
        } catch (_: Exception) {
            return
        }
        val t = obj.optString("t", "")
        if (t.isEmpty()) return

        _uiState.update { st ->
            var next = st.copy(pcConnected = true, rxCount = st.rxCount + 1, lastError = null)
            when (t) {
                "sys" -> {
                    next = next.copy(
                        sys = SysStats(
                            cpu = obj.optInt("cpu", st.sys.cpu),
                            ram = obj.optInt("ram", st.sys.ram),
                            gpu = obj.optInt("gpu", st.sys.gpu),
                            tempC = obj.optInt("tmp", st.sys.tempC),
                            diskPct = obj.optInt("disk", st.sys.diskPct),
                            netRxMbps = obj.optInt("rx", st.sys.netRxMbps),
                            netTxMbps = obj.optInt("tx", st.sys.netTxMbps),
                            procs = obj.optInt("procs", st.sys.procs)
                        )
                    )
                }
                "time" -> {
                    next = next.copy(
                        clockHhmm = obj.optString("hm", st.clockHhmm),
                        clockDate = obj.optString("dt", st.clockDate)
                    )
                }
                "vol" -> {
                    val v = obj.optInt("v", st.masterVol).coerceIn(0, 100)
                    val m = obj.optInt("m", 0) != 0
                    val mic = obj.optInt("mic", 0) != 0
                    val play = obj.optInt("play", 0) != 0
                    next = next.copy(
                        masterVol = v,
                        masterMuted = m,
                        micMuted = mic,
                        track = st.track.copy(playing = play),
                        mixer = st.mixer.map { ch ->
                            when (ch.ch) {
                                0 -> ch.copy(vol = v, muted = m)
                                1 -> ch.copy(muted = mic)
                                else -> ch
                            }
                        }
                    )
                }
                "mix" -> {
                    val chIdx = obj.optInt("ch", 0)
                    val v = obj.optInt("v", 75).coerceIn(0, 100)
                    val m = obj.optInt("m", 0) != 0
                    next = next.copy(
                        mixer = st.mixer.map { c ->
                            if (c.ch == chIdx) c.copy(vol = v, muted = m) else c
                        }
                    )
                }
                "track" -> {
                    next = next.copy(
                        track = TrackInfo(
                            title = obj.optString("title", st.track.title),
                            artist = obj.optString("artist", st.track.artist),
                            pct = obj.optInt("pct", st.track.pct).coerceIn(0, 100),
                            playing = obj.optInt("play", if (st.track.playing) 1 else 0) != 0
                        )
                    )
                }
                "agent" -> {
                    val id = obj.optString("id", "")
                    if (id.isNotEmpty()) {
                        val rec = AgentInfo(
                            id = id,
                            name = obj.optString("name", id),
                            kind = obj.optString("kind", "generic"),
                            model = obj.optString("model", "default"),
                            state = obj.optString("st", "run"),
                            msg = obj.optString("msg", "")
                        )
                        val updated = st.agents.filterNot { it.id == id } + rec
                        next = next.copy(agents = updated.sortedByDescending { it.state == "wait" })
                    }
                }
                "notify" -> {
                    val item = NotifyItem(
                        app = obj.optString("app", "PC"),
                        title = obj.optString("title", "Notification"),
                        body = obj.optString("body", "")
                    )
                    next = next.copy(
                        notifications = (listOf(item) + st.notifications).take(12),
                        activeBanner = item
                    )
                }
                "btn_set" -> {
                    val p = obj.optInt("p", 0)
                    val idx = obj.optInt("i", 0)
                    val id = obj.optString("id", "")
                    val lbl = obj.optString("lbl", "")
                    val col = obj.optLong("col", 0x38BDF8)
                    val on = obj.optInt("on", 0) != 0
                    val updated = st.buttons.map { b ->
                        if (b.page == p && b.index == idx) {
                            b.copy(
                                id = if (id.isNotEmpty()) id else b.id,
                                label = if (lbl.isNotEmpty()) lbl else b.label,
                                color = col,
                                activeToggle = on
                            )
                        } else {
                            b
                        }
                    }
                    store.saveButtons(updated)
                    next = next.copy(buttons = updated)
                }
                "cfg_get" -> {
                    sendCfgSync(_settings.value)
                }
                "cfg_set" -> {
                    val cur = _settings.value
                    val updated = cur.copy(
                        brightness = obj.optInt("bright", cur.brightness).coerceIn(10, 100),
                        uiStyle = obj.optInt("style", cur.uiStyle).coerceIn(0, 2),
                        dimTimeoutIdx = obj.optInt("dim", cur.dimTimeoutIdx).coerceIn(0, 3),
                        soundsEnabled = obj.optInt("beep_m", if (cur.soundsEnabled) 1 else 0) != 0,
                        hapticsEnabled = obj.optInt("beep_t", if (cur.hapticsEnabled) 1 else 0) != 0,
                        startupTab = obj.optInt("start_mod", cur.startupTab).coerceIn(0, 4)
                    )
                    _settings.value = updated
                    store.saveSettings(updated)
                    sendCfgSync(updated)
                }
            }
            next
        }
    }
}
