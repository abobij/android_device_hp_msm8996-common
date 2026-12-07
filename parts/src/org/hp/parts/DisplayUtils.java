/*
 * Copyright (C) 2026 The LineageOS Project
 *
 * SPDX-License-Identifier: Apache-2.0
 */

package org.hp.parts;

import android.content.Context;
import android.os.Build;
import android.os.RemoteException;
import android.os.UserHandle;
import android.provider.Settings;
import android.util.Log;
import android.view.Display;
import android.view.IWindowManager;
import android.view.WindowManagerGlobal;

public final class DisplayUtils {

    private static final String TAG = "HpPartsDisplay";
    private static final String FALKON_DEVICE = "falkon";
    private static final int FHD_WIDTH = 1080;
    private static final int FHD_HEIGHT = 1920;
    private static final int FHD_DENSITY = 360;

    public static final String PREF_RESOLUTION = "display_resolution";
    public static final String MODE_1440P = "1440p";
    public static final String MODE_1080P = "1080p";

    private DisplayUtils() {
    }

    public static boolean isResolutionSwitchSupported() {
        return FALKON_DEVICE.equals(Build.DEVICE);
    }

    public static String getResolutionMode(Context context) {
        String forced = Settings.Global.getString(
                context.getContentResolver(), Settings.Global.DISPLAY_SIZE_FORCED);
        if ((FHD_WIDTH + "," + FHD_HEIGHT).equals(forced)) {
            return MODE_1080P;
        }
        return MODE_1440P;
    }

    public static boolean setResolutionMode(String mode) {
        IWindowManager wm = WindowManagerGlobal.getWindowManagerService();
        if (wm == null) {
            Log.e(TAG, "WindowManagerService unavailable");
            return false;
        }
        try {
            if (MODE_1080P.equals(mode)) {
                wm.setForcedDisplaySize(Display.DEFAULT_DISPLAY, FHD_WIDTH, FHD_HEIGHT);
                wm.setForcedDisplayDensityForUser(
                        Display.DEFAULT_DISPLAY, FHD_DENSITY, UserHandle.USER_CURRENT);
            } else {
                wm.clearForcedDisplaySize(Display.DEFAULT_DISPLAY);
                wm.clearForcedDisplayDensityForUser(
                        Display.DEFAULT_DISPLAY, UserHandle.USER_CURRENT);
            }
            return true;
        } catch (RemoteException e) {
            Log.e(TAG, "Failed to update display resolution", e);
            return false;
        }
    }
}
