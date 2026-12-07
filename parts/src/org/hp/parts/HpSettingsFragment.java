/*
 * Copyright (C) 2026 The LineageOS Project
 *
 * SPDX-License-Identifier: Apache-2.0
 */

package org.hp.parts;

import android.os.Bundle;

import androidx.preference.ListPreference;
import androidx.preference.Preference;
import androidx.preference.PreferenceCategory;
import androidx.preference.PreferenceFragment;

public class HpSettingsFragment extends PreferenceFragment
        implements Preference.OnPreferenceChangeListener {

    private static final String KEY_CATEGORY_HAPTICS = "hp_category_haptics";
    private static final String KEY_CATEGORY_DISPLAY = "hp_category_display";

    private ListPreference mWaveShapePref;
    private ListPreference mResolutionPref;

    @Override
    public void onCreatePreferences(Bundle savedInstanceState, String rootKey) {
        getPreferenceManager().setStorageDeviceProtected();
        setPreferencesFromResource(R.xml.hp_settings, rootKey);

        PreferenceCategory hapticsCategory = findPreference(KEY_CATEGORY_HAPTICS);
        mWaveShapePref = findPreference(VibratorUtils.PREF_WAVE_SHAPE);
        if (VibratorUtils.isSupported() && mWaveShapePref != null) {
            String currentWave = VibratorUtils.getWaveShape();
            mWaveShapePref.setValue(currentWave);
            updateWaveShapeSummary(currentWave);
            mWaveShapePref.setOnPreferenceChangeListener(this);
        } else if (hapticsCategory != null) {
            getPreferenceScreen().removePreference(hapticsCategory);
        }

        PreferenceCategory displayCategory = findPreference(KEY_CATEGORY_DISPLAY);
        mResolutionPref = findPreference(DisplayUtils.PREF_RESOLUTION);
        if (DisplayUtils.isResolutionSwitchSupported() && mResolutionPref != null) {
            String currentRes = DisplayUtils.getResolutionMode(getContext());
            mResolutionPref.setValue(currentRes);
            updateResolutionSummary(currentRes);
            mResolutionPref.setOnPreferenceChangeListener(this);
        } else if (displayCategory != null) {
            getPreferenceScreen().removePreference(displayCategory);
        }
    }

    @Override
    public boolean onPreferenceChange(Preference preference, Object newValue) {
        String value = String.valueOf(newValue);
        if (preference == mWaveShapePref) {
            if (!VibratorUtils.setWaveShape(value)) {
                return false;
            }
            updateWaveShapeSummary(value);
            VibratorUtils.vibratePreview(getContext());
            return true;
        }
        if (preference == mResolutionPref) {
            if (!DisplayUtils.setResolutionMode(value)) {
                return false;
            }
            updateResolutionSummary(value);
            return true;
        }
        return false;
    }

    private void updateWaveShapeSummary(String mode) {
        if (mWaveShapePref == null) {
            return;
        }
        mWaveShapePref.setSummary(VibratorUtils.MODE_SINE.equals(mode)
                ? R.string.vibrator_wave_shape_summary_sine
                : R.string.vibrator_wave_shape_summary_square);
    }

    private void updateResolutionSummary(String mode) {
        if (mResolutionPref == null) {
            return;
        }
        mResolutionPref.setSummary(DisplayUtils.MODE_1080P.equals(mode)
                ? R.string.display_resolution_1080p
                : R.string.display_resolution_1440p);
    }
}
