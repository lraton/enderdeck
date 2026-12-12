package dev.enderdeck.mobile

import android.content.pm.ActivityInfo
import android.media.AudioManager
import android.media.ToneGenerator
import android.os.Build
import android.os.Bundle
import android.os.VibrationEffect
import android.os.Vibrator
import android.os.VibratorManager
import android.view.KeyEvent
import android.view.WindowManager
import androidx.activity.ComponentActivity
import androidx.activity.compose.setContent
import androidx.compose.runtime.LaunchedEffect
import androidx.compose.runtime.collectAsState
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableLongStateOf
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.remember
import androidx.compose.runtime.setValue
import androidx.core.view.WindowCompat
import androidx.core.view.WindowInsetsCompat
import androidx.core.view.WindowInsetsControllerCompat
import dev.enderdeck.mobile.data.SettingsStore
import dev.enderdeck.mobile.model.MobileSettings
import dev.enderdeck.mobile.model.RotationLockMode
import dev.enderdeck.mobile.model.VolumeKeysMode
import dev.enderdeck.mobile.net.UsbDeckClient
import dev.enderdeck.mobile.ui.EnderDeckRoot
import dev.enderdeck.mobile.ui.EnderDeckTheme
import kotlinx.coroutines.delay

class MainActivity : ComponentActivity() {
    private lateinit var client: UsbDeckClient
    private var lastInteractionMs = System.currentTimeMillis()
    private var toneGen: ToneGenerator? = null

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        val store = SettingsStore(applicationContext)
        client = UsbDeckClient(store)
        client.start()
        toneGen = try {
            ToneGenerator(AudioManager.STREAM_NOTIFICATION, 40)
        } catch (_: Exception) {
            null
        }

        setContent {
            val uiState by client.uiState.collectAsState()
            val settings by client.settings.collectAsState()
            var isDimmed by remember { mutableStateOf(false) }
            var interactionTick by remember { mutableLongStateOf(System.currentTimeMillis()) }

            // Apply window flags, brightness, immersive bars, and orientation
            LaunchedEffect(settings, isDimmed) {
                applyWindowPreferences(settings, isDimmed)
            }

            // Auto-dim inactivity watcher
            LaunchedEffect(settings.dimTimeoutIdx, interactionTick, isDimmed) {
                val timeoutMs = when (settings.dimTimeoutIdx) {
                    1 -> 60_000L
                    2 -> 180_000L
                    3 -> 300_000L
                    else -> 0L
                }
                if (timeoutMs > 0L && !isDimmed) {
                    delay(timeoutMs)
                    if (System.currentTimeMillis() - lastInteractionMs >= timeoutMs) {
                        isDimmed = true
                    }
                }
            }

            EnderDeckTheme(amoledBlack = settings.amoledBlack) {
                EnderDeckRoot(
                    uiState = uiState,
                    settings = settings,
                    isDimmed = isDimmed,
                    onWakeFromDim = {
                        lastInteractionMs = System.currentTimeMillis()
                        interactionTick = lastInteractionMs
                        isDimmed = false
                    },
                    onToggleManualDim = {
                        isDimmed = !isDimmed
                    },
                    onButtonClick = { btn, ev ->
                        lastInteractionMs = System.currentTimeMillis()
                        interactionTick = lastInteractionMs
                        if (settings.hapticsEnabled) performHaptic(ev == "long")
                        if (settings.soundsEnabled) toneGen?.startTone(ToneGenerator.TONE_PROP_BEEP, 30)
                        client.sendButtonPress(btn.id, ev)
                    },
                    onMixerChange = { ch, vol, muted ->
                        lastInteractionMs = System.currentTimeMillis()
                        interactionTick = lastInteractionMs
                        client.sendMixerChannel(ch, vol, muted)
                    },
                    onMediaCmd = { cmd ->
                        lastInteractionMs = System.currentTimeMillis()
                        interactionTick = lastInteractionMs
                        if (settings.hapticsEnabled) performHaptic(false)
                        client.sendMedia(cmd)
                    },
                    onAgentRespond = { id, confirm ->
                        lastInteractionMs = System.currentTimeMillis()
                        interactionTick = lastInteractionMs
                        if (settings.hapticsEnabled) performHaptic(false)
                        client.sendAgentResponse(id, confirm)
                    },
                    onUpdateSettings = { transform ->
                        lastInteractionMs = System.currentTimeMillis()
                        interactionTick = lastInteractionMs
                        client.updateSettings(transform)
                    },
                    onReconnect = {
                        lastInteractionMs = System.currentTimeMillis()
                        client.reconnect()
                    },
                    onDismissBanner = {
                        client.dismissBanner()
                    }
                )
            }
        }
    }

    override fun onDestroy() {
        super.onDestroy()
        client.stop()
        toneGen?.release()
        toneGen = null
    }

    override fun onKeyDown(keyCode: Int, event: KeyEvent?): Boolean {
        val settings = client.settings.value
        if (settings.volumeKeysMode != VolumeKeysMode.PHONE_VOLUME &&
            (keyCode == KeyEvent.KEYCODE_VOLUME_UP || keyCode == KeyEvent.KEYCODE_VOLUME_DOWN)
        ) {
            val delta = if (keyCode == KeyEvent.KEYCODE_VOLUME_UP) 5 else -5
            when (settings.volumeKeysMode) {
                VolumeKeysMode.PC_VOLUME -> {
                    val cur = client.uiState.value
                    val nextVol = (cur.masterVol + delta).coerceIn(0, 100)
                    client.sendMasterVolume(nextVol, cur.masterMuted && nextVol == 0, cur.micMuted)
                }
                VolumeKeysMode.BRIGHTNESS -> {
                    client.updateSettings { s ->
                        s.copy(brightness = (s.brightness + delta).coerceIn(10, 100))
                    }
                }
                VolumeKeysMode.PHONE_VOLUME -> Unit
            }
            if (settings.hapticsEnabled) performHaptic(false)
            return true
        }
        return super.onKeyDown(keyCode, event)
    }

    private fun applyWindowPreferences(settings: MobileSettings, isDimmed: Boolean) {
        if (settings.keepScreenOn) {
            window.addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON)
        } else {
            window.clearFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON)
        }

        val lp = window.attributes
        lp.screenBrightness = if (isDimmed) 0.02f else (settings.brightness / 100f).coerceIn(0.05f, 1.0f)
        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.P) {
            lp.layoutInDisplayCutoutMode =
                WindowManager.LayoutParams.LAYOUT_IN_DISPLAY_CUTOUT_MODE_SHORT_EDGES
        }
        window.attributes = lp

        requestedOrientation = when (settings.rotationLock) {
            RotationLockMode.SENSOR_LANDSCAPE -> ActivityInfo.SCREEN_ORIENTATION_SENSOR_LANDSCAPE
            RotationLockMode.LANDSCAPE_LEFT -> ActivityInfo.SCREEN_ORIENTATION_LANDSCAPE
            RotationLockMode.LANDSCAPE_RIGHT -> ActivityInfo.SCREEN_ORIENTATION_REVERSE_LANDSCAPE
        }

        WindowCompat.setDecorFitsSystemWindows(window, !settings.immersiveFullscreen)
        val controller = WindowInsetsControllerCompat(window, window.decorView)
        if (settings.immersiveFullscreen) {
            controller.systemBarsBehavior =
                WindowInsetsControllerCompat.BEHAVIOR_SHOW_TRANSIENT_BARS_BY_SWIPE
            controller.hide(WindowInsetsCompat.Type.systemBars())
        } else {
            controller.show(WindowInsetsCompat.Type.systemBars())
        }
    }

    @Suppress("DEPRECATION")
    private fun performHaptic(strong: Boolean) {
        val ms = if (strong) 35L else 14L
        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.S) {
            val vm = getSystemService(VibratorManager::class.java)
            vm?.defaultVibrator?.vibrate(
                VibrationEffect.createOneShot(ms, VibrationEffect.DEFAULT_AMPLITUDE)
            )
        } else {
            val vib = getSystemService(VIBRATOR_SERVICE) as? Vibrator
            vib?.vibrate(VibrationEffect.createOneShot(ms, VibrationEffect.DEFAULT_AMPLITUDE))
        }
    }
}
