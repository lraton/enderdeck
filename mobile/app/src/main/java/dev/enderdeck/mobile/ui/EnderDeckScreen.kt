package dev.enderdeck.mobile.ui

import androidx.compose.animation.AnimatedVisibility
import androidx.compose.foundation.BorderStroke
import androidx.compose.foundation.ExperimentalFoundationApi
import androidx.compose.foundation.background
import androidx.compose.foundation.border
import androidx.compose.foundation.clickable
import androidx.compose.foundation.combinedClickable
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.PaddingValues
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.fillMaxHeight
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.size
import androidx.compose.foundation.layout.width
import androidx.compose.foundation.lazy.LazyColumn
import androidx.compose.foundation.lazy.items
import androidx.compose.foundation.rememberScrollState
import androidx.compose.foundation.shape.CircleShape
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.foundation.verticalScroll
import androidx.compose.material.icons.Icons
import androidx.compose.material.icons.rounded.Apps
import androidx.compose.material.icons.rounded.Bedtime
import androidx.compose.material.icons.rounded.Build
import androidx.compose.material.icons.rounded.Calculate
import androidx.compose.material.icons.rounded.Check
import androidx.compose.material.icons.rounded.Close
import androidx.compose.material.icons.rounded.Code
import androidx.compose.material.icons.rounded.ContentCut
import androidx.compose.material.icons.rounded.Email
import androidx.compose.material.icons.rounded.Folder
import androidx.compose.material.icons.rounded.GraphicEq
import androidx.compose.material.icons.rounded.GridView
import androidx.compose.material.icons.rounded.Lock
import androidx.compose.material.icons.rounded.Memory
import androidx.compose.material.icons.rounded.Mic
import androidx.compose.material.icons.rounded.MicOff
import androidx.compose.material.icons.rounded.MusicNote
import androidx.compose.material.icons.rounded.Notifications
import androidx.compose.material.icons.rounded.Pause
import androidx.compose.material.icons.rounded.PlayArrow
import androidx.compose.material.icons.rounded.Public
import androidx.compose.material.icons.rounded.Refresh
import androidx.compose.material.icons.rounded.Science
import androidx.compose.material.icons.rounded.Settings
import androidx.compose.material.icons.rounded.SkipNext
import androidx.compose.material.icons.rounded.SkipPrevious
import androidx.compose.material.icons.rounded.SmartToy
import androidx.compose.material.icons.rounded.Sync
import androidx.compose.material.icons.rounded.Terminal
import androidx.compose.material.icons.rounded.Usb
import androidx.compose.material.icons.rounded.Videocam
import androidx.compose.material.icons.rounded.VolumeOff
import androidx.compose.material.icons.rounded.VolumeUp
import androidx.compose.material3.Button
import androidx.compose.material3.ButtonDefaults
import androidx.compose.material3.Icon
import androidx.compose.material3.IconButton
import androidx.compose.material3.LinearProgressIndicator
import androidx.compose.material3.MaterialTheme
import androidx.compose.material3.OutlinedButton
import androidx.compose.material3.OutlinedTextField
import androidx.compose.material3.Slider
import androidx.compose.material3.SliderDefaults
import androidx.compose.material3.Surface
import androidx.compose.material3.Switch
import androidx.compose.material3.SwitchDefaults
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableIntStateOf
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.remember
import androidx.compose.runtime.setValue
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.draw.clip
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.graphics.vector.ImageVector
import androidx.compose.ui.text.font.FontFamily
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.text.style.TextOverflow
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
import dev.enderdeck.mobile.BuildConfig
import dev.enderdeck.mobile.model.AgentInfo
import dev.enderdeck.mobile.model.DeckButton
import dev.enderdeck.mobile.model.DeckUiState
import dev.enderdeck.mobile.model.MobileSettings
import dev.enderdeck.mobile.model.RotationLockMode
import dev.enderdeck.mobile.model.VolumeKeysMode

enum class MobileTab(val index: Int, val label: String, val icon: ImageVector) {
    DECK(0, "Deck", Icons.Rounded.GridView),
    TELEM(1, "Telem", Icons.Rounded.Memory),
    AUDIO(2, "Audio", Icons.Rounded.GraphicEq),
    AGENTS(3, "Agents", Icons.Rounded.SmartToy),
    SETTINGS(4, "Setup", Icons.Rounded.Settings);

    companion object {
        fun fromIndex(idx: Int): MobileTab = entries.firstOrNull { it.index == idx } ?: DECK
    }
}

@Composable
fun EnderDeckRoot(
    uiState: DeckUiState,
    settings: MobileSettings,
    isDimmed: Boolean,
    onWakeFromDim: () -> Unit,
    onToggleManualDim: () -> Unit,
    onButtonClick: (DeckButton, String) -> Unit,
    onMixerChange: (Int, Int, Boolean) -> Unit,
    onMediaCmd: (String) -> Unit,
    onAgentRespond: (String, Boolean) -> Unit,
    onUpdateSettings: ((MobileSettings) -> MobileSettings) -> Unit,
    onReconnect: () -> Unit,
    onDismissBanner: () -> Unit
) {
    var activeTab by remember(settings.startupTab) {
        mutableStateOf(MobileTab.fromIndex(settings.startupTab))
    }
    var deckPage by remember { mutableIntStateOf(0) }
    val pendingApprovals = uiState.agents.count { it.state == "wait" }

    Box(
        modifier = Modifier
            .fillMaxSize()
            .background(MaterialTheme.colorScheme.background)
    ) {
        Row(modifier = Modifier.fillMaxSize()) {
            // Left Landscape Navigation Rail
            Surface(
                color = MaterialTheme.colorScheme.surface,
                modifier = Modifier
                    .width(86.dp)
                    .fillMaxHeight()
                    .border(1.dp, DeckPalette.Border)
            ) {
                Column(
                    modifier = Modifier
                        .fillMaxSize()
                        .padding(vertical = 10.dp, horizontal = 6.dp),
                    verticalArrangement = Arrangement.SpaceBetween,
                    horizontalAlignment = Alignment.CenterHorizontally
                ) {
                    Column(
                        verticalArrangement = Arrangement.spacedBy(6.dp),
                        horizontalAlignment = Alignment.CenterHorizontally
                    ) {
                        Row(
                            verticalAlignment = Alignment.CenterVertically,
                            modifier = Modifier.padding(bottom = 4.dp)
                        ) {
                            Box(
                                modifier = Modifier
                                    .size(9.dp)
                                    .clip(CircleShape)
                                    .background(
                                        if (uiState.pcConnected) DeckPalette.Accent else DeckPalette.Amber
                                    )
                            )
                            Spacer(Modifier.width(5.dp))
                            Text(
                                text = "ED",
                                fontWeight = FontWeight.Bold,
                                fontSize = 13.sp,
                                color = DeckPalette.TextPrimary
                            )
                        }

                        MobileTab.entries.forEach { tab ->
                            val selected = activeTab == tab
                            val badgeCount = if (tab == MobileTab.AGENTS) pendingApprovals else 0
                            Surface(
                                onClick = { activeTab = tab },
                                shape = RoundedCornerShape(12.dp),
                                color = if (selected) DeckPalette.Accent.copy(alpha = 0.16f) else Color.Transparent,
                                border = if (selected) BorderStroke(1.dp, DeckPalette.Accent.copy(alpha = 0.55f)) else null,
                                modifier = Modifier.fillMaxWidth()
                            ) {
                                Box(
                                    modifier = Modifier.padding(vertical = 8.dp, horizontal = 4.dp),
                                    contentAlignment = Alignment.Center
                                ) {
                                    Column(horizontalAlignment = Alignment.CenterHorizontally) {
                                        Icon(
                                            imageVector = tab.icon,
                                            contentDescription = tab.label,
                                            tint = if (selected) DeckPalette.Accent else DeckPalette.TextMuted,
                                            modifier = Modifier.size(21.dp)
                                        )
                                        Spacer(Modifier.height(2.dp))
                                        Text(
                                            text = tab.label,
                                            fontSize = 10.sp,
                                            fontWeight = if (selected) FontWeight.SemiBold else FontWeight.Normal,
                                            color = if (selected) DeckPalette.Accent else DeckPalette.TextMuted
                                        )
                                    }
                                    if (badgeCount > 0) {
                                        Box(
                                            modifier = Modifier
                                                .align(Alignment.TopEnd)
                                                .padding(end = 6.dp)
                                                .size(16.dp)
                                                .clip(CircleShape)
                                                .background(DeckPalette.Amber),
                                            contentAlignment = Alignment.Center
                                        ) {
                                            Text(
                                                text = badgeCount.toString(),
                                                fontSize = 9.sp,
                                                fontWeight = FontWeight.Bold,
                                                color = Color.Black
                                            )
                                        }
                                    }
                                }
                            }
                        }
                    }

                    IconButton(onClick = onToggleManualDim) {
                        Icon(
                            imageVector = Icons.Rounded.Bedtime,
                            contentDescription = "Dim Screen",
                            tint = DeckPalette.TextMuted,
                            modifier = Modifier.size(20.dp)
                        )
                    }
                }
            }

            // Main Landscape Workspace
            Column(
                modifier = Modifier
                    .weight(1f)
                    .fillMaxHeight()
                    .padding(horizontal = 12.dp, vertical = 8.dp)
            ) {
                TopStatusStrip(
                    uiState = uiState,
                    pendingApprovals = pendingApprovals,
                    onJumpAgents = { activeTab = MobileTab.AGENTS },
                    onReconnect = onReconnect
                )

                AnimatedVisibility(visible = uiState.activeBanner != null) {
                    uiState.activeBanner?.let { banner ->
                        Surface(
                            color = DeckPalette.SurfaceElevated,
                            shape = RoundedCornerShape(12.dp),
                            border = BorderStroke(1.dp, DeckPalette.Cyan.copy(alpha = 0.6f)),
                            modifier = Modifier
                                .fillMaxWidth()
                                .padding(bottom = 8.dp)
                        ) {
                            Row(
                                modifier = Modifier.padding(horizontal = 12.dp, vertical = 8.dp),
                                verticalAlignment = Alignment.CenterVertically
                            ) {
                                Icon(
                                    Icons.Rounded.Notifications,
                                    contentDescription = null,
                                    tint = DeckPalette.Cyan,
                                    modifier = Modifier.size(18.dp)
                                )
                                Spacer(Modifier.width(8.dp))
                                Text(
                                    text = "${banner.app}: ${banner.title} — ${banner.body}",
                                    color = DeckPalette.TextPrimary,
                                    fontSize = 12.sp,
                                    maxLines = 1,
                                    overflow = TextOverflow.Ellipsis,
                                    modifier = Modifier.weight(1f)
                                )
                                IconButton(
                                    onClick = onDismissBanner,
                                    modifier = Modifier.size(24.dp)
                                ) {
                                    Icon(
                                        Icons.Rounded.Close,
                                        contentDescription = "Dismiss",
                                        tint = DeckPalette.TextMuted,
                                        modifier = Modifier.size(16.dp)
                                    )
                                }
                            }
                        }
                    }
                }

                Box(modifier = Modifier.weight(1f).fillMaxWidth()) {
                    when (activeTab) {
                        MobileTab.DECK -> DeckGridScreen(
                            uiState = uiState,
                            settings = settings,
                            page = deckPage,
                            onSelectPage = { deckPage = it },
                            onButtonClick = onButtonClick,
                            onOpenSetup = { activeTab = MobileTab.SETTINGS }
                        )
                        MobileTab.TELEM -> TelemetryScreen(uiState = uiState, settings = settings)
                        MobileTab.AUDIO -> AudioMediaScreen(
                            uiState = uiState,
                            settings = settings,
                            onMixerChange = onMixerChange,
                            onMediaCmd = onMediaCmd
                        )
                        MobileTab.AGENTS -> AgentsScreen(
                            uiState = uiState,
                            settings = settings,
                            onAgentRespond = onAgentRespond
                        )
                        MobileTab.SETTINGS -> SettingsScreen(
                            uiState = uiState,
                            settings = settings,
                            onUpdateSettings = onUpdateSettings,
                            onReconnect = onReconnect
                        )
                    }
                }
            }
        }

        // Auto-dim / Sleep overlay
        if (isDimmed) {
            Box(
                modifier = Modifier
                    .fillMaxSize()
                    .background(Color.Black.copy(alpha = 0.88f))
                    .clickable(onClick = onWakeFromDim),
                contentAlignment = Alignment.Center
            ) {
                Column(horizontalAlignment = Alignment.CenterHorizontally) {
                    Text(
                        text = uiState.clockHhmm,
                        fontSize = 48.sp,
                        fontWeight = FontWeight.Bold,
                        color = DeckPalette.TextPrimary.copy(alpha = 0.45f)
                    )
                    Text(
                        text = "Tap anywhere to wake EnderDeck",
                        fontSize = 13.sp,
                        color = DeckPalette.TextMuted.copy(alpha = 0.6f)
                    )
                }
            }
        }
    }
}

@Composable
private fun TopStatusStrip(
    uiState: DeckUiState,
    pendingApprovals: Int,
    onJumpAgents: () -> Unit,
    onReconnect: () -> Unit
) {
    Row(
        modifier = Modifier
            .fillMaxWidth()
            .padding(bottom = 8.dp),
        verticalAlignment = Alignment.CenterVertically,
        horizontalArrangement = Arrangement.SpaceBetween
    ) {
        Row(
            verticalAlignment = Alignment.CenterVertically,
            horizontalArrangement = Arrangement.spacedBy(8.dp)
        ) {
            Surface(
                shape = RoundedCornerShape(999.dp),
                color = if (uiState.pcConnected) DeckPalette.Accent.copy(alpha = 0.14f) else DeckPalette.Amber.copy(alpha = 0.14f),
                border = BorderStroke(
                    1.dp,
                    if (uiState.pcConnected) DeckPalette.Accent.copy(alpha = 0.5f) else DeckPalette.Amber.copy(alpha = 0.5f)
                )
            ) {
                Row(
                    modifier = Modifier.padding(horizontal = 10.dp, vertical = 4.dp),
                    verticalAlignment = Alignment.CenterVertically
                ) {
                    Icon(
                        imageVector = Icons.Rounded.Usb,
                        contentDescription = null,
                        tint = if (uiState.pcConnected) DeckPalette.Accent else DeckPalette.Amber,
                        modifier = Modifier.size(14.dp)
                    )
                    Spacer(Modifier.width(5.dp))
                    Text(
                        text = if (uiState.pcConnected) "LIVE · USB CABLE" else "WAITING USB",
                        fontSize = 11.sp,
                        fontWeight = FontWeight.Bold,
                        color = if (uiState.pcConnected) DeckPalette.Accent else DeckPalette.Amber
                    )
                }
            }

            if (pendingApprovals > 0) {
                Surface(
                    onClick = onJumpAgents,
                    shape = RoundedCornerShape(999.dp),
                    color = DeckPalette.Amber.copy(alpha = 0.22f),
                    border = BorderStroke(1.dp, DeckPalette.Amber)
                ) {
                    Text(
                        text = "$pendingApprovals AGENT APPROVAL",
                        fontSize = 11.sp,
                        fontWeight = FontWeight.Bold,
                        color = DeckPalette.Amber,
                        modifier = Modifier.padding(horizontal = 10.dp, vertical = 4.dp)
                    )
                }
            }
        }

        Row(
            verticalAlignment = Alignment.CenterVertically,
            horizontalArrangement = Arrangement.spacedBy(12.dp)
        ) {
            if (uiState.pcConnected) {
                Text(
                    text = "CPU ${uiState.sys.cpu}% · RAM ${uiState.sys.ram}% · VOL ${if (uiState.masterMuted) "MUTE" else "${uiState.masterVol}%"}",
                    fontSize = 11.sp,
                    color = DeckPalette.TextMuted,
                    fontFamily = FontFamily.Monospace
                )
            }
            Text(
                text = uiState.clockHhmm,
                fontSize = 14.sp,
                fontWeight = FontWeight.Bold,
                color = DeckPalette.TextPrimary,
                fontFamily = FontFamily.Monospace
            )
            if (!uiState.pcConnected) {
                OutlinedButton(
                    onClick = onReconnect,
                    contentPadding = PaddingValues(horizontal = 10.dp, vertical = 0.dp),
                    modifier = Modifier.height(28.dp)
                ) {
                    Icon(Icons.Rounded.Refresh, contentDescription = null, modifier = Modifier.size(14.dp))
                    Spacer(Modifier.width(4.dp))
                    Text("Retry USB", fontSize = 11.sp)
                }
            }
        }
    }
}

@OptIn(ExperimentalFoundationApi::class)
@Composable
private fun DeckGridScreen(
    uiState: DeckUiState,
    settings: MobileSettings,
    page: Int,
    onSelectPage: (Int) -> Unit,
    onButtonClick: (DeckButton, String) -> Unit,
    onOpenSetup: () -> Unit
) {
    val radius = cardCornerRadius(settings.uiStyle)
    val pageButtons = uiState.buttons.filter { it.page == page }.sortedBy { it.index }

    Column(modifier = Modifier.fillMaxSize()) {
        if (!uiState.pcConnected) {
            Surface(
                onClick = onOpenSetup,
                color = MaterialTheme.colorScheme.surface,
                shape = RoundedCornerShape(radius),
                border = BorderStroke(1.dp, DeckPalette.Amber.copy(alpha = 0.45f)),
                modifier = Modifier
                    .fillMaxWidth()
                    .padding(bottom = 8.dp)
            ) {
                Row(
                    modifier = Modifier.padding(horizontal = 12.dp, vertical = 6.dp),
                    verticalAlignment = Alignment.CenterVertically,
                    horizontalArrangement = Arrangement.SpaceBetween
                ) {
                    Text(
                        text = "Plug USB cable into PC with EnderDeck Companion running & USB Debugging enabled.",
                        fontSize = 11.sp,
                        color = DeckPalette.Amber,
                        maxLines = 1,
                        overflow = TextOverflow.Ellipsis,
                        modifier = Modifier.weight(1f)
                    )
                    Text(
                        text = "Setup Guide →",
                        fontSize = 11.sp,
                        fontWeight = FontWeight.Bold,
                        color = DeckPalette.Accent
                    )
                }
            }
        }

        Column(
            modifier = Modifier.weight(1f),
            verticalArrangement = Arrangement.spacedBy(10.dp)
        ) {
            for (rowIdx in 0..1) {
                Row(
                    modifier = Modifier
                        .weight(1f)
                        .fillMaxWidth(),
                    horizontalArrangement = Arrangement.spacedBy(10.dp)
                ) {
                    for (colIdx in 0..3) {
                        val btn = pageButtons.getOrNull(rowIdx * 4 + colIdx)
                        if (btn != null) {
                            val accent = Color((0xFF000000L or (btn.color and 0xFFFFFFL)))
                            Surface(
                                color = MaterialTheme.colorScheme.surface,
                                shape = RoundedCornerShape(radius),
                                border = BorderStroke(
                                    width = if (btn.activeToggle) 2.dp else 1.dp,
                                    color = if (btn.activeToggle) accent else accent.copy(alpha = 0.45f)
                                ),
                                modifier = Modifier
                                    .weight(1f)
                                    .fillMaxHeight()
                                    .clip(RoundedCornerShape(radius))
                                    .combinedClickable(
                                        onClick = { onButtonClick(btn, "click") },
                                        onLongClick = { onButtonClick(btn, "long") }
                                    )
                            ) {
                                Column(
                                    modifier = Modifier
                                        .fillMaxSize()
                                        .padding(10.dp),
                                    verticalArrangement = Arrangement.Center,
                                    horizontalAlignment = Alignment.CenterHorizontally
                                ) {
                                    Box(
                                        modifier = Modifier
                                            .size(40.dp)
                                            .clip(RoundedCornerShape(10.dp))
                                            .background(accent.copy(alpha = 0.16f)),
                                        contentAlignment = Alignment.Center
                                    ) {
                                        Icon(
                                            imageVector = deckIconForId(btn.id),
                                            contentDescription = btn.label,
                                            tint = accent,
                                            modifier = Modifier.size(24.dp)
                                        )
                                    }
                                    Spacer(Modifier.height(8.dp))
                                    Text(
                                        text = btn.label,
                                        fontSize = 13.sp,
                                        fontWeight = FontWeight.SemiBold,
                                        color = DeckPalette.TextPrimary,
                                        maxLines = 1,
                                        overflow = TextOverflow.Ellipsis
                                    )
                                }
                            }
                        } else {
                            Spacer(Modifier.weight(1f))
                        }
                    }
                }
            }
        }

        Row(
            modifier = Modifier
                .fillMaxWidth()
                .padding(top = 8.dp),
            horizontalArrangement = Arrangement.Center,
            verticalAlignment = Alignment.CenterVertically
        ) {
            listOf(0 to "Page 1 · Apps", 1 to "Page 2 · Dev & Media").forEach { (idx, title) ->
                val sel = page == idx
                Surface(
                    onClick = { onSelectPage(idx) },
                    shape = RoundedCornerShape(999.dp),
                    color = if (sel) DeckPalette.Accent.copy(alpha = 0.18f) else MaterialTheme.colorScheme.surface,
                    border = BorderStroke(1.dp, if (sel) DeckPalette.Accent else DeckPalette.Border),
                    modifier = Modifier.padding(horizontal = 5.dp)
                ) {
                    Text(
                        text = title,
                        fontSize = 11.sp,
                        fontWeight = if (sel) FontWeight.Bold else FontWeight.Normal,
                        color = if (sel) DeckPalette.Accent else DeckPalette.TextMuted,
                        modifier = Modifier.padding(horizontal = 14.dp, vertical = 5.dp)
                    )
                }
            }
        }
    }
}

@Composable
private fun TelemetryScreen(uiState: DeckUiState, settings: MobileSettings) {
    val radius = cardCornerRadius(settings.uiStyle)
    val sys = uiState.sys

    Row(
        modifier = Modifier.fillMaxSize(),
        horizontalArrangement = Arrangement.spacedBy(10.dp)
    ) {
        Column(
            modifier = Modifier
                .weight(1.3f)
                .fillMaxHeight(),
            verticalArrangement = Arrangement.spacedBy(10.dp)
        ) {
            Row(
                modifier = Modifier.weight(1f),
                horizontalArrangement = Arrangement.spacedBy(10.dp)
            ) {
                StatBarCard("CPU Load", "${sys.cpu}%", sys.cpu / 100f, DeckPalette.Accent, radius, Modifier.weight(1f))
                StatBarCard("RAM Usage", "${sys.ram}%", sys.ram / 100f, DeckPalette.Cyan, radius, Modifier.weight(1f))
            }
            Row(
                modifier = Modifier.weight(1f),
                horizontalArrangement = Arrangement.spacedBy(10.dp)
            ) {
                StatBarCard("Disk Usage", "${sys.diskPct}%", sys.diskPct / 100f, DeckPalette.Amber, radius, Modifier.weight(1f))
                StatBarCard("GPU / Temp", "${sys.gpu}% · ${sys.tempC}°C", sys.gpu / 100f, Color(0xFFA78BFA), radius, Modifier.weight(1f))
            }
        }

        Surface(
            color = MaterialTheme.colorScheme.surface,
            shape = RoundedCornerShape(radius),
            border = BorderStroke(1.dp, DeckPalette.Border),
            modifier = Modifier
                .weight(0.9f)
                .fillMaxHeight()
        ) {
            Column(
                modifier = Modifier
                    .fillMaxSize()
                    .padding(14.dp),
                verticalArrangement = Arrangement.SpaceBetween
            ) {
                Column {
                    Text("PC CLOCK", fontSize = 11.sp, color = DeckPalette.TextMuted, fontWeight = FontWeight.Bold)
                    Spacer(Modifier.height(4.dp))
                    Text(
                        text = uiState.clockHhmm,
                        fontSize = 38.sp,
                        fontWeight = FontWeight.Bold,
                        color = DeckPalette.TextPrimary,
                        fontFamily = FontFamily.Monospace
                    )
                    Text(text = uiState.clockDate, fontSize = 13.sp, color = DeckPalette.Accent)
                }

                Column(verticalArrangement = Arrangement.spacedBy(8.dp)) {
                    InfoRow("Network Down", "${sys.netRxMbps} MB/s")
                    InfoRow("Network Up", "${sys.netTxMbps} MB/s")
                    InfoRow("Processes", "${sys.procs}")
                    InfoRow("USB Packets", "RX ${uiState.rxCount} / TX ${uiState.txCount}")
                }
            }
        }
    }
}

@Composable
private fun StatBarCard(
    title: String,
    valueText: String,
    progress: Float,
    accent: Color,
    radius: androidx.compose.ui.unit.Dp,
    modifier: Modifier = Modifier
) {
    Surface(
        color = MaterialTheme.colorScheme.surface,
        shape = RoundedCornerShape(radius),
        border = BorderStroke(1.dp, DeckPalette.Border),
        modifier = modifier.fillMaxHeight()
    ) {
        Column(
            modifier = Modifier
                .fillMaxSize()
                .padding(14.dp),
            verticalArrangement = Arrangement.SpaceBetween
        ) {
            Text(title, fontSize = 12.sp, color = DeckPalette.TextMuted)
            Text(
                text = valueText,
                fontSize = 26.sp,
                fontWeight = FontWeight.Bold,
                color = DeckPalette.TextPrimary,
                fontFamily = FontFamily.Monospace
            )
            LinearProgressIndicator(
                progress = { progress.coerceIn(0f, 1f) },
                color = accent,
                trackColor = DeckPalette.Border,
                modifier = Modifier
                    .fillMaxWidth()
                    .height(8.dp)
                    .clip(RoundedCornerShape(999.dp))
            )
        }
    }
}

@Composable
private fun InfoRow(label: String, value: String) {
    Row(
        modifier = Modifier.fillMaxWidth(),
        horizontalArrangement = Arrangement.SpaceBetween
    ) {
        Text(label, fontSize = 12.sp, color = DeckPalette.TextMuted)
        Text(value, fontSize = 12.sp, color = DeckPalette.TextPrimary, fontFamily = FontFamily.Monospace)
    }
}

@Composable
private fun AudioMediaScreen(
    uiState: DeckUiState,
    settings: MobileSettings,
    onMixerChange: (Int, Int, Boolean) -> Unit,
    onMediaCmd: (String) -> Unit
) {
    val radius = cardCornerRadius(settings.uiStyle)

    Row(
        modifier = Modifier.fillMaxSize(),
        horizontalArrangement = Arrangement.spacedBy(10.dp)
    ) {
        // 4-Channel Mixer
        Surface(
            color = MaterialTheme.colorScheme.surface,
            shape = RoundedCornerShape(radius),
            border = BorderStroke(1.dp, DeckPalette.Border),
            modifier = Modifier
                .weight(1.25f)
                .fillMaxHeight()
        ) {
            Column(
                modifier = Modifier
                    .fillMaxSize()
                    .padding(12.dp),
                verticalArrangement = Arrangement.SpaceEvenly
            ) {
                Text("4-Channel PC Mixer", fontSize = 13.sp, fontWeight = FontWeight.Bold, color = DeckPalette.TextPrimary)
                uiState.mixer.forEach { ch ->
                    Row(
                        modifier = Modifier.fillMaxWidth(),
                        verticalAlignment = Alignment.CenterVertically
                    ) {
                        Text(
                            text = ch.name,
                            fontSize = 12.sp,
                            color = DeckPalette.TextPrimary,
                            modifier = Modifier.width(64.dp)
                        )
                        Slider(
                            value = ch.vol.toFloat(),
                            onValueChange = { onMixerChange(ch.ch, it.toInt(), ch.muted) },
                            valueRange = 0f..100f,
                            colors = SliderDefaults.colors(
                                thumbColor = DeckPalette.Accent,
                                activeTrackColor = if (ch.muted) DeckPalette.Red else DeckPalette.Accent
                            ),
                            modifier = Modifier.weight(1f)
                        )
                        Text(
                            text = "${ch.vol}%",
                            fontSize = 11.sp,
                            fontFamily = FontFamily.Monospace,
                            color = DeckPalette.TextMuted,
                            modifier = Modifier.width(38.dp)
                        )
                        IconButton(onClick = { onMixerChange(ch.ch, ch.vol, !ch.muted) }) {
                            val icon = when {
                                ch.ch == 1 && ch.muted -> Icons.Rounded.MicOff
                                ch.ch == 1 -> Icons.Rounded.Mic
                                ch.muted -> Icons.Rounded.VolumeOff
                                else -> Icons.Rounded.VolumeUp
                            }
                            Icon(
                                imageVector = icon,
                                contentDescription = "Mute ${ch.name}",
                                tint = if (ch.muted) DeckPalette.Red else DeckPalette.Accent
                            )
                        }
                    }
                }
            }
        }

        // Now Playing & Transport
        Surface(
            color = MaterialTheme.colorScheme.surface,
            shape = RoundedCornerShape(radius),
            border = BorderStroke(1.dp, DeckPalette.Border),
            modifier = Modifier
                .weight(0.95f)
                .fillMaxHeight()
        ) {
            Column(
                modifier = Modifier
                    .fillMaxSize()
                    .padding(16.dp),
                verticalArrangement = Arrangement.SpaceBetween,
                horizontalAlignment = Alignment.CenterHorizontally
            ) {
                Column(horizontalAlignment = Alignment.CenterHorizontally) {
                    Text("NOW PLAYING", fontSize = 11.sp, fontWeight = FontWeight.Bold, color = DeckPalette.Accent)
                    Spacer(Modifier.height(10.dp))
                    Text(
                        text = uiState.track.title,
                        fontSize = 18.sp,
                        fontWeight = FontWeight.Bold,
                        color = DeckPalette.TextPrimary,
                        maxLines = 2,
                        overflow = TextOverflow.Ellipsis
                    )
                    Spacer(Modifier.height(4.dp))
                    Text(
                        text = uiState.track.artist,
                        fontSize = 13.sp,
                        color = DeckPalette.TextMuted,
                        maxLines = 1,
                        overflow = TextOverflow.Ellipsis
                    )
                }

                LinearProgressIndicator(
                    progress = { uiState.track.pct / 100f },
                    color = DeckPalette.Cyan,
                    trackColor = DeckPalette.Border,
                    modifier = Modifier
                        .fillMaxWidth()
                        .height(7.dp)
                        .clip(RoundedCornerShape(999.dp))
                )

                Row(
                    horizontalArrangement = Arrangement.spacedBy(16.dp),
                    verticalAlignment = Alignment.CenterVertically
                ) {
                    OutlinedButton(onClick = { onMediaCmd("prev") }) {
                        Icon(Icons.Rounded.SkipPrevious, contentDescription = "Previous")
                    }
                    Button(
                        onClick = { onMediaCmd("play") },
                        colors = ButtonDefaults.buttonColors(containerColor = DeckPalette.Accent)
                    ) {
                        Icon(
                            imageVector = if (uiState.track.playing) Icons.Rounded.Pause else Icons.Rounded.PlayArrow,
                            contentDescription = "Play/Pause",
                            tint = Color(0xFF052E16)
                        )
                    }
                    OutlinedButton(onClick = { onMediaCmd("next") }) {
                        Icon(Icons.Rounded.SkipNext, contentDescription = "Next")
                    }
                }
            }
        }
    }
}

@Composable
private fun AgentsScreen(
    uiState: DeckUiState,
    settings: MobileSettings,
    onAgentRespond: (String, Boolean) -> Unit
) {
    val radius = cardCornerRadius(settings.uiStyle)

    Row(
        modifier = Modifier.fillMaxSize(),
        horizontalArrangement = Arrangement.spacedBy(10.dp)
    ) {
        // Active AI Agents
        Surface(
            color = MaterialTheme.colorScheme.surface,
            shape = RoundedCornerShape(radius),
            border = BorderStroke(1.dp, DeckPalette.Border),
            modifier = Modifier
                .weight(1.3f)
                .fillMaxHeight()
        ) {
            Column(modifier = Modifier.fillMaxSize().padding(12.dp)) {
                Text(
                    text = "AI Agents (${uiState.agents.size})",
                    fontSize = 13.sp,
                    fontWeight = FontWeight.Bold,
                    color = DeckPalette.TextPrimary
                )
                Spacer(Modifier.height(8.dp))
                if (uiState.agents.isEmpty()) {
                    Box(Modifier.fillMaxSize(), contentAlignment = Alignment.Center) {
                        Text(
                            text = "No active AI agents yet. Enable hooks in EnderDeck Companion.",
                            fontSize = 12.sp,
                            color = DeckPalette.TextMuted
                        )
                    }
                } else {
                    LazyColumn(verticalArrangement = Arrangement.spacedBy(8.dp)) {
                        items(uiState.agents, key = { it.id }) { ag ->
                            AgentCard(ag = ag, radius = radius, onAgentRespond = onAgentRespond)
                        }
                    }
                }
            }
        }

        // Recent PC Notifications
        Surface(
            color = MaterialTheme.colorScheme.surface,
            shape = RoundedCornerShape(radius),
            border = BorderStroke(1.dp, DeckPalette.Border),
            modifier = Modifier
                .weight(0.8f)
                .fillMaxHeight()
        ) {
            Column(modifier = Modifier.fillMaxSize().padding(12.dp)) {
                Text(
                    text = "PC Notifications",
                    fontSize = 13.sp,
                    fontWeight = FontWeight.Bold,
                    color = DeckPalette.TextPrimary
                )
                Spacer(Modifier.height(8.dp))
                if (uiState.notifications.isEmpty()) {
                    Box(Modifier.fillMaxSize(), contentAlignment = Alignment.Center) {
                        Text("No notifications yet", fontSize = 12.sp, color = DeckPalette.TextMuted)
                    }
                } else {
                    LazyColumn(verticalArrangement = Arrangement.spacedBy(6.dp)) {
                        items(uiState.notifications) { item ->
                            Surface(
                                color = DeckPalette.SurfaceElevated,
                                shape = RoundedCornerShape(10.dp),
                                modifier = Modifier.fillMaxWidth()
                            ) {
                                Column(modifier = Modifier.padding(8.dp)) {
                                    Text(
                                        text = "${item.app} · ${item.title}",
                                        fontSize = 11.sp,
                                        fontWeight = FontWeight.Bold,
                                        color = DeckPalette.Cyan,
                                        maxLines = 1,
                                        overflow = TextOverflow.Ellipsis
                                    )
                                    if (item.body.isNotEmpty()) {
                                        Text(
                                            text = item.body,
                                            fontSize = 11.sp,
                                            color = DeckPalette.TextMuted,
                                            maxLines = 2,
                                            overflow = TextOverflow.Ellipsis
                                        )
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
    }
}

@Composable
private fun AgentCard(
    ag: AgentInfo,
    radius: androidx.compose.ui.unit.Dp,
    onAgentRespond: (String, Boolean) -> Unit
) {
    val waiting = ag.state == "wait"
    val borderCol = when (ag.state) {
        "wait" -> DeckPalette.Amber
        "err" -> DeckPalette.Red
        "done" -> DeckPalette.Accent
        else -> DeckPalette.Border
    }

    Surface(
        color = DeckPalette.SurfaceElevated,
        shape = RoundedCornerShape(radius),
        border = BorderStroke(1.dp, borderCol),
        modifier = Modifier.fillMaxWidth()
    ) {
        Column(modifier = Modifier.padding(10.dp)) {
            Row(
                modifier = Modifier.fillMaxWidth(),
                horizontalArrangement = Arrangement.SpaceBetween,
                verticalAlignment = Alignment.CenterVertically
            ) {
                Text(
                    text = "${ag.name} (${ag.model})",
                    fontSize = 13.sp,
                    fontWeight = FontWeight.Bold,
                    color = DeckPalette.TextPrimary,
                    maxLines = 1,
                    overflow = TextOverflow.Ellipsis,
                    modifier = Modifier.weight(1f)
                )
                Text(
                    text = ag.state.uppercase(),
                    fontSize = 10.sp,
                    fontWeight = FontWeight.Bold,
                    color = borderCol
                )
            }
            if (ag.msg.isNotEmpty()) {
                Spacer(Modifier.height(4.dp))
                Text(ag.msg, fontSize = 12.sp, color = DeckPalette.TextMuted)
            }
            if (waiting) {
                Spacer(Modifier.height(8.dp))
                Row(horizontalArrangement = Arrangement.spacedBy(8.dp)) {
                    Button(
                        onClick = { onAgentRespond(ag.id, true) },
                        colors = ButtonDefaults.buttonColors(containerColor = DeckPalette.Accent),
                        modifier = Modifier.weight(1f)
                    ) {
                        Icon(Icons.Rounded.Check, contentDescription = null, tint = Color(0xFF052E16), modifier = Modifier.size(16.dp))
                        Spacer(Modifier.width(4.dp))
                        Text("Confirm", color = Color(0xFF052E16), fontWeight = FontWeight.Bold)
                    }
                    OutlinedButton(
                        onClick = { onAgentRespond(ag.id, false) },
                        modifier = Modifier.weight(1f)
                    ) {
                        Icon(Icons.Rounded.Close, contentDescription = null, tint = DeckPalette.Red, modifier = Modifier.size(16.dp))
                        Spacer(Modifier.width(4.dp))
                        Text("Deny", color = DeckPalette.Red)
                    }
                }
            }
        }
    }
}

@Composable
private fun SettingsScreen(
    uiState: DeckUiState,
    settings: MobileSettings,
    onUpdateSettings: ((MobileSettings) -> MobileSettings) -> Unit,
    onReconnect: () -> Unit
) {
    val radius = cardCornerRadius(settings.uiStyle)
    var portText by remember(settings.usbPort) { mutableStateOf(settings.usbPort.toString()) }

    Row(
        modifier = Modifier.fillMaxSize(),
        horizontalArrangement = Arrangement.spacedBy(10.dp)
    ) {
        // Left Column: Display & Hardware
        Surface(
            color = MaterialTheme.colorScheme.surface,
            shape = RoundedCornerShape(radius),
            border = BorderStroke(1.dp, DeckPalette.Border),
            modifier = Modifier
                .weight(1f)
                .fillMaxHeight()
        ) {
            Column(
                modifier = Modifier
                    .fillMaxSize()
                    .verticalScroll(rememberScrollState())
                    .padding(14.dp),
                verticalArrangement = Arrangement.spacedBy(10.dp)
            ) {
                Text("Display & Hardware", fontSize = 14.sp, fontWeight = FontWeight.Bold, color = DeckPalette.Accent)

                Text("Screen Brightness: ${settings.brightness}%", fontSize = 12.sp, color = DeckPalette.TextPrimary)
                Slider(
                    value = settings.brightness.toFloat(),
                    onValueChange = { v -> onUpdateSettings { it.copy(brightness = v.toInt()) } },
                    valueRange = 10f..100f,
                    colors = SliderDefaults.colors(thumbColor = DeckPalette.Accent, activeTrackColor = DeckPalette.Accent)
                )

                SettingSwitch("Keep Screen Awake", "Prevent sleep while docked via USB", settings.keepScreenOn) { on ->
                    onUpdateSettings { it.copy(keepScreenOn = on) }
                }
                SettingSwitch("Immersive Fullscreen", "Hide Android status & nav bars", settings.immersiveFullscreen) { on ->
                    onUpdateSettings { it.copy(immersiveFullscreen = on) }
                }
                SettingSwitch("AMOLED Pure Black", "True #000000 background for OLED", settings.amoledBlack) { on ->
                    onUpdateSettings { it.copy(amoledBlack = on) }
                }
                SettingSwitch("Haptic Tap Feedback", "Vibrate on deck button press", settings.hapticsEnabled) { on ->
                    onUpdateSettings { it.copy(hapticsEnabled = on) }
                }
                SettingSwitch("Alert Chimes", "Play subtle sound on agent alerts", settings.soundsEnabled) { on ->
                    onUpdateSettings { it.copy(soundsEnabled = on) }
                }

                Text("UI Card Style", fontSize = 12.sp, color = DeckPalette.TextMuted)
                SegmentedRow(
                    options = listOf(0 to "Rounded", 1 to "Flat", 2 to "Minimal"),
                    selected = settings.uiStyle,
                    onSelect = { v -> onUpdateSettings { it.copy(uiStyle = v) } }
                )

                Text("Auto-Dim Timeout", fontSize = 12.sp, color = DeckPalette.TextMuted)
                SegmentedRow(
                    options = listOf(0 to "Off", 1 to "60s", 2 to "180s", 3 to "300s"),
                    selected = settings.dimTimeoutIdx,
                    onSelect = { v -> onUpdateSettings { it.copy(dimTimeoutIdx = v) } }
                )
            }
        }

        // Right Column: Controls, Orientation & USB Setup
        Surface(
            color = MaterialTheme.colorScheme.surface,
            shape = RoundedCornerShape(radius),
            border = BorderStroke(1.dp, DeckPalette.Border),
            modifier = Modifier
                .weight(1f)
                .fillMaxHeight()
        ) {
            Column(
                modifier = Modifier
                    .fillMaxSize()
                    .verticalScroll(rememberScrollState())
                    .padding(14.dp),
                verticalArrangement = Arrangement.spacedBy(10.dp)
            ) {
                Text("Controls & USB Cable", fontSize = 14.sp, fontWeight = FontWeight.Bold, color = DeckPalette.Cyan)

                Text("Hardware Volume Keys Mode", fontSize = 12.sp, color = DeckPalette.TextMuted)
                SegmentedRow(
                    options = VolumeKeysMode.entries.map { it.id to it.label.replace(" System ", " ") },
                    selected = settings.volumeKeysMode.id,
                    onSelect = { v -> onUpdateSettings { it.copy(volumeKeysMode = VolumeKeysMode.fromId(v)) } }
                )

                Text("Landscape Orientation", fontSize = 12.sp, color = DeckPalette.TextMuted)
                SegmentedRow(
                    options = RotationLockMode.entries.map { it.id to it.label },
                    selected = settings.rotationLock.id,
                    onSelect = { v -> onUpdateSettings { it.copy(rotationLock = RotationLockMode.fromId(v)) } }
                )

                Text("Startup Page", fontSize = 12.sp, color = DeckPalette.TextMuted)
                SegmentedRow(
                    options = MobileTab.entries.map { it.index to it.label },
                    selected = settings.startupTab,
                    onSelect = { v -> onUpdateSettings { it.copy(startupTab = v) } }
                )

                Row(
                    verticalAlignment = Alignment.CenterVertically,
                    horizontalArrangement = Arrangement.spacedBy(8.dp)
                ) {
                    OutlinedTextField(
                        value = portText,
                        onValueChange = { txt ->
                            portText = txt.filter { it.isDigit() }.take(5)
                            portText.toIntOrNull()?.takeIf { it in 1024..65535 }?.let { p ->
                                onUpdateSettings { it.copy(usbPort = p) }
                            }
                        },
                        label = { Text("USB Tunnel Port") },
                        singleLine = true,
                        modifier = Modifier.weight(1f)
                    )
                    Button(
                        onClick = onReconnect,
                        colors = ButtonDefaults.buttonColors(containerColor = DeckPalette.Accent)
                    ) {
                        Text("Reconnect", color = Color(0xFF052E16), fontWeight = FontWeight.Bold)
                    }
                }

                Surface(
                    color = DeckPalette.SurfaceElevated,
                    shape = RoundedCornerShape(10.dp),
                    modifier = Modifier.fillMaxWidth()
                ) {
                    Column(modifier = Modifier.padding(10.dp), verticalArrangement = Arrangement.spacedBy(4.dp)) {
                        Text("USB Cable Setup (No Wi-Fi)", fontSize = 12.sp, fontWeight = FontWeight.Bold, color = DeckPalette.TextPrimary)
                        Text("1. Enable Developer Options → USB Debugging on Android.", fontSize = 11.sp, color = DeckPalette.TextMuted)
                        Text("2. Connect phone to PC via USB cable & accept RSA prompt.", fontSize = 11.sp, color = DeckPalette.TextMuted)
                        Text("3. Run EnderDeck Companion on PC (auto-runs adb reverse tcp:${settings.usbPort}).", fontSize = 11.sp, color = DeckPalette.TextMuted)
                        Text(
                            text = "App v${BuildConfig.VERSION_NAME} · RX ${uiState.rxCount} / TX ${uiState.txCount}",
                            fontSize = 11.sp,
                            color = DeckPalette.Accent,
                            fontFamily = FontFamily.Monospace
                        )
                    }
                }
            }
        }
    }
}

@Composable
private fun SettingSwitch(
    title: String,
    subtitle: String,
    checked: Boolean,
    onCheckedChange: (Boolean) -> Unit
) {
    Row(
        modifier = Modifier.fillMaxWidth(),
        verticalAlignment = Alignment.CenterVertically,
        horizontalArrangement = Arrangement.SpaceBetween
    ) {
        Column(modifier = Modifier.weight(1f)) {
            Text(title, fontSize = 12.sp, fontWeight = FontWeight.SemiBold, color = DeckPalette.TextPrimary)
            Text(subtitle, fontSize = 11.sp, color = DeckPalette.TextMuted)
        }
        Switch(
            checked = checked,
            onCheckedChange = onCheckedChange,
            colors = SwitchDefaults.colors(checkedThumbColor = Color(0xFF052E16), checkedTrackColor = DeckPalette.Accent)
        )
    }
}

@Composable
private fun SegmentedRow(
    options: List<Pair<Int, String>>,
    selected: Int,
    onSelect: (Int) -> Unit
) {
    Row(
        modifier = Modifier.fillMaxWidth(),
        horizontalArrangement = Arrangement.spacedBy(6.dp)
    ) {
        options.forEach { (id, label) ->
            val isSel = selected == id
            Surface(
                onClick = { onSelect(id) },
                shape = RoundedCornerShape(8.dp),
                color = if (isSel) DeckPalette.Accent.copy(alpha = 0.18f) else DeckPalette.SurfaceElevated,
                border = BorderStroke(1.dp, if (isSel) DeckPalette.Accent else DeckPalette.Border),
                modifier = Modifier.weight(1f)
            ) {
                Box(
                    modifier = Modifier.padding(vertical = 7.dp, horizontal = 4.dp),
                    contentAlignment = Alignment.Center
                ) {
                    Text(
                        text = label,
                        fontSize = 10.sp,
                        fontWeight = if (isSel) FontWeight.Bold else FontWeight.Normal,
                        color = if (isSel) DeckPalette.Accent else DeckPalette.TextMuted,
                        maxLines = 1,
                        overflow = TextOverflow.Ellipsis
                    )
                }
            }
        }
    }
}

private fun deckIconForId(id: String): ImageVector = when (id.lowercase()) {
    "browser" -> Icons.Rounded.Public
    "terminal" -> Icons.Rounded.Terminal
    "files" -> Icons.Rounded.Folder
    "editor" -> Icons.Rounded.Code
    "mail" -> Icons.Rounded.Email
    "music" -> Icons.Rounded.MusicNote
    "calc" -> Icons.Rounded.Calculate
    "settings" -> Icons.Rounded.Settings
    "git_sync" -> Icons.Rounded.Sync
    "docker" -> Icons.Rounded.Apps
    "build" -> Icons.Rounded.Build
    "tests" -> Icons.Rounded.Science
    "obs_rec" -> Icons.Rounded.Videocam
    "mic_mute" -> Icons.Rounded.MicOff
    "screenshot" -> Icons.Rounded.ContentCut
    "lock_pc" -> Icons.Rounded.Lock
    else -> Icons.Rounded.GridView
}
