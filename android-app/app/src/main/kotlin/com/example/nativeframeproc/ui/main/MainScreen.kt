package com.example.nativeframeproc.ui.main

import android.graphics.Bitmap
import android.graphics.Canvas
import android.graphics.Color
import android.graphics.LinearGradient
import android.graphics.Paint
import android.graphics.Shader
import androidx.compose.foundation.Image
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.rememberScrollState
import androidx.compose.foundation.verticalScroll
import androidx.compose.material3.Button
import androidx.compose.material3.ButtonDefaults
import androidx.compose.material3.Card
import androidx.compose.material3.CenterAlignedTopAppBar
import androidx.compose.material3.ExperimentalMaterial3Api
import androidx.compose.material3.FilledTonalButton
import androidx.compose.material3.MaterialTheme
import androidx.compose.material3.Scaffold
import androidx.compose.material3.Text
import androidx.compose.material3.TopAppBarDefaults
import androidx.compose.runtime.Composable
import androidx.compose.runtime.LaunchedEffect
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableDoubleStateOf
import androidx.compose.runtime.mutableIntStateOf
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.remember
import androidx.compose.runtime.setValue
import androidx.compose.ui.Modifier
import androidx.compose.ui.graphics.asImageBitmap
import androidx.compose.ui.layout.ContentScale
import androidx.compose.ui.res.stringResource
import androidx.compose.ui.tooling.preview.Preview
import androidx.compose.ui.unit.dp
import androidx.navigation3.runtime.NavKey
import com.example.nativeframeproc.NativeFrameProcessor
import com.example.nativeframeproc.R
import com.example.nativeframeproc.ui.theme.NativeFrameProcTheme

private const val FRAME_WIDTH = 640
private const val FRAME_HEIGHT = 480

private fun createSampleFrame(): Bitmap {
  val bmp = Bitmap.createBitmap(FRAME_WIDTH, FRAME_HEIGHT, Bitmap.Config.ARGB_8888)
  val canvas = Canvas(bmp)
  val bgPaint = Paint().apply {
    shader = LinearGradient(
      0f, 0f, FRAME_WIDTH.toFloat(), FRAME_HEIGHT.toFloat(),
      intArrayOf(Color.rgb(25, 118, 210), Color.rgb(56, 142, 60), Color.rgb(245, 124, 0)),
      null,
      Shader.TileMode.CLAMP
    )
  }
  canvas.drawRect(0f, 0f, FRAME_WIDTH.toFloat(), FRAME_HEIGHT.toFloat(), bgPaint)

  val checkerPaint = Paint().apply { color = Color.argb(180, 255, 255, 255) }
  val tile = 40
  for (y in 0 until 160 step tile) {
    for (x in 0 until 240 step tile) {
      if (((x / tile) + (y / tile)) % 2 == 0) {
        canvas.drawRect(
          (x + 24).toFloat(),
          (y + 24).toFloat(),
          (x + 24 + tile).toFloat(),
          (y + 24 + tile).toFloat(),
          checkerPaint
        )
      }
    }
  }

  val circlePaint = Paint(Paint.ANTI_ALIAS_FLAG).apply {
    color = Color.rgb(233, 30, 99)
    style = Paint.Style.FILL
  }
  canvas.drawCircle(470f, 150f, 85f, circlePaint)

  val ringPaint = Paint(Paint.ANTI_ALIAS_FLAG).apply {
    color = Color.WHITE
    style = Paint.Style.STROKE
    strokeWidth = 10f
  }
  canvas.drawCircle(470f, 150f, 105f, ringPaint)

  val textPaint = Paint(Paint.ANTI_ALIAS_FLAG).apply {
    color = Color.WHITE
    textSize = 64f
    isFakeBoldText = true
  }
  canvas.drawText("NDK + JNI", 60f, 360f, textPaint)
  return bmp
}

@Composable
fun MainScreen(
  onItemClick: (NavKey) -> Unit,
  modifier: Modifier = Modifier,
) {
  FrameProcessorScreen(modifier = modifier)
}

@OptIn(ExperimentalMaterial3Api::class)
@Composable
fun FrameProcessorScreen(
  modifier: Modifier = Modifier,
  initialMode: Int = NativeFrameProcessor.MODE_ORIGINAL,
) {
  val sourceBitmap = remember { createSampleFrame() }
  var mode by remember { mutableIntStateOf(initialMode) }
  var numThreads by remember { mutableIntStateOf(4) }
  var elapsedMs by remember { mutableDoubleStateOf(0.0) }
  var displayBitmap by remember { mutableStateOf(sourceBitmap) }

  LaunchedEffect(mode, numThreads) {
    val out = Bitmap.createBitmap(FRAME_WIDTH, FRAME_HEIGHT, Bitmap.Config.ARGB_8888)
    elapsedMs = NativeFrameProcessor.nativeProcessBitmap(sourceBitmap, out, mode, numThreads)
    displayBitmap = out
  }

  val modeLabel = when (mode) {
    NativeFrameProcessor.MODE_GRAYSCALE -> "Grayscale (BT.601)"
    NativeFrameProcessor.MODE_SOBEL -> "Sobel Edge Detection"
    else -> "Original"
  }

  Scaffold(
    modifier = modifier.fillMaxSize(),
    topBar = {
      CenterAlignedTopAppBar(
        title = { Text(stringResource(R.string.app_name)) },
        colors = TopAppBarDefaults.topAppBarColors(
          containerColor = MaterialTheme.colorScheme.primaryContainer,
          titleContentColor = MaterialTheme.colorScheme.primary
        )
      )
    }
  ) { innerPadding ->
    Column(
      modifier = Modifier
        .padding(innerPadding)
        .padding(16.dp)
        .verticalScroll(rememberScrollState()),
      verticalArrangement = Arrangement.spacedBy(12.dp)
    ) {
      Image(
        bitmap = displayBitmap.asImageBitmap(),
        contentDescription = "Processed Frame",
        contentScale = ContentScale.FillWidth,
        modifier = Modifier
          .fillMaxWidth()
          .height(240.dp)
      )

      Card(modifier = Modifier.fillMaxWidth()) {
        Column(
          modifier = Modifier.padding(12.dp),
          verticalArrangement = Arrangement.spacedBy(4.dp)
        ) {
          Text("Mode: $modeLabel", style = MaterialTheme.typography.titleMedium)
          Text("Resolution: ${FRAME_WIDTH}x${FRAME_HEIGHT}", style = MaterialTheme.typography.bodyMedium)
          Text("Worker Threads: $numThreads", style = MaterialTheme.typography.bodyMedium)
          Text(
            "Native Time: ${"%.2f".format(elapsedMs)} ms",
            style = MaterialTheme.typography.bodyMedium
          )
        }
      }

      Row(
        modifier = Modifier.fillMaxWidth(),
        horizontalArrangement = Arrangement.spacedBy(8.dp)
      ) {
        FilledTonalButton(
          onClick = { mode = NativeFrameProcessor.MODE_ORIGINAL },
          modifier = Modifier.weight(1f)
        ) { Text("Original") }
        FilledTonalButton(
          onClick = { mode = NativeFrameProcessor.MODE_GRAYSCALE },
          modifier = Modifier.weight(1f)
        ) { Text("Grayscale") }
        FilledTonalButton(
          onClick = { mode = NativeFrameProcessor.MODE_SOBEL },
          modifier = Modifier.weight(1f)
        ) { Text("Sobel") }
      }

      Row(
        modifier = Modifier.fillMaxWidth(),
        horizontalArrangement = Arrangement.spacedBy(8.dp)
      ) {
        Button(
          onClick = { numThreads = 1 },
          modifier = Modifier.weight(1f)
        ) { Text("1 Thread") }
        Button(
          onClick = { numThreads = 4 },
          modifier = Modifier.weight(1f)
        ) { Text("4 Threads") }
      }

      Button(
        onClick = { NativeFrameProcessor.nativeTriggerCrash(0x1337) },
        colors = ButtonDefaults.buttonColors(containerColor = MaterialTheme.colorScheme.error),
        modifier = Modifier.fillMaxWidth()
      ) {
        Text("Trigger Native Crash (SIGSEGV)")
      }
    }
  }
}

@Preview(showBackground = true, showSystemUi = true)
@Composable
fun MainScreenPreview() {
  NativeFrameProcTheme { FrameProcessorScreen() }
}
