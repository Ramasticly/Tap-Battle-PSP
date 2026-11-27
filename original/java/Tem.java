//
// Decompiled by Jadx - 838ms
//
package com.namcobandaigames.dragonballtap.apk;

import java.io.BufferedReader;
import java.io.FileReader;

public class Tem {
    private static final String ARQ = "/storage/emulated/0/Tap Battle/Logs/LogInfo.txt";

    public static boolean num(int i) {
        try {
            BufferedReader bufferedReader = new BufferedReader(new FileReader(ARQ));
            bufferedReader.readLine();
            String[] split = bufferedReader.readLine().trim().replaceAll(",$", "").split("\\s*,\\s*");
            bufferedReader.close();
            for (String str : split) {
                if (Integer.parseInt(str) == i) {
                    return true;
                }
            }
            return false;
        } catch (Exception e) {
            return false;
        }
    }

    public static boolean str(String str) {
        try {
            BufferedReader bufferedReader = new BufferedReader(new FileReader(ARQ));
            String[] split = bufferedReader.readLine().trim().replaceAll(",$", "").split("\\s*,\\s*");
            bufferedReader.close();
            for (String str2 : split) {
                if (str2.equals(str)) {
                    return true;
                }
            }
            return false;
        } catch (Exception e) {
            return false;
        }
    }
}
