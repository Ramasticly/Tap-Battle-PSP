//
// Decompiled by FernFlower - 588ms
//
package com.namcobandaigames.dragonballtap.apk;

public final class Downloader {
    private static Downloader instance = null;

    public static Downloader getInstance() {
        if (instance == null) {
            instance = new Downloader();
        }

        return instance;
    }

    public void Clear() {
    }

    public byte[] GetData() {
        return new byte[0];
    }

    public int GetSize() {
        return 0;
    }

    public void SetAPI(int var1) {
    }

    public boolean SetURL(String var1) {
        return false;
    }

    public boolean isDownload() {
        return true;
    }
}

