package com.example.nativeframeproc

import android.os.Bundle
import androidx.activity.ComponentActivity
import androidx.activity.compose.setContent
import androidx.activity.enableEdgeToEdge
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.material3.MaterialTheme
import androidx.compose.material3.Surface
import androidx.compose.ui.Modifier
import com.example.nativeframeproc.ui.main.FrameProcessorScreen
import com.example.nativeframeproc.ui.theme.NativeFrameProcTheme

class MainActivity : ComponentActivity() {
  override fun onCreate(savedInstanceState: Bundle?) {
    super.onCreate(savedInstanceState)

    val action = intent?.getStringExtra("action")
    if (action == "crash") {
      NativeFrameProcessor.nativeTriggerCrash(0x1337)
    }

    val initialMode = when (action) {
      "grayscale" -> NativeFrameProcessor.MODE_GRAYSCALE
      "sobel" -> NativeFrameProcessor.MODE_SOBEL
      else -> NativeFrameProcessor.MODE_ORIGINAL
    }

    enableEdgeToEdge()
    setContent {
      NativeFrameProcTheme {
        Surface(
          modifier = Modifier.fillMaxSize(),
          color = MaterialTheme.colorScheme.background
        ) {
          FrameProcessorScreen(initialMode = initialMode)
        }
      }
    }
  }
}
