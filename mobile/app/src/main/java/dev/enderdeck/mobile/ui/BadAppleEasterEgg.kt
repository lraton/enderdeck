package dev.enderdeck.mobile.ui

import android.media.AudioAttributes
import android.media.AudioFormat
import android.media.AudioTrack
import androidx.compose.foundation.BorderStroke
import androidx.compose.foundation.Canvas
import androidx.compose.foundation.background
import androidx.compose.foundation.border
import androidx.compose.foundation.clickable
import androidx.compose.foundation.interaction.MutableInteractionSource
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.width
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.material3.Surface
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.runtime.DisposableEffect
import androidx.compose.runtime.LaunchedEffect
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableIntStateOf
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.remember
import androidx.compose.runtime.setValue
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.geometry.Offset
import androidx.compose.ui.geometry.Size
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.graphics.Path
import androidx.compose.ui.graphics.drawscope.DrawScope
import androidx.compose.ui.text.font.FontFamily
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.delay
import kotlinx.coroutines.isActive
import kotlinx.coroutines.withContext
import kotlin.math.PI
import kotlin.math.abs
import kotlin.math.cos
import kotlin.math.roundToInt
import kotlin.math.sin
import kotlin.math.sqrt

private const val ASCII_RAMP = " .:-=+*#%@"

// Bad Apple!! iconic main riff frequencies (Hz), 16th-note steps at 138 BPM
private val BAD_APPLE_MELODY_HZ = floatArrayOf(
    311.13f, 349.23f, 392.00f, 415.30f, 466.16f, 0f, 622.25f, 554.37f,
    466.16f, 0f, 311.13f, 0f, 466.16f, 415.30f, 392.00f, 349.23f,
    311.13f, 349.23f, 392.00f, 415.30f, 466.16f, 0f, 415.30f, 392.00f,
    349.23f, 311.13f, 349.23f, 392.00f, 349.23f, 311.13f, 293.66f, 349.23f,
    311.13f, 349.23f, 392.00f, 415.30f, 466.16f, 0f, 622.25f, 554.37f,
    466.16f, 0f, 311.13f, 0f, 466.16f, 415.30f, 392.00f, 349.23f,
    311.13f, 349.23f, 392.00f, 415.30f, 466.16f, 0f, 554.37f, 622.25f,
    698.46f, 0f, 622.25f, 554.37f, 466.16f, 0f, 392.00f, 0f
)

@Composable
fun BadAppleEasterEggOverlay(onClose: () -> Unit) {
    var asciiMode by remember { mutableStateOf(false) }
    var muted by remember { mutableStateOf(false) }
    var frame by remember { mutableIntStateOf(0) }

    // 30 FPS animation clock
    LaunchedEffect(Unit) {
        while (isActive) {
            delay(33L)
            frame = (frame + 1) % 900
        }
    }

    // 8-bit square-wave synth playback on IO thread
    LaunchedEffect(muted) {
        if (muted) return@LaunchedEffect
        withContext(Dispatchers.IO) {
            var track: AudioTrack? = null
            try {
                val sampleRate = 22050
                val stepSec = 60.0 / 138.0 / 2.0 // 8th-note pulse (~217ms)
                val stepSamples = (sampleRate * stepSec).roundToInt()
                val minBuf = AudioTrack.getMinBufferSize(
                    sampleRate,
                    AudioFormat.CHANNEL_OUT_MONO,
                    AudioFormat.ENCODING_PCM_16BIT
                ).coerceAtLeast(stepSamples * 2)

                track = AudioTrack.Builder()
                    .setAudioAttributes(
                        AudioAttributes.Builder()
                            .setUsage(AudioAttributes.USAGE_GAME)
                            .setContentType(AudioAttributes.CONTENT_TYPE_MUSIC)
                            .build()
                    )
                    .setAudioFormat(
                        AudioFormat.Builder()
                            .setEncoding(AudioFormat.ENCODING_PCM_16BIT)
                            .setSampleRate(sampleRate)
                            .setChannelMask(AudioFormat.CHANNEL_OUT_MONO)
                            .build()
                    )
                    .setBufferSizeInBytes(minBuf)
                    .setTransferMode(AudioTrack.MODE_STREAM)
                    .build()

                track.play()
                val buf = ShortArray(stepSamples)
                var stepIdx = 0
                while (isActive) {
                    val freq = BAD_APPLE_MELODY_HZ[stepIdx % BAD_APPLE_MELODY_HZ.size]
                    val period = if (freq > 0f) sampleRate / freq else 0f
                    for (i in 0 until stepSamples) {
                        val env = if (i > stepSamples * 0.85f) {
                            1f - (i - stepSamples * 0.85f) / (stepSamples * 0.15f)
                        } else {
                            1f
                        }
                        val sample = if (period > 0f) {
                            val phase = (i % period) / period
                            if (phase < 0.5f) 2400f * env else -2400f * env
                        } else {
                            0f
                        }
                        buf[i] = sample.roundToInt().toShort()
                    }
                    track.write(buf, 0, buf.size)
                    stepIdx++
                }
            } catch (_: Exception) {
            } finally {
                try {
                    track?.stop()
                    track?.release()
                } catch (_: Exception) {
                }
            }
        }
    }

    DisposableEffect(Unit) {
        onDispose { }
    }

    val inverted = (frame / 150) % 2 == 1 && frame >= 300 && frame < 750
    val bgColor = if (inverted) Color(0xFFF5F5F5) else Color(0xFF050505)
    val fgColor = if (inverted) Color(0xFF050505) else Color(0xFFF5F5F5)

    Box(
        modifier = Modifier
            .fillMaxSize()
            .background(bgColor)
            .clickable(
                interactionSource = remember { MutableInteractionSource() },
                indication = null,
                onClick = {}
            )
    ) {
        if (asciiMode) {
            val asciiText = remember(frame, inverted) {
                renderBadAppleAsciiFrame(frame, inverted)
            }
            Box(
                modifier = Modifier
                    .fillMaxSize()
                    .padding(top = 48.dp, bottom = 12.dp, start = 12.dp, end = 12.dp),
                contentAlignment = Alignment.Center
            ) {
                Text(
                    text = asciiText,
                    fontFamily = FontFamily.Monospace,
                    fontSize = 9.sp,
                    lineHeight = 9.5.sp,
                    color = fgColor
                )
            }
        } else {
            Canvas(
                modifier = Modifier
                    .fillMaxSize()
                    .padding(top = 44.dp)
            ) {
                drawBadAppleScene(frame, fgColor, bgColor)
            }
        }

        // Top HUD Bar
        Row(
            modifier = Modifier
                .fillMaxWidth()
                .background(Color.Black.copy(alpha = 0.72f))
                .border(1.dp, Color(0xFF2A2A2A))
                .padding(horizontal = 12.dp, vertical = 8.dp),
            verticalAlignment = Alignment.CenterVertically,
            horizontalArrangement = Arrangement.SpaceBetween
        ) {
            Row(verticalAlignment = Alignment.CenterVertically) {
                Text(
                    text = "BAD APPLE!! // ENDERDECK",
                    fontFamily = FontFamily.Monospace,
                    fontWeight = FontWeight.Bold,
                    fontSize = 12.sp,
                    color = Color(0xFF4ADE80)
                )
                Spacer(Modifier.width(12.dp))
                Text(
                    text = "FRM ${frame.toString().padStart(3, '0')}/900 · 30 FPS",
                    fontFamily = FontFamily.Monospace,
                    fontSize = 11.sp,
                    color = Color(0xFF94A3B8)
                )
            }

            Row(horizontalArrangement = Arrangement.spacedBy(8.dp)) {
                HudPill(
                    label = if (asciiMode) "[PIXEL]" else "[ASCII]",
                    active = asciiMode,
                    onClick = { asciiMode = !asciiMode }
                )
                HudPill(
                    label = if (muted) "[UNMUTE]" else "[MUTE]",
                    active = muted,
                    onClick = { muted = !muted }
                )
                HudPill(
                    label = "[EXIT]",
                    active = false,
                    accent = Color(0xFFEF4444),
                    onClick = onClose
                )
            }
        }
    }
}

@Composable
private fun HudPill(
    label: String,
    active: Boolean,
    accent: Color = Color(0xFF4ADE80),
    onClick: () -> Unit
) {
    Surface(
        onClick = onClick,
        shape = RoundedCornerShape(6.dp),
        color = if (active) accent.copy(alpha = 0.2f) else Color(0xFF14181E),
        border = BorderStroke(1.dp, if (active) accent else Color(0xFF334155))
    ) {
        Text(
            text = label,
            fontFamily = FontFamily.Monospace,
            fontSize = 11.sp,
            fontWeight = FontWeight.Bold,
            color = if (active) accent else Color.White,
            modifier = Modifier.padding(horizontal = 10.dp, vertical = 4.dp)
        )
    }
}

private fun DrawScope.drawBadAppleScene(frame: Int, fg: Color, bg: Color) {
    val w = size.width
    val h = size.height
    val cx = w / 2f
    val cy = h / 2f
    val scene = frame / 180 // 0..4 (6 seconds each)
    val t = (frame % 180) / 180f

    when (scene) {
        0 -> {
            // Scene 1: Falling Apple & Expanding Ripple
            val dropY = (0.15f + 0.45f * (t * t)).coerceAtMost(0.6f) * h
            val r = minOf(w, h) * 0.14f
            drawCircle(color = fg, radius = r, center = Offset(cx, dropY))
            drawCircle(color = bg, radius = r * 0.25f, center = Offset(cx + r * 0.65f, dropY - r * 0.15f))
            drawRect(
                color = fg,
                topLeft = Offset(cx - r * 0.08f, dropY - r * 1.28f),
                size = Size(r * 0.16f, r * 0.35f)
            )
            val rippleR = r * (0.4f + t * 3.8f)
            drawOval(
                color = fg.copy(alpha = (1f - t).coerceIn(0f, 1f)),
                topLeft = Offset(cx - rippleR, h * 0.74f - rippleR * 0.18f),
                size = Size(rippleR * 2f, rippleR * 0.36f)
            )
        }
        1 -> {
            // Scene 2: Crescent Moon + Witch Hat Silhouette
            val moonR = minOf(w, h) * 0.32f
            drawCircle(color = fg, radius = moonR, center = Offset(cx, cy))
            drawCircle(color = bg, radius = moonR * 0.88f, center = Offset(cx + moonR * 0.32f, cy - moonR * 0.1f))
            val sway = sin(t * 2f * PI).toFloat() * 18f
            val hatPath = Path().apply {
                moveTo(cx - moonR * 0.55f + sway, cy + moonR * 0.25f)
                lineTo(cx + moonR * 0.55f + sway, cy + moonR * 0.25f)
                lineTo(cx + moonR * 0.15f + sway, cy + moonR * 0.1f)
                lineTo(cx - moonR * 0.05f + sway, cy - moonR * 0.45f)
                lineTo(cx - moonR * 0.22f + sway, cy + moonR * 0.1f)
                close()
            }
            drawPath(hatPath, color = fg)
        }
        2 -> {
            // Scene 3: Swirling Petal Sweep & Diagonal Split
            val splitPath = Path().apply {
                val shift = (t - 0.5f) * w * 0.7f
                moveTo(0f, 0f)
                lineTo(cx + shift, 0f)
                lineTo(cx - shift, h)
                lineTo(0f, h)
                close()
            }
            drawPath(splitPath, color = fg)
            for (i in 0 until 24) {
                val angle = t * 4f * PI + i * (PI / 12.0)
                val dist = minOf(w, h) * (0.12f + 0.36f * ((i % 6) / 5f))
                val px = cx + cos(angle).toFloat() * dist
                val py = cy + sin(angle).toFloat() * dist * 0.65f
                val isLeft = px < cx
                drawCircle(
                    color = if (isLeft) bg else fg,
                    radius = 7f + (i % 4) * 3f,
                    center = Offset(px, py)
                )
            }
        }
        3 -> {
            // Scene 4: Rhythmic Silhouette Dancer
            val beat = abs(sin(t * 8f * PI)).toFloat()
            val bodyH = minOf(w, h) * 0.52f
            val headR = bodyH * 0.13f
            val bob = -beat * 14f
            drawCircle(color = fg, radius = headR, center = Offset(cx, cy - bodyH * 0.36f + bob))
            val dress = Path().apply {
                moveTo(cx, cy - bodyH * 0.22f + bob)
                lineTo(cx - bodyH * (0.28f + beat * 0.08f), cy + bodyH * 0.42f + bob)
                lineTo(cx + bodyH * (0.28f + beat * 0.08f), cy + bodyH * 0.42f + bob)
                close()
            }
            drawPath(dress, color = fg)
            val armSpread = bodyH * (0.36f + beat * 0.16f)
            val armY = cy - bodyH * (0.16f + beat * 0.12f) + bob
            drawLine(fg, Offset(cx, cy - bodyH * 0.16f + bob), Offset(cx - armSpread, armY), strokeWidth = 10f)
            drawLine(fg, Offset(cx, cy - bodyH * 0.16f + bob), Offset(cx + armSpread, armY), strokeWidth = 10f)
        }
        else -> {
            // Scene 5: Shatter & Apple Finale
            val ringR = minOf(w, h) * (0.1f + t * 0.45f)
            for (i in 0 until 18) {
                val a = i * (2.0 * PI / 18.0) + t * 2.0
                val sx = cx + cos(a).toFloat() * ringR
                val sy = cy + sin(a).toFloat() * ringR
                drawRect(
                    color = fg,
                    topLeft = Offset(sx - 10f, sy - 10f),
                    size = Size(20f, 20f)
                )
            }
            val appleR = minOf(w, h) * (0.16f * (1f - t * 0.25f))
            drawCircle(color = fg, radius = appleR, center = Offset(cx, cy))
            drawCircle(color = bg, radius = appleR * 0.24f, center = Offset(cx + appleR * 0.6f, cy - appleR * 0.1f))
        }
    }
}

private fun renderBadAppleAsciiFrame(frame: Int, inverted: Boolean): String {
    val cols = 54
    val rows = 20
    val scene = frame / 180
    val t = (frame % 180) / 180f
    val sb = StringBuilder(rows * (cols + 1))

    for (y in 0 until rows) {
        val ny = (y.toFloat() / rows) * 2f - 1f
        for (x in 0 until cols) {
            val nx = ((x.toFloat() / cols) * 2f - 1f) * 1.55f
            val intensity = when (scene) {
                0 -> {
                    val dropY = -0.65f + t * 0.7f
                    val d = sqrt(nx * nx + (ny - dropY) * (ny - dropY))
                    if (d < 0.45f) 1f else if (abs(ny - 0.65f) < 0.08f && abs(nx) < 0.3f + t) 0.65f else 0f
                }
                1 -> {
                    val d1 = sqrt(nx * nx + ny * ny)
                    val d2 = sqrt((nx - 0.28f) * (nx - 0.28f) + (ny + 0.08f) * (ny + 0.08f))
                    if (d1 < 0.72f && d2 > 0.62f) 0.95f else 0f
                }
                2 -> {
                    val wave = sin(nx * 3.0 + t * 8.0).toFloat() * 0.4f
                    if (nx + ny * 0.5f < wave) 0.9f else 0.05f
                }
                3 -> {
                    val beat = abs(sin(t * 8f * PI)).toFloat()
                    val head = sqrt(nx * nx + (ny + 0.42f) * (ny + 0.42f)) < 0.18f
                    val skirt = ny in -0.25f..0.7f && abs(nx) < (ny + 0.35f) * (0.45f + beat * 0.15f)
                    if (head || skirt) 0.95f else 0f
                }
                else -> {
                    val r = sqrt(nx * nx + ny * ny)
                    val ring = abs(r - (0.25f + t * 0.9f)) < 0.1f
                    if (r < 0.32f || ring) 0.9f else 0f
                }
            }
            val finalVal = if (inverted) 1f - intensity else intensity
            val idx = (finalVal.coerceIn(0f, 1f) * (ASCII_RAMP.length - 1)).roundToInt()
            sb.append(ASCII_RAMP[idx])
        }
        if (y < rows - 1) sb.append('\n')
    }
    return sb.toString()
}
