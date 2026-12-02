// Top-level build file. AGP 9.0 has built-in Kotlin support, so the separate
// kotlin-android plugin is unnecessary; only the Compose compiler plugin is
// applied alongside the Android application plugin.
plugins {
    id("com.android.application") version "9.0.0" apply false
    id("org.jetbrains.kotlin.plugin.compose") version "2.4.21" apply false
}