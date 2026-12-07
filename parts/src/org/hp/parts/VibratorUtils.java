/*
 * Copyright (C) 2026 The LineageOS Project
 *
 * SPDX-License-Identifier: Apache-2.0
 */

package org.hp.parts;

import android.content.Context;
import android.content.SharedPreferences;
import android.os.VibrationEffect;
import android.os.Vibrator;
import android.util.Log;

import androidx.preference.PreferenceManager;

import java.io.BufferedReader;
import java.io.File;
import java.io.FileReader;
import java.io.FileWriter;
import java.io.IOException;

public final class VibratorUtils {

    private static final String TAG = "HpPartsVibrator";
    private static final String WAVE_SHAPE_PATH = "/sys/class/timed_output/vibrator/wave_shape";

    public static final String PREF_WAVE_SHAPE = "vibrator_wave_shape";
    public static final String MODE_SQUARE = "square";
    public static final String MODE_SINE = "sine";

    private VibratorUtils() {
    }

    public static boolean isSupported() {
        return new File(WAVE_SHAPE_PATH).exists();
    }

    public static String getWaveShape() {
        try (BufferedReader reader = new BufferedReader(new FileReader(WAVE_SHAPE_PATH))) {
            String line = reader.readLine();
            if (line != null) {
                String trimmed = line.trim();
                if (MODE_SINE.equals(trimmed) || MODE_SQUARE.equals(trimmed)) {
                    return trimmed;
                }
            }
        } catch (IOException e) {
            Log.w(TAG, "Failed to read " + WAVE_SHAPE_PATH, e);
        }
        return MODE_SQUARE;
    }

    public static boolean setWaveShape(String mode) {
        if (!MODE_SINE.equals(mode) && !MODE_SQUARE.equals(mode)) {
            return false;
        }
        try (FileWriter writer = new FileWriter(WAVE_SHAPE_PATH)) {
            writer.write(mode);
            writer.flush();
            return true;
        } catch (IOException e) {
            Log.e(TAG, "Failed to write " + mode + " to " + WAVE_SHAPE_PATH, e);
            return false;
        }
    }

    public static void restore(Context context) {
        if (!isSupported()) {
            return;
        }
        Context storageContext = context.createDeviceProtectedStorageContext();
        SharedPreferences prefs = PreferenceManager.getDefaultSharedPreferences(storageContext);
        String saved = prefs.getString(PREF_WAVE_SHAPE, MODE_SQUARE);
        setWaveShape(saved);
    }

    public static void vibratePreview(Context context) {
        Vibrator vibrator = context.getSystemService(Vibrator.class);
        if (vibrator != null && vibrator.hasVibrator()) {
            vibrator.vibrate(VibrationEffect.createPredefined(VibrationEffect.EFFECT_CLICK));
        }
    }
}
